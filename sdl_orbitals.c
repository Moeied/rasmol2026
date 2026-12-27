#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "sdl_gui.h"

extern int EnzymeViewActive;
extern int ReactionViewActive;

int OrbitalViewActive = 0;
double OrbitalPhase = 0.0;
double OrbitalZoom = 1.0;
double OrbitalRotX = 0.28;
double OrbitalRotY = 0.35;
int OrbitalPaused = 0;

/* 1=Enkeltsenter (sp3/sp2/sp inkl. lone pairs), 2=Dobbel/Trippel C-C (sp2/sp), 3=Aromatisk ring (Benzen) */
static int OrbitalMode = 1;
static int OrbHybType = 3;      /* 3=sp3, 2=sp2, 1=sp */
static int OrbLonePairs = 0;    /* Antall frie elektronpar (f.eks. 1 for NH3, 2 for H2O) */
static char CenterSym[8] = "C";
static char LigandSym[8] = "H";
static char OrbitalTitle[160] = "sp3 Hybridization: Methane (CH4, 109.5 deg)";

int StartOrbitalSimulation( const char *arg )
{
    char clean[128] = "";
    int i, j = 0;
    if( arg )
    {   for( i = 0; arg[i] && j < 120; i++ )
            if( !isspace((unsigned char)arg[i]) )
                clean[j++] = (char)tolower((unsigned char)arg[i]);
    }
    clean[j] = '\0';

    OrbLonePairs = 0;
    strcpy( CenterSym, "C" );
    strcpy( LigandSym, "H" );

    if( strstr(clean, "benz") || strstr(clean, "c6h6") || !strcmp(clean, "4") )
    {   OrbitalMode = 3;
        OrbHybType = 2;
        snprintf( OrbitalTitle, sizeof(OrbitalTitle), "Aromatic sp2 Ring: Benzene (C6H6, Delocalized Pi)" );
    } else if( !strcmp(clean, "sp2") || strstr(clean, "c2h4") || strstr(clean, "eten") || strstr(clean, "ethene") || !strcmp(clean, "2") )
    {   OrbitalMode = 2;
        OrbHybType = 2;
        snprintf( OrbitalTitle, sizeof(OrbitalTitle), "sp2 Hybridization: Ethene (C2H4, 120 deg, 5 sigma + 1 pi)" );
    } else if( !strcmp(clean, "sp") || strstr(clean, "c2h2") || strstr(clean, "etyn") || strstr(clean, "ethyne") || !strcmp(clean, "3") )
    {   OrbitalMode = 2;
        OrbHybType = 1;
        snprintf( OrbitalTitle, sizeof(OrbitalTitle), "sp Hybridization: Ethyne (C2H2, 180 deg, 3 sigma + 2 pi)" );
    } else if( strstr(clean, "h2o") || strstr(clean, "water") || strstr(clean, "vann") )
    {   OrbitalMode = 1;
        OrbHybType = 3;
        OrbLonePairs = 2;
        strcpy( CenterSym, "O" );
        strcpy( LigandSym, "H" );
        snprintf( OrbitalTitle, sizeof(OrbitalTitle), "sp3 Hybridization: Water (H2O, Bent 104.5 deg, 2 LP)" );
    } else if( strstr(clean, "nh3") || strstr(clean, "ammon") )
    {   OrbitalMode = 1;
        OrbHybType = 3;
        OrbLonePairs = 1;
        strcpy( CenterSym, "N" );
        strcpy( LigandSym, "H" );
        snprintf( OrbitalTitle, sizeof(OrbitalTitle), "sp3 Hybridization: Ammonia (NH3, Pyramidal 107 deg, 1 LP)" );
    } else if( strstr(clean, "bf3") || strstr(clean, "bh3") )
    {   OrbitalMode = 1;
        OrbHybType = 2;
        OrbLonePairs = 0;
        strcpy( CenterSym, "B" );
        strcpy( LigandSym, strstr(clean, "bf3") ? "F" : "H" );
        snprintf( OrbitalTitle, sizeof(OrbitalTitle), "sp2 Hybridization: %s (Trigonal Planar 120 deg)", strstr(clean, "bf3") ? "BF3" : "BH3" );
    } else if( strstr(clean, "co2") || strstr(clean, "becl2") || strstr(clean, "beh2") )
    {   OrbitalMode = 1;
        OrbHybType = 1;
        OrbLonePairs = 0;
        strcpy( CenterSym, strstr(clean, "co2") ? "C" : "Be" );
        strcpy( LigandSym, strstr(clean, "co2") ? "O" : (strstr(clean, "cl") ? "Cl" : "H") );
        snprintf( OrbitalTitle, sizeof(OrbitalTitle), "sp Hybridization: %s (Linear 180 deg)", arg );
    } else if( strstr(clean, "ccl4") || strstr(clean, "cf4") || strstr(clean, "sih4") )
    {   OrbitalMode = 1;
        OrbHybType = 3;
        OrbLonePairs = 0;
        strcpy( CenterSym, strstr(clean, "si") ? "Si" : "C" );
        strcpy( LigandSym, strstr(clean, "cl") ? "Cl" : (strstr(clean, "f") ? "F" : "H") );
        snprintf( OrbitalTitle, sizeof(OrbitalTitle), "sp3 Hybridization: %s (Tetrahedral 109.5 deg)", arg );
    } else
    {   OrbitalMode = 1;
        OrbHybType = 3;
        OrbLonePairs = 0;
        strcpy( CenterSym, "C" );
        strcpy( LigandSym, "H" );
        snprintf( OrbitalTitle, sizeof(OrbitalTitle), "sp3 Hybridization: Methane (CH4, 109.5 deg, 4 sigma)" );
    }

    OrbitalPhase = 0.0;
    OrbitalZoom = 1.0;
    OrbitalRotX = 0.28;
    OrbitalRotY = 0.35;
    OrbitalPaused = 0;
    EnzymeViewActive = 0;
    ReactionViewActive = 0;
    NucleusViewActive = 0;
    AtomViewActive = 0;
    OrbitalViewActive = 1;
    ActiveMenu = -1;

    snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(142), OrbitalTitle );
    return 1;
}

