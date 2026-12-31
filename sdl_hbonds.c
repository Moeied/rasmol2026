extern int GL33AtomShaderMode;
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "sdl_gui.h"

int ShowHBondsOverlay = 0;
int HBondsLigandOnly = 0;

#define MAX_INTERACT_LINES 4096
#define INTERACT_HBOND 1
#define INTERACT_SALT  2
#define INTERACT_METAL 3

typedef struct {
    Atom __far *a;
    Atom __far *b;
    int kind;
} InteractEdge;

static InteractEdge Edges[MAX_INTERACT_LINES];
static int NumEdges = 0;
static int CountHBond = 0, CountSalt = 0, CountMetal = 0;
extern unsigned long MoleculeGeneration;
static unsigned long CachedHBGen = 0;
static int CachedLigMode = -1;

static int IsMetalAtom( Atom __far *ap )
{
    char sym[4] = {0};
    int i, j = 0;
    if( !ap || ap->refno < 0 || ap->refno >= MAXELEM ) return 0;
    for( i = 0; i < 4 && ElemDesc[ap->refno][i]; i++ )
        if( isalpha((unsigned char)ElemDesc[ap->refno][i]) && j < 2 )
            sym[j++] = (char)toupper((unsigned char)ElemDesc[ap->refno][i]);
    return (!strcmp(sym, "FE") || !strcmp(sym, "ZN") || !strcmp(sym, "MG") ||
            !strcmp(sym, "CA") || !strcmp(sym, "CU") || !strcmp(sym, "MN") ||
            !strcmp(sym, "CO") || !strcmp(sym, "NI"));
}

static int IsDonorOrAcceptor( Atom __far *ap )
{
    char c;
    int i;
    if( !ap || ap->refno < 0 || ap->refno >= MAXELEM ) return 0;
    for( i = 0; i < 4 && ElemDesc[ap->refno][i]; i++ )
    {   c = (char)toupper((unsigned char)ElemDesc[ap->refno][i]);
        if( isalpha((unsigned char)c) )
            return (c == 'N' || c == 'O');
    }
    return 0;
}

static int GetResCharge( const char *res, const char *atomName )
{
    /* Positivt ladde sidekjedeatomer i Lys, Arg, His */
    if( (!strncmp(res, "LYS", 3) && strstr(atomName, "NZ")) ||
        (!strncmp(res, "ARG", 3) && (strstr(atomName, "NH") || strstr(atomName, "NE"))) ||
        (!strncmp(res, "HIS", 3) && strstr(atomName, "ND1")) )
        return 1;
    /* Negativt ladde sidekjedeatomer i Asp, Glu */
    if( (!strncmp(res, "ASP", 3) && strstr(atomName, "OD")) ||
        (!strncmp(res, "GLU", 3) && strstr(atomName, "OE")) )
        return -1;
    return 0;
}

