#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "sdl_gui.h"

int ShowFuncGroupsOverlay = 0;
int FuncGroupsChiralOnly = 0;

#define MAX_FG_MARKERS 8192
#define FG_CARBOXYL 1
#define FG_AMINO    2
#define FG_HYDROXYL 3
#define FG_AROMATIC 4
#define FG_PHOSPHATE 5
#define FG_CHIRAL   6

typedef struct {
    Atom __far *ap;
    int kind;
} FGMarker;

static FGMarker FGList[MAX_FG_MARKERS];
static int NumFG = 0;
static int CntCarb = 0, CntAmino = 0, CntHydrox = 0, CntArom = 0, CntPhos = 0, CntChiral = 0;
unsigned long MoleculeGeneration = 1;
static unsigned long CachedFGGen = 0;
static int CachedChiralMode = -1;

static char GetAtomElemChar( Atom __far *ap )
{
    int i;
    if( !ap || ap->refno < 0 || ap->refno >= MAXELEM ) return '?';
    for( i = 0; i < 4 && ElemDesc[ap->refno][i]; i++ )
    {   char c = (char)toupper((unsigned char)ElemDesc[ap->refno][i]);
        if( isalpha((unsigned char)c) )
            return c;
    }
    return '?';
}

static void AddFGMarker( Atom __far *ap, int kind )
{
    if( !ap || NumFG >= MAX_FG_MARKERS ) return;
    if( FuncGroupsChiralOnly && kind != FG_CHIRAL ) return;

    FGList[NumFG].ap = ap;
    FGList[NumFG].kind = kind;
    NumFG++;

    if( kind == FG_CARBOXYL ) CntCarb++;
    else if( kind == FG_AMINO ) CntAmino++;
    else if( kind == FG_HYDROXYL ) CntHydrox++;
    else if( kind == FG_AROMATIC ) CntArom++;
    else if( kind == FG_PHOSPHATE ) CntPhos++;
    else if( kind == FG_CHIRAL ) CntChiral++;
}