void OpenOrbitalDialog(void)
{
    FILE *fp = NULL;
    char scriptPath[600];
    char choice[128] = "";
    char cmd[800];
    const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";

    GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
    snprintf( cmd, sizeof(cmd), "python \"%s\" --orbital-builder --lang \"%s\"", scriptPath, lf );
#else
    snprintf( cmd, sizeof(cmd), "python3 \"%s\" --orbital-builder --lang \"%s\"", scriptPath, lf );
#endif

    fp = popen( cmd, "r" );
    if( fp )
    {   if( fgets(choice, sizeof(choice), fp) )
        {   size_t l = strlen(choice);
            while( l > 0 && (choice[l-1] == '\n' || choice[l-1] == '\r') )
                choice[--l] = '\0';
        }
        pclose( fp );
    }

    if( GuiWindow )
        SDL_RaiseWindow( GuiWindow );

    if( choice[0] != '\0' )
    {   StartOrbitalSimulation( choice );
        TransferImage();
    }
}

static void ProjectOrb3D( double x, double y, double z, int cx, int cy, double scale,
                          int *sx, int *sy, double *depth )
{
    double cy_rot = cos(OrbitalRotY), sy_rot = sin(OrbitalRotY);
    double cx_rot = cos(OrbitalRotX), sx_rot = sin(OrbitalRotX);
    double x1 = x * cy_rot + z * sy_rot;
    double z1 = -x * sy_rot + z * cy_rot;
    double y2 = y * cx_rot - z1 * sx_rot;
    double z2 = y * sx_rot + z1 * cx_rot;
    double persp = 680.0 / (680.0 + z2);

    *sx = cx + (int)(x1 * scale * persp);
    *sy = cy + (int)(y2 * scale * persp);
    *depth = z2;
}

static void DrawOrbSphere( int cx, int cy, int rad, Pixel baseCol )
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
            diff = fmax( 0.22, -0.45 * nx - 0.55 * ny + 0.70 * nz );
            spec = pow( fmax(0.0, -0.40 * nx - 0.50 * ny + 0.77 * nz), 16.0 );
            r = (int)fmin( 255.0, br * diff + 185.0 * spec );
            g = (int)fmin( 255.0, bg * diff + 185.0 * spec );
            b = (int)fmin( 255.0, bb * diff + 185.0 * spec );
            row[px] = ((Pixel)r << 16) | ((Pixel)g << 8) | (Pixel)b;
        }
    }
}