static void RebuildInteractionCache(void)
{
    Chain __far *ch1;
    Group __far *gr1;
    Atom __far *ap1;

    NumEdges = 0;
    CountHBond = 0;
    CountSalt = 0;
    CountMetal = 0;
    CachedHBGen = MoleculeGeneration;
    CachedLigMode = HBondsLigandOnly;

    if( !Database || !Database->clist )
        return;

    /* Samle relevante atomer (N, O og metaller, ekskludert vann HOH/WAT) */
    #define MAX_CAND_ATOMS 12000
    static Atom __far *Cands[MAX_CAND_ATOMS];
    static Group __far *CandGrp[MAX_CAND_ATOMS];
    static int CandType[MAX_CAND_ATOMS]; /* 1=N/O, 2=Metal */
    static int CandCharge[MAX_CAND_ATOMS];
    static int CandHet[MAX_CAND_ATOMS];
    int nCand = 0;

    for( ch1 = Database->clist; ch1; ch1 = ch1->cnext )
    {   for( gr1 = ch1->glist; gr1; gr1 = gr1->gnext )
        {   const char *rname = Residue[gr1->refno];
            if( !strncmp(rname, "HOH", 3) || !strncmp(rname, "WAT", 3) )
                continue;
            for( ap1 = gr1->alist; ap1; ap1 = ap1->anext )
            {   int isMet = IsMetalAtom( ap1 );
                int isNO  = (!isMet) && IsDonorOrAcceptor( ap1 );
                if( !isMet && !isNO ) continue;
                if( nCand >= MAX_CAND_ATOMS ) break;

                Cands[nCand] = ap1;
                CandGrp[nCand] = gr1;
                CandType[nCand] = isMet ? 2 : 1;
                CandHet[nCand] = (ap1->flag & HeteroFlag) ? 1 : 0;
                CandCharge[nCand] = isNO ? GetResCharge( rname, ElemDesc[ap1->refno] ) : 0;
                nCand++;
            }
        }
    }

    /* Parvis avstandssok i 3D (1 Angstrom = 250 RasMol-enheter) */
    for( int i = 0; i < nCand; i++ )
    {   Atom __far *a = Cands[i];
        for( int j = i + 1; j < nCand; j++ )
        {   Atom __far *b = Cands[j];
            Long dx, dy, dz, d2;
            int kind = 0;

            /* Hopp over atomer i samme aminosyre/gruppe */
            if( CandGrp[i] == CandGrp[j] )
                continue;

            /* Hvis ligand-modus er valgt, krev at minst ett atom er HETATM/ligand eller metall */
            if( HBondsLigandOnly && !CandHet[i] && !CandHet[j] &&
                CandType[i] != 2 && CandType[j] != 2 )
                continue;

            dx = a->xorg - b->xorg;
            if( dx > 1020 || dx < -1020 ) continue;
            dy = a->yorg - b->yorg;
            if( dy > 1020 || dy < -1020 ) continue;
            dz = a->zorg - b->zorg;
            if( dz > 1020 || dz < -1020 ) continue;

            d2 = dx * dx + dy * dy + dz * dz;

            if( (CandType[i] == 2) != (CandType[j] == 2) )
            {   /* Metallkoordinasjon: 1.75 - 2.75 A (437..688 enheter -> d2: 191000..473000) */
                if( d2 >= 190000L && d2 <= 475000L )
                    kind = INTERACT_METAL;
            } else if( CandType[i] == 1 && CandType[j] == 1 )
            {   /* Saltbro: motsatt ladde sidekjeder innenfor 4.0 A (1000 enheter -> d2 <= 1000000) */
                if( CandCharge[i] * CandCharge[j] < 0 && d2 >= 360000L && d2 <= 1000000L )
                    kind = INTERACT_SALT;
                /* Hydrogenbinding: N/O innenfor 2.45 - 3.45 A (612..862 enheter -> d2: 375000..744000) */
                else if( d2 >= 375000L && d2 <= 744000L )
                    kind = INTERACT_HBOND;
            }

            if( kind != 0 && NumEdges < MAX_INTERACT_LINES )
            {   Edges[NumEdges].a = a;
                Edges[NumEdges].b = b;
                Edges[NumEdges].kind = kind;
                NumEdges++;
                if( kind == INTERACT_HBOND ) CountHBond++;
                else if( kind == INTERACT_SALT ) CountSalt++;
                else if( kind == INTERACT_METAL ) CountMetal++;
            }
        }
    }
}

static void DrawDashed3DLine( int x1, int y1, int x2, int y2, Pixel col, int dashLen )
{
    int dx = abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
    int dy = -abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
    int err = dx + dy, e2, step = 0;
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;

    while( 1 )
    {   if( (step % (dashLen * 2)) < dashLen )
        {   if( x1 >= 1 && x1 < XRange - 1 && y1 >= topY && y1 < botY )
                FillRectBuffer( x1 - 1, y1 - 1, 2, 2, col );
        }
        if( x1 == x2 && y1 == y2 ) break;
        e2 = 2 * err;
        if( e2 >= dy ) { err += dy; x1 += sx; }
        if( e2 <= dx ) { err += dx; y1 += sy; }
        step++;
        if( step > 3000 ) break;
    }
}

void ToggleHBondsMode( int ligandOnly )
{
    if( ligandOnly )
    {   if( ShowHBondsOverlay && HBondsLigandOnly )
            ShowHBondsOverlay = 0;
        else
        {   ShowHBondsOverlay = 1;
            HBondsLigandOnly = 1;
        }
    } else
    {   if( ShowHBondsOverlay && !HBondsLigandOnly )
            ShowHBondsOverlay = 0;
        else
        {   ShowHBondsOverlay = 1;
            HBondsLigandOnly = 0;
        }
    }

    if( ShowHBondsOverlay )
    {   RebuildInteractionCache();
        snprintf( CmdStatus, sizeof(CmdStatus), "%s (H:%d, Salt:%d, Metal:%d)",
                  HBondsLigandOnly ? TR(140) : TR(138), CountHBond, CountSalt, CountMetal );
    } else
    {   snprintf( CmdStatus, sizeof(CmdStatus), "%s", TR(139) );
    }
}

