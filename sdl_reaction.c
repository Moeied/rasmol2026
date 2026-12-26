#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "sdl_gui.h"

int ReactionViewActive = 0;
double ReactPhase = 0.0;
double ReactZoom = 1.0;
double ReactRotX = 0.25;
double ReactRotY = 0.0;
int ReactPaused = 0;

#define MAX_REACT_ATOMS 16
#define MAX_REACT_BONDS 24

typedef struct {
    const char *sym;
    int z;
    int neutrons;
    int valence;
    int maxValence;
    double eneg;
    Pixel col;
} ReactElemInfo;

static const ReactElemInfo ReactElems[] = {
    { "H",   1,  0, 1, 2, 2.20, 0x00F8FAFC },
    { "HE",  2,  2, 2, 2, 0.00, 0x00D9FFFF },
    { "LI",  3,  4, 1, 8, 0.98, 0x00CC80FF },
    { "BE",  4,  5, 2, 8, 1.57, 0x00C2FF00 },
    { "B",   5,  6, 3, 8, 2.04, 0x00FFB5B5 },
    { "C",   6,  6, 4, 8, 2.55, 0x00909090 },
    { "N",   7,  7, 5, 8, 3.04, 0x003050F8 },
    { "O",   8,  8, 6, 8, 3.44, 0x00FF2020 },
    { "F",   9, 10, 7, 8, 3.98, 0x0090E050 },
    { "NE", 10, 10, 8, 8, 0.00, 0x00B3E3F5 },
    { "NA", 11, 12, 1, 8, 0.93, 0x00AB5CF2 },
    { "MG", 12, 12, 2, 8, 1.31, 0x008AFF00 },
    { "AL", 13, 14, 3, 8, 1.61, 0x00BFA6A6 },
    { "SI", 14, 14, 4, 8, 1.90, 0x00F0C8A0 },
    { "P",  15, 16, 5, 8, 2.19, 0x00FF8000 },
    { "S",  16, 16, 6, 8, 2.58, 0x00FFFF30 },
    { "CL", 17, 18, 7, 8, 3.16, 0x001FF01F },
    { "K",  19, 20, 1, 8, 0.82, 0x008F40D4 },
    { "CA", 20, 20, 2, 8, 1.00, 0x003DFF00 },
    { "FE", 26, 30, 2, 8, 1.83, 0x00E06633 },
    { "CU", 29, 35, 2, 8, 1.90, 0x00C88033 },
    { "ZN", 30, 35, 2, 8, 1.65, 0x007D80B0 },
    { "BR", 35, 45, 7, 8, 2.96, 0x00A62929 },
    { "I",  53, 74, 7, 8, 2.66, 0x00940094 }
};
#define NUM_REACT_ELEMS ((int)(sizeof(ReactElems)/sizeof(ReactElems[0])))

typedef struct {
    int elemIdx;
    double sx, sy, sz;
    double ex, ey, ez;
    int charge;
    int valenceCount;
} ReactAtomNode;

typedef struct {
    int a, b;
    int order;
    int ionic;
} ReactBondEdge;

static ReactAtomNode RAtoms[MAX_REACT_ATOMS];
static int NumRAtoms = 0;
static ReactBondEdge RBonds[MAX_REACT_BONDS];
static int NumRBonds = 0;
static char ReactionTitle[160] = "2H + O -> H2O";
static int HasIonicBond = 0;

static int LookupReactElem( const char *sym )
{
    char up[8];
    int i, j = 0;
    for( i = 0; sym[i] && j < 4; i++ )
        if( isalpha((unsigned char)sym[i]) )
            up[j++] = (char)toupper((unsigned char)sym[i]);
    up[j] = '\0';

    for( i = 0; i < NUM_REACT_ELEMS; i++ )
        if( !strcmp(up, ReactElems[i].sym) )
            return i;
    return -1;
}