static void RebuildFunctionalGroupCache(void)
{
    Chain __far *ch;
    Group __far *gr;
    Atom __far *ap;

    NumFG = 0;
    CntCarb = CntAmino = CntHydrox = CntArom = CntPhos = CntChiral = 0;
    CachedFGGen = MoleculeGeneration;
    CachedChiralMode = FuncGroupsChiralOnly;

    if( !Database || !Database->clist )
        return;

    for( ch = Database->clist; ch; ch = ch->cnext )
    {   for( gr = ch->glist; gr; gr = gr->gnext )
        {   const char *res = Residue[gr->refno];
            int isWater = (!strncmp(res, "HOH", 3) || !strncmp(res, "WAT", 3));
            int isAromRes = (!strncmp(res, "PHE", 3) || !strncmp(res, "TYR", 3) ||
                             !strncmp(res, "TRP", 3) || !strncmp(res, "HIS", 3) ||
                             !strncmp(res, "DA", 2)  || !strncmp(res, "DG", 2)  ||
                             !strncmp(res, "DC", 2)  || !strncmp(res, "DT", 2)  ||
                             !strncmp(res, "ADE", 3) || !strncmp(res, "GUA", 3) ||
                             !strncmp(res, "CYT", 3) || !strncmp(res, "URA", 3));
            int isGly = !strncmp(res, "GLY", 3);

            if( isWater ) continue;

            for( ap = gr->alist; ap; ap = ap->anext )
            {   char el = GetAtomElemChar( ap );
                const char *aname = ElemDesc[ap->refno];

                if( el == 'P' )
                {   AddFGMarker( ap, FG_PHOSPHATE );
                } else if( el == 'O' )
                {   /* Karboksyl/karbonyl O vs hydroksyl -OH */
                    if( strstr(aname, "OD") || strstr(aname, "OE") || strstr(aname, "OXT") ||
                        !strcmp(aname, " O  ") || !strcmp(aname, "O") )
                        AddFGMarker( ap, FG_CARBOXYL );
                    else if( strstr(aname, "OG") || strstr(aname, "OH") || strstr(aname, "O3'") || strstr(aname, "O2'") )
                        AddFGMarker( ap, FG_HYDROXYL );
                    else
                        AddFGMarker( ap, FG_HYDROXYL );
                } else if( el == 'S' )
                {   if( strstr(aname, "SG") )
                        AddFGMarker( ap, FG_HYDROXYL );
                } else if( el == 'N' )
                {   if( strstr(aname, "NZ") || strstr(aname, "NH") || strstr(aname, "ND2") ||
                        strstr(aname, "NE2") || !strcmp(aname, " N  ") || !strcmp(aname, "N") )
                        AddFGMarker( ap, FG_AMINO );
                    else if( isAromRes )
                        AddFGMarker( ap, FG_AROMATIC );
                } else if( el == 'C' )
                {   /* Kiralt alfa-karbon (CA) i alle aminosyrer unntatt Glysin, samt CB i Thr/Ile */
                    if( !isGly && (strstr(aname, "CA") ||
                        ((!strncmp(res, "THR", 3) || !strncmp(res, "ILE", 3)) && strstr(aname, "CB"))) )
                    {   AddFGMarker( ap, FG_CHIRAL );
                    } else if( isAromRes && (strstr(aname, "CG") || strstr(aname, "CD") ||
                               strstr(aname, "CE") || strstr(aname, "CZ") || strstr(aname, "CH")) )
                    {   AddFGMarker( ap, FG_AROMATIC );
                    } else if( !(ap->flag & HeteroFlag) )
                    {   /* Generell kiralitetssjekk for organiske molekyler/ligander (HETATM) */
                    }

                    /* Generell 4-naboer kiralitetssjekk for HETATM-ligander og smamolekyler */
                    if( (ap->flag & HeteroFlag) )
                    {   Atom __far *nb[8];
                        int nNb = 0;
                        Atom __far *ap2;
                        for( ap2 = gr->alist; ap2 && nNb < 8; ap2 = ap2->anext )
                        {   Long dx, dy, dz, d2;
                            if( ap2 == ap ) continue;
                            dx = ap->xorg - ap2->xorg;
                            dy = ap->yorg - ap2->yorg;
                            dz = ap->zorg - ap2->zorg;
                            d2 = dx * dx + dy * dy + dz * dz;
                            if( d2 > 40000L && d2 < 175000L ) /* 0.8 - 1.67 A kovalent binding */
                                nb[nNb++] = ap2;
                        }
                        if( nNb == 4 )
                        {   /* Sjekk om naboene har minst 3 ulike grunnstoffer/miljoer */
                            char e0 = GetAtomElemChar(nb[0]), e1 = GetAtomElemChar(nb[1]);
                            char e2 = GetAtomElemChar(nb[2]), e3 = GetAtomElemChar(nb[3]);
                            int diffCount = (e0 != e1) + (e0 != e2) + (e0 != e3) + (e1 != e2) + (e1 != e3) + (e2 != e3);
                            if( diffCount >= 3 )
                                AddFGMarker( ap, FG_CHIRAL );
                        }
                    }
                }
            }
        }
    }
}