/* Tegner en 3D-orbitaldrape med liten tekstetikett ved spissen */
static void DrawOrbitalLobe( double ox, double oy, double oz,
                             double dx, double dy, double dz,
                             double length, double maxRad, Pixel col,
                             int cx, int cy, double scale, const char *orbLabel )
{
    int s;
    int steps = 11;
    int tipX = cx, tipY = cy;
    double tipD = 0.0;

    for( s = 1; s <= steps; s++ )
    {   double f = (double)s / (double)steps;
        double dist = f * length;
        double profile = sin( f * 2.55 ) * f;
        int sx, sy, rad;
        double depth;
        if( profile < 0.08 ) profile = 0.08;
        ProjectOrb3D( ox + dx * dist, oy + dy * dist, oz + dz * dist, cx, cy, scale, &sx, &sy, &depth );
        rad = (int)(maxRad * profile * scale * (680.0 / (680.0 + depth)));
        DrawOrbSphere( sx, sy, rad, col );
    }

    if( orbLabel && orbLabel[0] )
    {   ProjectOrb3D( ox + dx * (length + 14.0), oy + dy * (length + 14.0), oz + dz * (length + 14.0),
                      cx, cy, scale, &tipX, &tipY, &tipD );
        SetFontSize( 9 );
        DrawBoldText( tipX - 14, tipY + 3, orbLabel, 4 );
    }
}