static int ParseFormulaSide( const char *side, int *atomElemList, int maxAtoms )
{
    const char *p = side;
    int count = 0;

    while( *p )
    {   int coeff = 1;
        int termStart = count;

        while( *p == ' ' || *p == '\t' || *p == '+' )
            p++;
        if( !*p ) break;

        if( isdigit((unsigned char)*p) )
        {   coeff = 0;
            while( isdigit((unsigned char)*p) )
                coeff = coeff * 10 + (*p++ - '0');
            if( coeff <= 0 ) coeff = 1;
        }

        while( *p && *p != '+' && !isspace((unsigned char)*p) )
        {   char sym[4] = {0};
            int sub = 1;
            int eIdx, k;

            if( !isupper((unsigned char)*p) )
            {   p++;
                continue;
            }
            sym[0] = *p++;
            if( islower((unsigned char)*p) )
                sym[1] = *p++;

            if( isdigit((unsigned char)*p) )
            {   sub = 0;
                while( isdigit((unsigned char)*p) )
                    sub = sub * 10 + (*p++ - '0');
                if( sub <= 0 ) sub = 1;
            }

            eIdx = LookupReactElem( sym );
            if( eIdx < 0 ) return -1;

            for( k = 0; k < sub && count < maxAtoms; k++ )
                atomElemList[count++] = eIdx;
        }

        {   int termLen = count - termStart;
            int c, k;
            for( c = 1; c < coeff; c++ )
                for( k = 0; k < termLen && count < maxAtoms; k++ )
                    atomElemList[count++] = atomElemList[termStart + k];
        }
    }
    return count;
}