void DrawHBondsOverlay(void)
{
    int i;
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;

    if( !ShowHBondsOverlay || !Database )
        return;

    if( CachedHBGen != MoleculeGeneration || CachedLigMode != HBondsLigandOnly )
        RebuildInteractionCache();

    for( i = 0; i < NumEdges; i++ )
    {   Atom __far *a = Edges[i].a;
        Atom __far *b = Edges[i].b;
        Pixel col = (Edges[i].kind == INTERACT_METAL) ? 0x00E879F9 :
                    (Edges[i].kind == INTERACT_SALT)  ? 0x00FACC15 :
                                                        0x0038BDF8;
        int dash = (Edges[i].kind == INTERACT_METAL) ? 6 : 4;
        if( !a || !b ) continue;
        DrawDashed3DLine( a->x, a->y, b->x, b->y, col, dash );
    }

    /* Tegn kompakt fargeforklaring nederst til venstre */
    {   int boxW = 235;
        int boxH = 74;
        int bx = 12;
        int by = botY - boxH - 10;
        char buf[64];

        if( by > topY + 20 )
        {   FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

            SetFontSize( 10 );
            FillRectBuffer( bx + 10, by + 13, 14, 3, 0x0038BDF8 );
            snprintf( buf, sizeof(buf), "%s (%d)", TR(135), CountHBond );
            DrawBoldText( bx + 30, by + 18, buf, 4 );

            FillRectBuffer( bx + 10, by + 35, 14, 3, 0x00FACC15 );
            snprintf( buf, sizeof(buf), "%s (%d)", TR(136), CountSalt );
            DrawBoldText( bx + 30, by + 40, buf, 4 );

            FillRectBuffer( bx + 10, by + 57, 14, 3, 0x00E879F9 );
            snprintf( buf, sizeof(buf), "%s (%d)", TR(137), CountMetal );
            DrawBoldText( bx + 30, by + 62, buf, 4 );
        }
    }
}

static int BindingPocketActive = 0;

static void RunPocketCmd( const char *c )
{
    strncpy( CurLine, c, MAXLINELEN - 1 );
    CurLine[MAXLINELEN - 1] = '\0';
    ExecuteCommand();
}

void ToggleBindingPocket( double radiusAng )
{
    char cmd[128];
    if( !Database )
    {   snprintf( CmdStatus, sizeof(CmdStatus), "Last inn et protein med ligand forst (f.eks. 4HHB)" );
        return;
    }

    if( radiusAng <= 0.0 && BindingPocketActive )
    {   BindingPocketActive = 0;
        ShowHBondsOverlay = 0;
        HBondsLigandOnly = 0;
        RunPocketCmd( "select all" );
        RunPocketCmd( "wireframe off" );
        RunPocketCmd( "spacefill off" );
        RunPocketCmd( "backbone off" );
        RunPocketCmd( "ribbons" );
        RunPocketCmd( "color chain" );
        RunPocketCmd( "select hetero and not water" );
        RunPocketCmd( "wireframe 40" );
        RunPocketCmd( "spacefill 85" );
        RunPocketCmd( "color cpk" );
        RunPocketCmd( "select all" );
        snprintf( CmdStatus, sizeof(CmdStatus), "Bindingslomme-modus AV (normal proteinvisning)" );
        ReDrawFlag |= RFRefresh | RFColour;
        return;
    }

    if( radiusAng <= 0.0 ) radiusAng = 5.0;
    BindingPocketActive = 1;
    GL33AtomShaderMode = 0;

    /* 1. Dempet ryggrad for hele proteinet */
    RunPocketCmd( "select all" );
    RunPocketCmd( "wireframe off" );
    RunPocketCmd( "spacefill off" );
    RunPocketCmd( "ribbons off" );
    RunPocketCmd( "cartoons off" );
    RunPocketCmd( "backbone 55" );
    RunPocketCmd( "color" );

    /* 2. Fremhev alle aminosyrerester innenfor radiusAng (default 5.0 A) rundt liganden/metallionet */
    snprintf( cmd, sizeof(cmd), "select within(%.2f, hetero and not water) and protein", radiusAng );
    RunPocketCmd( cmd );
    RunPocketCmd( "wireframe 36" );
    RunPocketCmd( "spacefill 62" );
    RunPocketCmd( "color cpk" );

    /* 3. Fremhev selve liganden / hem-gruppen / metallionet tydelig i midten */
    RunPocketCmd( "select hetero and not water" );
    RunPocketCmd( "wireframe 48" );
    RunPocketCmd( "spacefill 92" );
    RunPocketCmd( "color cpk" );
    RunPocketCmd( "select all" );

    /* 4. Vis kun vekselvirkninger (H-bindinger, saltbroer, metallkoordinasjon) til liganden */
    ShowHBondsOverlay = 1;
    HBondsLigandOnly = 1;
    RebuildInteractionCache();

    snprintf( CmdStatus, sizeof(CmdStatus),
              "Bindingslomme (%.1f A): H-bindinger:%d, Saltbroer:%d, Metall:%d",
              radiusAng, CountHBond, CountSalt, CountMetal );
    ReDrawFlag |= RFRefresh | RFColour;
}

void ResetPocketState(void)
{
    BindingPocketActive = 0;
    ShowHBondsOverlay = 0;
    HBondsLigandOnly = 0;
}

void GetInteractionCounts( int *hb, int *salt, int *metal )
{
    RebuildInteractionCache();
    if( hb ) *hb = CountHBond;
    if( salt ) *salt = CountSalt;
    if( metal ) *metal = CountMetal;
}