static void DrawGlowPoint( int cx, int cy, int rad, Pixel col, int isStar )
{
    int dy, dx;
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;

    if( cx < rad || cx >= XRange - rad || cy < topY + rad || cy >= botY - rad )
        return;

    if( isStar )
    {   /* Tydelig 3D-stjerne/kors for kirale sentre (sp3 asymmetrisk karbon) */
        FillRectBuffer( cx - rad - 2, cy - 1, (rad + 2) * 2 + 1, 3, col );
        FillRectBuffer( cx - 1, cy - rad - 2, 3, (rad + 2) * 2 + 1, col );
        FillRectBuffer( cx - rad + 1, cy - rad + 1, 3, 3, 0x00FFFFFF );
        FillRectBuffer( cx + rad - 3, cy + rad - 3, 3, 3, 0x00FFFFFF );
        return;
    }

    for( dy = -rad; dy <= rad; dy++ )
    {   Pixel *row = FBuffer + (Long)(cy + dy) * XRange;
        for( dx = -rad; dx <= rad; dx++ )
        {   int d2 = dx * dx + dy * dy;
            if( d2 <= rad * rad )
                row[cx + dx] = (d2 <= (rad * rad) / 4) ? 0x00FFFFFF : col;
        }
    }
}

void ToggleFuncGroupsMode( int chiralOnly )
{
    if( chiralOnly )
    {   if( ShowFuncGroupsOverlay && FuncGroupsChiralOnly )
            ShowFuncGroupsOverlay = 0;
        else
        {   ShowFuncGroupsOverlay = 1;
            FuncGroupsChiralOnly = 1;
        }
    } else
    {   if( ShowFuncGroupsOverlay && !FuncGroupsChiralOnly )
            ShowFuncGroupsOverlay = 0;
        else
        {   ShowFuncGroupsOverlay = 1;
            FuncGroupsChiralOnly = 0;
        }
    }

    if( ShowFuncGroupsOverlay )
    {   RebuildFunctionalGroupCache();
        snprintf( CmdStatus, sizeof(CmdStatus), "%s (COOH:%d, NH2:%d, OH:%d, Arom:%d, PO4:%d, Chiral:%d)",
                  TR(160), CntCarb, CntAmino, CntHydrox, CntArom, CntPhos, CntChiral );
    } else
    {   snprintf( CmdStatus, sizeof(CmdStatus), "%s", TR(161) );
    }
}

void DrawFuncGroupsOverlay(void)
{
    int i;
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;

    if( !ShowFuncGroupsOverlay || !Database )
        return;

    if( CachedFGGen != MoleculeGeneration || CachedChiralMode != FuncGroupsChiralOnly )
        RebuildFunctionalGroupCache();

    for( i = 0; i < NumFG; i++ )
    {   Atom __far *ap = FGList[i].ap;
        int kind = FGList[i].kind;
        Pixel col = (kind == FG_CARBOXYL)  ? 0x00EF4444 :
                    (kind == FG_AMINO)     ? 0x003B82F6 :
                    (kind == FG_HYDROXYL)  ? 0x0022C55E :
                    (kind == FG_AROMATIC)  ? 0x00A855F7 :
                    (kind == FG_PHOSPHATE) ? 0x00F97316 :
                                             0x00FACC15;
        if( !ap ) continue;
        DrawGlowPoint( ap->x, ap->y, (kind == FG_CHIRAL) ? 5 : 4, col, (kind == FG_CHIRAL) );
    }

    /* Fargeforklaring nederst til venstre */
    {   int boxW = 265;
        int boxH = 128;
        int bx = 12;
        int by = botY - boxH - 10;
        Pixel cols[6] = { 0x00EF4444, 0x003B82F6, 0x0022C55E, 0x00A855F7, 0x00F97316, 0x00FACC15 };
        int cnts[6]   = { CntCarb, CntAmino, CntHydrox, CntArom, CntPhos, CntChiral };
        int trIdx[6]  = { 154, 155, 156, 157, 158, 159 };
        int k;

        if( by > topY + 20 )
        {   FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

            SetFontSize( 10 );
            for( k = 0; k < 6; k++ )
            {   int iy = by + 13 + k * 20;
                char buf[96];
                DrawGlowPoint( bx + 14, iy, 4, cols[k], (k == 5) );
                snprintf( buf, sizeof(buf), "%s (%d)", TR(trIdx[k]), cnts[k] );
                DrawBoldText( bx + 26, iy - 5, buf, 4 );
            }
        }
    }
}