static void BuildReactionGeometry( const int *elems, int n )
{
    int i, k, center = 0;
    int bestNeed = -1;
    int ligs[MAX_REACT_ATOMS];
    int numLigs = 0;

    NumRAtoms = n;
    NumRBonds = 0;
    HasIonicBond = 0;

    for( i = 0; i < n; i++ )
    {   double ang = (6.2831853 * i) / (double)n;
        double rad = (n == 1) ? 0.0 : 210.0;
        RAtoms[i].elemIdx = elems[i];
        RAtoms[i].charge = 0;
        RAtoms[i].valenceCount = ReactElems[elems[i]].valence;
        RAtoms[i].sx = cos(ang) * rad;
        RAtoms[i].sy = sin(ang) * rad * 0.75;
        RAtoms[i].sz = ((i % 2 == 0) ? 1.0 : -1.0) * 55.0;
        RAtoms[i].ex = 0.0;
        RAtoms[i].ey = 0.0;
        RAtoms[i].ez = 0.0;
    }

    if( n <= 1 ) return;

    for( i = 0; i < n; i++ )
    {   const ReactElemInfo *ei = &ReactElems[elems[i]];
        int need = ei->maxValence - ei->valence;
        if( ei->z == 1 ) need = 1;
        if( ei->z != 1 && need > bestNeed )
        {   bestNeed = need;
            center = i;
        }
    }

    RAtoms[center].ex = 0.0;
    RAtoms[center].ey = 0.0;
    RAtoms[center].ez = 0.0;

    for( i = 0; i < n; i++ )
        if( i != center )
            ligs[numLigs++] = i;

    {   const ReactElemInfo *ce = &ReactElems[RAtoms[center].elemIdx];
        int remCenterNeed = (ce->z == 1) ? 1 : (ce->maxValence - ce->valence);
        int lonePairs = (ce->valence - numLigs) / 2;
        double bondLen = 118.0;
        if( lonePairs < 0 ) lonePairs = 0;

        for( k = 0; k < numLigs; k++ )
        {   int li = ligs[k];
            const ReactElemInfo *le = &ReactElems[RAtoms[li].elemIdx];
            double dEN = fabs( ce->eneg - le->eneg );
            int lNeed = (le->z == 1) ? 1 : (le->maxValence - le->valence);

            if( dEN >= 1.70 && ce->eneg > 0.1 && le->eneg > 0.1 )
            {   int donor = (ce->eneg < le->eneg) ? center : li;
                int accep = (ce->eneg < le->eneg) ? li : center;
                int xfer  = RAtoms[donor].valenceCount;
                int space = ReactElems[RAtoms[accep].elemIdx].maxValence - RAtoms[accep].valenceCount;
                if( xfer > space ) xfer = space;
                if( xfer <= 0 ) xfer = 1;

                RAtoms[donor].charge += xfer;
                RAtoms[accep].charge -= xfer;
                RAtoms[donor].valenceCount -= xfer;
                RAtoms[accep].valenceCount += xfer;

                RBonds[NumRBonds].a = center;
                RBonds[NumRBonds].b = li;
                RBonds[NumRBonds].order = xfer;
                RBonds[NumRBonds].ionic = 1;
                NumRBonds++;
                HasIonicBond = 1;
            } else
            {   int order = 1;
                if( numLigs == 1 )
                {   order = (remCenterNeed < lNeed) ? remCenterNeed : lNeed;
                    if( order < 1 ) order = 1;
                    if( order > 3 ) order = 3;
                } else if( remCenterNeed > numLigs && lNeed >= 2 )
                {   order = 2;
                    remCenterNeed -= 1;
                }
                RBonds[NumRBonds].a = center;
                RBonds[NumRBonds].b = li;
                RBonds[NumRBonds].order = order;
                RBonds[NumRBonds].ionic = 0;
                NumRBonds++;
            }
        }

        if( numLigs == 1 )
        {   RAtoms[ligs[0]].ex = bondLen;
            RAtoms[ligs[0]].ey = 0.0;
            RAtoms[ligs[0]].ez = 0.0;
            RAtoms[center].ex = -bondLen * 0.45;
        } else if( numLigs == 2 )
        {   double deg = (lonePairs > 0) ? 52.25 : 90.0;
            double halfAng = deg * 0.01745329;
            RAtoms[ligs[0]].ex = -sin(halfAng) * bondLen;
            RAtoms[ligs[0]].ey =  cos(halfAng) * bondLen;
            RAtoms[ligs[1]].ex =  sin(halfAng) * bondLen;
            RAtoms[ligs[1]].ey =  cos(halfAng) * bondLen;
        } else if( numLigs == 3 )
        {   double dropY = (lonePairs > 0) ? 42.0 : 0.0;
            double rXZ = sqrt( bondLen * bondLen - dropY * dropY );
            for( k = 0; k < 3; k++ )
            {   double a = (6.2831853 * k) / 3.0;
                RAtoms[ligs[k]].ex = cos(a) * rXZ;
                RAtoms[ligs[k]].ey = dropY;
                RAtoms[ligs[k]].ez = sin(a) * rXZ;
            }
        } else
        {   double d = bondLen / 1.7320508;
            double coords[4][3] = {
                {  d,  d,  d },
                { -d, -d,  d },
                { -d,  d, -d },
                {  d, -d, -d }
            };
            for( k = 0; k < numLigs && k < 4; k++ )
            {   RAtoms[ligs[k]].ex = coords[k][0];
                RAtoms[ligs[k]].ey = coords[k][1];
                RAtoms[ligs[k]].ez = coords[k][2];
            }
            for( k = 4; k < numLigs; k++ )
            {   double a = (6.2831853 * k) / (double)numLigs;
                RAtoms[ligs[k]].ex = cos(a) * bondLen;
                RAtoms[ligs[k]].ey = 0.0;
                RAtoms[ligs[k]].ez = sin(a) * bondLen;
            }
        }
    }
}

int StartReactionFromEquation( const char *eq )
{
    char buf[256];
    char *arrow;
    int elems[MAX_REACT_ATOMS];
    int count;

    if( !eq || !*eq ) return 0;
    strncpy( buf, eq, sizeof(buf) - 1 );
    buf[sizeof(buf) - 1] = '\0';

    arrow = strstr( buf, "->" );
    if( !arrow ) arrow = strchr( buf, '=' );
    if( arrow ) *arrow = '\0';

    count = ParseFormulaSide( buf, elems, MAX_REACT_ATOMS );
    if( count <= 0 )
    {   snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(115), eq );
        return 0;
    }

    strncpy( ReactionTitle, eq, sizeof(ReactionTitle) - 1 );
    ReactionTitle[sizeof(ReactionTitle) - 1] = '\0';

    BuildReactionGeometry( elems, count );
    ReactPhase = 0.0;
    ReactZoom = 1.0;
    ReactRotX = 0.22;
    ReactRotY = 0.0;
    ReactPaused = 0;
    NucleusViewActive = 0;
    AtomViewActive = 0;
    ReactionViewActive = 1;
    ActiveMenu = -1;

    snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(104), ReactionTitle );
    return 1;
}