void DrawOrbitalSimulator(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int cx = XRange / 2;
    int cy = (topY + botY) / 2 + 8;
    double scale = (fmin(XRange, botY - topY) / 450.0) * OrbitalZoom;
    double t = OrbitalPhase / 16.0;
    double hybT, bondT;
    int phaseIdx;
    int k;

    if( t > 1.0 ) t = 1.0;

    if( t < 0.35 )
    {   phaseIdx = 1;
        hybT = 0.0;
        bondT = 0.0;
    } else if( t < 0.70 )
    {   double u = (t - 0.35) / 0.35;
        phaseIdx = 2;
        hybT = u * u * (3.0 - 2.0 * u);
        bondT = 0.0;
    } else
    {   double u = (t - 0.70) / 0.30;
        phaseIdx = 3;
        hybT = 1.0;
        bondT = u * u * (3.0 - 2.0 * u);
    }

    FillRectBuffer( 0, topY, XRange, botY - topY, 0x00070D19 );

    if( OrbitalMode == 1 )
    {   /* Enkeltsenter: sp3 (4 lober), sp2 (3 lober + 1 2p) eller sp (2 lober + 2 2p) */
        int nLobes = OrbHybType + 1; /* sp3->4, sp2->3, sp->2 */
        double pureDirs[4][3] = {
            { 0.0, 0.0, 0.0 },
            { 1.0, 0.0, 0.0 },
            { 0.0, 1.0, 0.0 },
            { 0.0, 0.0, 1.0 }
        };
        double targetDirs[4][3];
        const char *pureNames[4] = { "2s", "2px", "2py", "2pz" };

        if( nLobes == 4 )
        {   double d = 0.57735;

targetDirs[0][0] =  d; targetDirs[0][1] =  d; targetDirs[0][2] =  d;
targetDirs[1][0] = -d; targetDirs[1][1] = -d; targetDirs[1][2] =  d;
targetDirs[2][0] = -d; targetDirs[2][1] =  d; targetDirs[2][2] = -d;
targetDirs[3][0] =  d; targetDirs[3][1] = -d; targetDirs[3][2] = -d;
} else if( nLobes == 3 )
{   targetDirs[0][0] =  1.0; targetDirs[0][1] = 0.0; targetDirs[0][2] =  0.0;
targetDirs[1][0] = -0.5; targetDirs[1][1] = 0.0; targetDirs[1][2] =  0.866025;
targetDirs[2][0] = -0.5; targetDirs[2][1] = 0.0; targetDirs[2][2] = -0.866025;
} else
{   targetDirs[0][0] =  1.0; targetDirs[0][1] = 0.0; targetDirs[0][2] = 0.0;
targetDirs[1][0] = -1.0; targetDirs[1][1] = 0.0; targetDirs[1][2] = 0.0;
}
/* Sentralatom-kjerne med navn */
{   int csx, csy; double cd;
ProjectOrb3D( 0, 0, 0, cx, cy, scale, &csx, &csy, &cd );
DrawOrbSphere( csx, csy, (int)(12.0 * scale), 0x0094A3B8 );
SetFontSize( 10 );
DrawBoldText( csx - 6, csy - 18, CenterSym, 4 );
}
if( hybT < 0.95 )
{   int sx, sy; double d;
ProjectOrb3D( 0, 0, 0, cx, cy, scale, &sx, &sy, &d );
DrawOrbSphere( sx, sy, (int)(38.0 * (1.0 - hybT) * scale), 0x003B82F6 );
SetFontSize( 9 );
DrawBoldText( sx - 28, sy - 32, "2s", 4 );
}
for( k = 0; k < nLobes; k++ )
{   double dx = pureDirs[k][0] * (1.0 - hybT) + targetDirs[k][0] * hybT;
double dy = pureDirs[k][1] * (1.0 - hybT) + targetDirs[k][1] * hybT;
double dz = pureDirs[k][2] * (1.0 - hybT) + targetDirs[k][2] * hybT;
double len = sqrt( dx * dx + dy * dy + dz*dz );
char lbl[24];
if( len > 0.01 ) { dx /= len; dy /= len; dz /= len; }
if( hybT < 0.5 )
snprintf( lbl, sizeof(lbl), "%s", pureNames[k] );
else if( k < OrbLonePairs )
snprintf( lbl, sizeof(lbl), "%d sp%d (LP)", k + 1, OrbHybType );
else if( OrbHybType == 1 )
snprintf( lbl, sizeof(lbl), "%d sp", k + 1 );
else
snprintf( lbl, sizeof(lbl), "%d sp%d", k + 1, OrbHybType );
if( k > 0 || hybT > 0.05 )
{   Pixel lcol = (hybT > 0.5) ? ((k < OrbLonePairs) ? 0x00F59E0B : 0x0010B981) : 0x003B82F6;
DrawOrbitalLobe( 0, 0, 0, dx, dy, dz, 78.0 * (0.4 + 0.6 * hybT), 30.0, lcol, cx, cy, scale, lbl );
if( hybT < 0.85 && k > 0 )
DrawOrbitalLobe( 0, 0, 0, -dx, -dy, -dz, 68.0 * (1.0 - hybT), 26.0 * (1.0 - hybT), 0x003B82F6, cx, cy, scale, "" );
}
/* Tegn enten fritt elektronpar (LP) eller ligandatom med sigma-binding */
if( bondT > 0.02 )
{   if( k < OrbLonePairs )
{   int p;
for( p = 0; p < 2; p++ )
{   double ang = OrbitalPhase * 3.5 + k + p * 3.14159265;
int esx, esy; double ed;
ProjectOrb3D( targetDirs[k][0] * 58.0 + cos(ang) * 10.0,
targetDirs[k][1] * 58.0 + sin(ang) * 10.0,
targetDirs[k][2] * 58.0 + sin(ang * 1.3) * 10.0,
cx, cy, scale, &esx, &esy, &ed );
DrawOrbSphere( esx, esy, (int)(4.8 * scale), 0x00FACC15 );
}
} else
{   double hDist = 165.0 - bondT * 68.0;
double hx = targetDirs[k][0] * hDist;
double hy = targetDirs[k][1] * hDist;
double hz = targetDirs[k][2] * hDist;
int hsx, hsy; double hd;
char ligTxt[24];
snprintf( ligTxt, sizeof(ligTxt), "%s", LigandSym );
ProjectOrb3D( hx, hy, hz, cx, cy, scale, &hsx, &hsy, &hd );
DrawOrbSphere( hsx, hsy, (int)(22.0 * scale), 0x0038BDF8 );
DrawOrbSphere( hsx, hsy, (int)(7.0 * scale), 0x00EF4444 );
SetFontSize( 10 );
DrawBoldText( hsx + 12, hsy - 6, ligTxt, 4 );
if( bondT > 0.4 )
{   int p;
for( p = 0; p < 2; p++ )
{   double ang = OrbitalPhase * 3.5 + k + p * 3.14159265;
int esx, esy; double ed;
ProjectOrb3D( targetDirs[k][0] * 66.0 + cos(ang) * 9.0,
targetDirs[k][1] * 66.0 + sin(ang) * 9.0,
targetDirs[k][2] * 66.0 + sin(ang * 1.3) * 9.0,
cx, cy, scale, &esx, &esy, &ed );
DrawOrbSphere( esx, esy, (int)(4.5 * scale), 0x00FACC15 );
}
}
}
}
}
/* Uhybridiserte 2p-orbitaler for sp2 (1 stk) og sp (2 stk) /
if( OrbHybType <= 2 )
{   DrawOrbitalLobe( 0, 0, 0, 0, -1.0, 0, 76.0, 22.0, 0x00A855F7, cx, cy, scale, "2py (pi)" );
DrawOrbitalLobe( 0, 0, 0, 0,  1.0, 0, 76.0, 22.0, 0x00A855F7, cx, cy, scale, "" );
}
if( OrbHybType == 1 )
{   DrawOrbitalLobe( 0, 0, 0, 0, 0, -1.0, 76.0, 22.0, 0x00EC4899, cx, cy, scale, "2pz (pi)" );
DrawOrbitalLobe( 0, 0, 0, 0, 0,  1.0, 76.0, 22.0, 0x00EC4899, cx, cy, scale, "" );
}
} else if( OrbitalMode == 2 )
{   / Dobbel- / Trippelbinding (sp2 C2H4 eller sp C2H2) med tydelige orbitalnavn */
double cPos[2] = { -58.0, 58.0 };
int nPi = (OrbHybType == 2) ? 1 : 2;
int cIdx;
for( cIdx = 0; cIdx < 2; cIdx++ )
{   double cx0 = cPos[cIdx];
double dirToOther = (cIdx == 0) ? 1.0 : -1.0;
int csx, csy; double cd;
ProjectOrb3D( cx0, 0, 0, cx, cy, scale, &csx, &csy, &cd );
DrawOrbSphere( csx, csy, (int)(11.0 * scale), 0x0094A3B8 );
DrawOrbitalLobe( cx0, 0, 0, dirToOther, 0, 0, 62.0, 25.0, 0x0010B981, cx, cy, scale,
(OrbHybType == 2) ? "1 sp2" : "1 sp" );
if( OrbHybType == 2 )
{   double sgn[2] = { -1.0, 1.0 };
for( k = 0; k < 2; k++ )
{   double dx = -dirToOther * 0.5;
double dz = sgn[k] * 0.866025;
char lbl[16];
snprintf( lbl, sizeof(lbl), "%d sp2", k + 2 );
DrawOrbitalLobe( cx0, 0, 0, dx, 0, dz, 68.0, 24.0, 0x0010B981, cx, cy, scale, lbl );
if( bondT > 0.05 )
{   double hDist = 145.0 - bondT * 58.0;
int hsx, hsy; double hd;
ProjectOrb3D( cx0 + dx * hDist, 0, dz * hDist, cx, cy, scale, &hsx, &hsy, &hd );
DrawOrbSphere( hsx, hsy, (int)(20.0 * scale), 0x0038BDF8 );
DrawOrbSphere( hsx, hsy, (int)(6.0 * scale), 0x00EF4444 );
}
}
} else
{   double dx = -dirToOther;
DrawOrbitalLobe( cx0, 0, 0, dx, 0, 0, 68.0, 24.0, 0x0010B981, cx, cy, scale, "2 sp" );
if( bondT > 0.05 )
{   double hDist = 145.0 - bondT * 58.0;
int hsx, hsy; double hd;
ProjectOrb3D( cx0 + dx * hDist, 0, 0, cx, cy, scale, &hsx, &hsy, &hd );
DrawOrbSphere( hsx, hsy, (int)(20.0 * scale), 0x0038BDF8 );
DrawOrbSphere( hsx, hsy, (int)(6.0 * scale), 0x00EF4444 );
}
}
DrawOrbitalLobe( cx0, 0, 0, 0, -1.0, 0, 74.0, 22.0, 0x00A855F7, cx, cy, scale, "2py (pi)" );
DrawOrbitalLobe( cx0, 0, 0, 0,  1.0, 0, 74.0, 22.0, 0x00A855F7, cx, cy, scale, "" );
if( nPi == 2 )
{   DrawOrbitalLobe( cx0, 0, 0, 0, 0, -1.0, 74.0, 22.0, 0x00EC4899, cx, cy, scale, "2pz (pi)" );
DrawOrbitalLobe( cx0, 0, 0, 0, 0,  1.0, 74.0, 22.0, 0x00EC4899, cx, cy, scale, "" );
}
}
if( bondT > 0.25 )
{   int p;
for( p = 0; p < 2; p++ )
{   double ang = OrbitalPhase * 3.4 + p * 3.14159265;
int esx, esy; double ed;
ProjectOrb3D( sin(ang) * 24.0, cos(ang) * 7.0, sin(ang) * 7.0, cx, cy, scale, &esx, &esy, &ed );
DrawOrbSphere( esx, esy, (int)(4.5 * scale), 0x00FACC15 );
}
for( p = 0; p < 2; p++ )
{   double ang = OrbitalPhase * 2.8 + p * 3.14159265;
double py = (p == 0 ? -46.0 : 46.0) + sin(ang * 2.0) * 6.0;
int esx, esy; double ed;
ProjectOrb3D( cos(ang) * 48.0, py, sin(ang) * 14.0, cx, cy, scale, &esx, &esy, &ed );
DrawOrbSphere( esx, esy, (int)(4.8 * scale), 0x00E879F9 );
}
if( nPi == 2 )
{   for( p = 0; p < 2; p++ )
{   double ang = OrbitalPhase * 2.8 + 1.57 + p * 3.14159265;
double pz = (p == 0 ? -46.0 : 46.0) + sin(ang * 2.0) * 6.0;
int esx, esy; double ed;
ProjectOrb3D( cos(ang) * 48.0, sin(ang) * 14.0, pz, cx, cy, scale, &esx, &esy, &ed );
DrawOrbSphere( esx, esy, (int)(4.8 * scale), 0x00F472B6 );
}
}
}
} else
{   /* Benzen (C6H6) med etiketter på sp2 og 2p(pi) */
double ringR = 92.0;
for( k = 0; k < 6; k++ )
{   double a = (6.2831853 * k) / 6.0;
double nextA = (6.2831853 * (k + 1)) / 6.0;
double x1 = cos(a) * ringR, z1 = sin(a) * ringR;
double x2 = cos(nextA) * ringR, z2 = sin(nextA) * ringR;
int sx1, sy1, sx2, sy2, hsx, hsy, s;
double d1, d2, hd;
ProjectOrb3D( x1, 0, z1, cx, cy, scale, &sx1, &sy1, &d1 );
ProjectOrb3D( x2, 0, z2, cx, cy, scale, &sx2, &sy2, &d2 );
for( s = 0; s <= 18; s++ )
{   double f = (double)s / 18.0;
FillRectBuffer( sx1 + (int)((sx2 - sx1) * f) - 1,
sy1 + (int)((sy2 - sy1) * f) - 1, 3, 3, 0x0010B981 );
}
DrawOrbSphere( sx1, sy1, (int)(9.0 * scale), 0x0094A3B8 );
ProjectOrb3D( cos(a) * (ringR + 54.0), 0, sin(a) * (ringR + 54.0), cx, cy, scale, &hsx, &hsy, &hd );
DrawOrbSphere( hsx, hsy, (int)(13.0 * scale), 0x0038BDF8 );
DrawOrbSphere( hsx, hsy, (int)(4.5 * scale), 0x00EF4444 );
DrawOrbitalLobe( x1, 0, z1, 0, -1.0, 0, 56.0, 17.0, 0x00A855F7, cx, cy, scale, (k == 0) ? "2p (pi)" : "" );
DrawOrbitalLobe( x1, 0, z1, 0,  1.0, 0, 56.0, 17.0, 0x00A855F7, cx, cy, scale, "" );
}
for( k = 0; k < 6; k++ )
{   double a = OrbitalPhase * 1.9 + (6.2831853 * k) / 6.0;
double py = (k % 2 == 0) ? -38.0 : 38.0;
int esx, esy; double ed;
ProjectOrb3D( cos(a) * ringR, py, sin(a) * ringR, cx, cy, scale, &esx, &esy, &ed );
DrawOrbSphere( esx, esy, (int)(5.2 * scale), 0x00E879F9 );
}
}
SetFontSize( 12 );
{   const char *pStr = (phaseIdx == 1) ? TR(145) :
(phaseIdx == 2) ? TR(146) : TR(147);
DrawBoldText( 16, topY + 14, pStr, 4 );
}
SetFontSize( 13 );
DrawBoldText( 16, botY - 42, OrbitalTitle, 4 );
SetFontSize( 10 );
DrawBoldText( 16, botY - 20, TR(112), 4 );
{   int boxW = 230;
int boxH = 92;
int bx = XRange - boxW - 14;
int by = botY - boxH - 12;
Pixel cols[4] = { 0x0010B981, 0x00A855F7, 0x00FACC15, 0x00E879F9 };
int trIdx[4]  = { 148, 149, 150, 151 };
if( bx > 240 )
{   FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
FillRectBuffer( bx, by, boxW, 1, 0x00334155 );
FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );
SetFontSize( 10 );
for( k = 0; k < 4; k++ )
{   int iy = by + 13 + k * 20;
DrawOrbSphere( bx + 14, iy, 5, cols[k] );
DrawBoldText( bx + 26, iy - 5, TR(trIdx[k]), 4 );
}
}
}
}