void OpenReactionDialog(void)
{
    FILE *fp = NULL;
    char scriptPath[600];
    char eqLine[256] = "";
    char cmd[800];
    const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";

    GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
    snprintf( cmd, sizeof(cmd), "python \"%s\" --reaction-builder --lang \"%s\"", scriptPath, lf );
#else
    snprintf( cmd, sizeof(cmd), "python3 \"%s\" --reaction-builder --lang \"%s\"", scriptPath, lf );
#endif

    fp = popen( cmd, "r" );
    if( fp )
    {   if( fgets(eqLine, sizeof(eqLine), fp) )
        {   size_t l = strlen(eqLine);
            while( l > 0 && (eqLine[l-1] == '\n' || eqLine[l-1] == '\r') )
                eqLine[--l] = '\0';
        }
        pclose( fp );
    }

    if( GuiWindow )
        SDL_RaiseWindow( GuiWindow );

    if( eqLine[0] != '\0' )
    {   StartReactionFromEquation( eqLine );
        TransferImage();
    }
}

static void ProjectReact3D( double x, double y, double z, int cx, int cy, double scale,
                            int *sx, int *sy, double *depth )
{
    double cy_rot = cos(ReactRotY), sy_rot = sin(ReactRotY);
    double cx_rot = cos(ReactRotX), sx_rot = sin(ReactRotX);
    double x1 = x * cy_rot + z * sy_rot;
    double z1 = -x * sy_rot + z * cy_rot;
    double y2 = y * cx_rot - z1 * sx_rot;
    double z2 = y * sx_rot + z1 * cx_rot;
    double persp = 650.0 / (650.0 + z2);

    *sx = cx + (int)(x1 * scale * persp);
    *sy = cy + (int)(y2 * scale * persp);
    *depth = z2;
}

static void DrawShadedBall( int cx, int cy, int rad, Pixel baseCol )
{
    int dy, dx;
    int br = (baseCol >> 16) & 0xFF;
    int bg = (baseCol >> 8)  & 0xFF;
    int bb =  baseCol        & 0xFF;
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int r2 = rad * rad;

    if( rad < 2 ) rad = 2;
    for( dy = -rad; dy <= rad; dy++ )
    {   int py = cy + dy;
        Pixel *row;
        if( py < topY || py >= botY ) continue;
        row = FBuffer + (Long)py * XRange;
        for( dx = -rad; dx <= rad; dx++ )
        {   int px = cx + dx;
            int d2 = dx * dx + dy * dy;
            double nx, ny, nz, diff, spec;
            int r, g, b;
            if( px < 0 || px >= XRange || d2 > r2 ) continue;
            nx = (double)dx / (double)rad;
            ny = (double)dy / (double)rad;
            nz = sqrt( fmax(0.0, 1.0 - (nx * nx + ny * ny)) );
            diff = fmax( 0.18, -0.45 * nx - 0.55 * ny + 0.70 * nz );
            spec = pow( fmax(0.0, -0.40 * nx - 0.50 * ny + 0.77 * nz), 18.0 );
            r = (int)fmin( 255.0, br * diff + 210.0 * spec );
            g = (int)fmin( 255.0, bg * diff + 210.0 * spec );
            b = (int)fmin( 255.0, bb * diff + 210.0 * spec );
            row[px] = ((Pixel)r << 16) | ((Pixel)g << 8) | (Pixel)b;
        }
    }
}

void DrawReactionSimulator(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int cx = XRange / 2;
    int cy = (topY + botY) / 2 + 8;
    double scale = (fmin(XRange, botY - topY) / 480.0) * ReactZoom;
    double t, moveT, bondT;
    int phaseIdx;
    int i, j;
    double curX[MAX_REACT_ATOMS], curY[MAX_REACT_ATOMS], curZ[MAX_REACT_ATOMS];

    FillRectBuffer( 0, topY, XRange, botY - topY, 0x00070D19 );

    t = ReactPhase / 18.0;
    if( t > 1.0 ) t = 1.0;

    if( t < 0.38 )
    {   phaseIdx = 1;
        moveT = (t / 0.38) * 0.62;
        bondT = 0.0;
    } else if( t < 0.78 )
    {   double u = (t - 0.38) / 0.40;
        phaseIdx = 2;
        moveT = 0.62 + u * 0.38;
        bondT = u;
    } else
    {   phaseIdx = 3;
        moveT = 1.0;
        bondT = 1.0;
    }

    moveT = moveT * moveT * (3.0 - 2.0 * moveT);

    for( i = 0; i < NumRAtoms; i++ )
    {   curX[i] = RAtoms[i].sx + (RAtoms[i].ex - RAtoms[i].sx) * moveT;
        curY[i] = RAtoms[i].sy + (RAtoms[i].ey - RAtoms[i].sy) * moveT;
        curZ[i] = RAtoms[i].sz + (RAtoms[i].ez - RAtoms[i].sz) * moveT;
    }

    if( bondT > 0.05 )
    {   for( i = 0; i < NumRBonds; i++ )
        {   int a = RBonds[i].a;
            int b = RBonds[i].b;
            int x1, y1, x2, y2, s, ord;
            double d1, d2;
            Pixel bcol = RBonds[i].ionic ? 0x00F59E0B : 0x0038BDF8;
            ProjectReact3D( curX[a], curY[a], curZ[a], cx, cy, scale, &x1, &y1, &d1 );
            ProjectReact3D( curX[b], curY[b], curZ[b], cx, cy, scale, &x2, &y2, &d2 );

            for( s = 0; s <= 40; s++ )
            {   double f = (double)s / 40.0;
                int px, py;
                if( RBonds[i].ionic && (s % 4) >= 2 ) continue;
                px = x1 + (int)((x2 - x1) * f);
                py = y1 + (int)((y2 - y1) * f);
                for( ord = 0; ord < RBonds[i].order; ord++ )
                {   int off = (ord - (RBonds[i].order - 1) / 2) * 5;
                    FillRectBuffer( px - 1, py + off - 1, 3, 3, bcol );
                }
            }
        }
    }

    for( i = 0; i < NumRAtoms; i++ )
    {   const ReactElemInfo *ei = &ReactElems[RAtoms[i].elemIdx];
        int sx, sy, a, totNuc, vCount;
        double depth;
        int nucR = (int)((10.0 + sqrt((double)ei->z) * 4.2) * scale);
        int shellR = (int)((36.0 + (ei->z > 2 ? 18.0 : 0.0)) * scale);
        char tag[24];

        ProjectReact3D( curX[i], curY[i], curZ[i], cx, cy, scale, &sx, &sy, &depth );

        for( a = 0; a < 72; a++ )
        {   double ang = (6.2831853 * a) / 72.0;
            int ex = sx + (int)(cos(ang) * shellR);
            int ey = sy + (int)(sin(ang) * shellR * 0.85);
            FillRectBuffer( ex, ey, 1, 1, 0x001E3A5F );
        }

        totNuc = ei->z + ei->neutrons;
        if( totNuc > 24 ) totNuc = 24;
        for( j = 0; j < totNuc; j++ )
        {   double phi = j * 2.39996 + ReactPhase * 0.6;
            double rr = (totNuc == 1) ? 0.0 : (nucR * 0.45 * sqrt((double)j / (double)totNuc));
            int nx = sx + (int)(cos(phi) * rr);
            int ny = sy + (int)(sin(phi) * rr);
            Pixel ncol = (j % 2 == 0) ? 0x00EF4444 : 0x003B82F6;
            DrawShadedBall( nx, ny, (int)fmax(3.0, nucR * 0.42), ncol );
        }

        vCount = ei->valence;
        for( j = 0; j < vCount; j++ )
        {   double orbAng = ReactPhase * 2.4 + (6.2831853 * j) / (double)vCount;
            double ex = curX[i] + cos(orbAng) * 48.0;
            double ey = curY[i] + sin(orbAng) * 42.0;
            double ez = curZ[i] + sin(orbAng * 1.3) * 28.0;
            int esx, esy;
            double edepth;

            if( RAtoms[i].charge > 0 && j < RAtoms[i].charge && bondT > 0.0 )
            {   int b;
                for( b = 0; b < NumRBonds; b++ )
                {   if( RBonds[b].ionic && (RBonds[b].a == i || RBonds[b].b == i) )
                    {   int partner = (RBonds[b].a == i) ? RBonds[b].b : RBonds[b].a;
                        double px = curX[partner] + cos(orbAng + 1.0) * 52.0;
                        double py = curY[partner] + sin(orbAng + 1.0) * 46.0;
                        double pz = curZ[partner] + sin(orbAng) * 25.0;
                        ex = ex + (px - ex) * bondT;
                        ey = ey + (py - ey) * bondT;
                        ez = ez + (pz - ez) * bondT;
                        break;
                    }
                }
            }

            ProjectReact3D( ex, ey, ez, cx, cy, scale, &esx, &esy, &edepth );
            DrawShadedBall( esx, esy, (int)fmax(3.0, 4.5 * scale), 0x0038BDF8 );
        }

        if( bondT > 0.7 && RAtoms[i].charge != 0 )
        {   if( RAtoms[i].charge == 1 ) snprintf( tag, sizeof(tag), "%s+", ei->sym );
            else if( RAtoms[i].charge == -1 ) snprintf( tag, sizeof(tag), "%s-", ei->sym );
            else if( RAtoms[i].charge > 1 ) snprintf( tag, sizeof(tag), "%s%d+", ei->sym, RAtoms[i].charge );
            else snprintf( tag, sizeof(tag), "%s%d-", ei->sym, -RAtoms[i].charge );
        } else
        {   snprintf( tag, sizeof(tag), "%s", ei->sym );
        }
        SetFontSize( 12 );
        DrawBoldText( sx - 10, sy - nucR - 18, tag, 4 );
    }

    if( bondT > 0.05 )
    {   for( i = 0; i < NumRBonds; i++ )
        {   int a, b, ord, pair;
            double mx, my, mz, dx, dy, dz;
            if( RBonds[i].ionic ) continue;
            a = RBonds[i].a;
            b = RBonds[i].b;
            mx = (curX[a] + curX[b]) * 0.5;
            my = (curY[a] + curY[b]) * 0.5;
            mz = (curZ[a] + curZ[b]) * 0.5;
            dx = curX[b] - curX[a];
            dy = curY[b] - curY[a];
            dz = curZ[b] - curZ[a];

            for( ord = 0; ord < RBonds[i].order; ord++ )
            {   for( pair = 0; pair < 2; pair++ )
                {   double ph = ReactPhase * 3.2 + ord * 1.1 + pair * 3.14159265;
                    double along = sin(ph) * 0.45 * bondT;
                    double perp  = sin(2.0 * ph) * 22.0 * bondT;
                    double ex = mx + dx * along - (dy * 0.01) * perp;
                    double ey = my + dy * along + perp;
                    double ez = mz + dz * along + cos(ph) * 18.0 * bondT;
                    int esx, esy;
                    double edepth;
                    ProjectReact3D( ex, ey, ez, cx, cy, scale, &esx, &esy, &edepth );
                    DrawShadedBall( esx, esy, (int)fmax(3.5, 5.0 * scale), 0x00FACC15 );
                }
            }
        }
    }

    SetFontSize( 14 );
    DrawBoldText( 16, topY + 12, ReactionTitle, 4 );

    SetFontSize( 12 );
    {   const char *phaseStr = (phaseIdx == 1) ? TR(108) :
                               (phaseIdx == 2) ? (HasIonicBond ? TR(110) : TR(109)) :
                                                 TR(111);
        DrawBoldText( 16, topY + 34, phaseStr, 4 );
    }

    SetFontSize( 10 );
    DrawBoldText( 16, botY - 22, TR(112), 4 );
}
