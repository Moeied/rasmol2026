#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "sdl_gui.h"

int VseprViewActive = 0;
double VseprZoom = 1.0;
double VseprRotX = 0.32;
double VseprRotY = 0.45;
int VseprAutoRot = 1;

static int VseprIdx = 3;         /* Starter på Tetraedrisk (CH4, 109.5°) */
static int ShowLonePairs = 1;

typedef struct {
    const char *formula;
    const char *geomName;
    const char *hybrid;
    const char *angles;
    const char *example;
    int bondCount;
    int loneCount;
    double dirs[6][3];           /* Enhetsvektorer for bindende atomer først, deretter frie elektronpar */
} VseprSpec;

static const VseprSpec VseprList[13] = {
    { "AX2", "Linear", "sp", "180.0 deg", "CO2, BeCl2, HCN", 2, 0,
      { { 1.0, 0.0, 0.0}, {-1.0, 0.0, 0.0}, {0,0,0}, {0,0,0}, {0,0,0}, {0,0,0} } },
    { "AX3", "Trigonal Planar", "sp2", "120.0 deg", "BF3, SO3, CO3(2-)", 3, 0,
      { { 1.0, 0.0, 0.0}, {-0.5, 0.0, 0.866}, {-0.5, 0.0, -0.866}, {0,0,0}, {0,0,0}, {0,0,0} } },
    { "AX2E1", "Bent (V-shaped)", "sp2", "~119.0 deg (<120)", "SO2, O3, NO2(-)", 2, 1,
      { {-0.515, 0.0, 0.857}, {-0.515, 0.0, -0.857}, {1.0, 0.0, 0.0}, {0,0,0}, {0,0,0}, {0,0,0} } },
    { "AX4", "Tetrahedral", "sp3", "109.5 deg", "CH4, NH4(+), CCl4", 4, 0,
      { { 0.0, -1.0, 0.0}, { 0.943, 0.333, 0.0}, {-0.471, 0.333, 0.816}, {-0.471, 0.333, -0.816}, {0,0,0}, {0,0,0} } },
    { "AX3E1", "Trigonal Pyramidal", "sp3", "107.0 deg (<109.5)", "NH3, PCl3, H3O(+)", 3, 1,
      { { 0.956, 0.292, 0.0}, {-0.478, 0.292, 0.828}, {-0.478, 0.292, -0.828}, {0.0, -1.0, 0.0}, {0,0,0}, {0,0,0} } },
    { "AX2E2", "Bent (V-shaped)", "sp3", "104.5 deg (<109.5)", "H2O, H2S, OF2", 2, 2,
      { {-0.450, 0.430, 0.782}, {-0.450, 0.430, -0.782}, {0.250, -0.968, 0.0}, {0.866, 0.500, 0.0}, {0,0,0}, {0,0,0} } },
    { "AX5", "Trigonal Bipyramidal", "sp3d", "90 deg & 120 deg", "PCl5, PF5, AsF5", 5, 0,
      { { 0.0, -1.0, 0.0}, { 0.0, 1.0, 0.0}, { 1.0, 0.0, 0.0}, {-0.5, 0.0, 0.866}, {-0.5, 0.0, -0.866}, {0,0,0} } },
    { "AX4E1", "Seesaw (Disphenoidal)", "sp3d", "~86.5 & ~101.5 deg", "SF4, TeCl4", 4, 1,
      { {-0.08, -0.997, 0.0}, {-0.08, 0.997, 0.0}, {-0.54, 0.0, 0.842}, {-0.54, 0.0, -0.842}, {1.0, 0.0, 0.0}, {0,0,0} } },
    { "AX3E2", "T-Shaped", "sp3d", "~87.5 deg (<90)", "ClF3, BrF3, ICl3", 3, 2,
      { {-0.05, -0.999, 0.0}, {-0.05, 0.999, 0.0}, {-1.0, 0.0, 0.0}, {0.5, 0.0, 0.866}, {0.5, 0.0, -0.866}, {0,0,0} } },
    { "AX2E3", "Linear", "sp3d", "180.0 deg", "XeF2, I3(-), ICl2(-)", 2, 3,
      { { 0.0, -1.0, 0.0}, { 0.0, 1.0, 0.0}, { 1.0, 0.0, 0.0}, {-0.5, 0.0, 0.866}, {-0.5, 0.0, -0.866}, {0,0,0} } },
    { "AX6", "Octahedral", "sp3d2", "90.0 deg & 180 deg", "SF6, PF6(-), Mo(CO)6", 6, 0,
      { { 0.0, -1.0, 0.0}, { 0.0, 1.0, 0.0}, { 1.0, 0.0, 0.0}, {-1.0, 0.0, 0.0}, { 0.0, 0.0, 1.0}, { 0.0, 0.0, -1.0} } },
    { "AX5E1", "Square Pyramidal", "sp3d2", "84.8 deg (<90)", "BrF5, IF5, XeOF4", 5, 1,
      { { 0.0, -1.0, 0.0}, { 0.996, 0.09, 0.0}, {-0.996, 0.09, 0.0}, { 0.0, 0.09, 0.996}, { 0.0, 0.09, -0.996}, { 0.0, 1.0, 0.0} } },
    { "AX4E2", "Square Planar", "sp3d2", "90.0 deg", "XeF4, PtCl4(2-), ICl4(-)", 4, 2,
      { { 1.0, 0.0, 0.0}, {-1.0, 0.0, 0.0}, { 0.0, 0.0, 1.0}, { 0.0, 0.0, -1.0}, { 0.0, -1.0, 0.0}, { 0.0, 1.0, 0.0} } }
};

static void VsPutPixel( int x, int y, Pixel col )
{
    if( FBuffer && x >= 0 && x < XRange && y >= MENU_H && y < YRange - CMD_H )
        FBuffer[(Long)y * XRange + x] = col;
}

static void VsFillRect( int x, int y, int w, int h, Pixel col )
{
    int xx, yy;
    for( yy = y; yy < y + h; yy++ )
        for( xx = x; xx < x + w; xx++ )
            VsPutPixel( xx, yy, col );
}

static void VsDrawLine( int x0, int y0, int x1, int y1, Pixel col )
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, e2;
    while( 1 )
    {   VsPutPixel( x0, y0, col );
        if( x0 == x1 && y0 == y1 ) break;
        e2 = 2 * err;
        if( e2 >= dy ) { err += dy; x0 += sx; }
        if( e2 <= dx ) { err += dx; y0 += sy; }
    }
}

static void VsDrawThickBond( int x0, int y0, int x1, int y1, Pixel col )
{
    int d;
    for( d = -2; d <= 2; d++ )
    {   VsDrawLine( x0 + d, y0, x1 + d, y1, col );
        VsDrawLine( x0, y0 + d, x1, y1 + d, col );
    }
}

static void VsDrawSphere( int cx, int cy, int r, Pixel baseCol )
{
    int dx, dy;
    int br = (baseCol >> 16) & 0xFF;
    int bg = (baseCol >> 8)  & 0xFF;
    int bb =  baseCol        & 0xFF;
    if( r < 3 ) r = 3;
    for( dy = -r; dy <= r; dy++ )
        for( dx = -r; dx <= r; dx++ )
        {   int d2 = dx * dx + dy * dy;
            if( d2 <= r * r )
            {   double nz = sqrt( 1.0 - (double)d2 / (double)(r * r) );
                double lx = -0.45 * dx / (double)r - 0.55 * dy / (double)r + 0.70 * nz;
                double shade = 0.28 + 0.72 * (lx > 0.0 ? lx : 0.0);
                double spec = pow( (lx > 0.0 ? lx : 0.0), 18.0 ) * 150.0;
                int cr = (int)(br * shade + spec);
                int cg = (int)(bg * shade + spec);
                int cb = (int)(bb * shade + spec);
                if( cr > 255 ) cr = 255;
                if( cg > 255 ) cg = 255;
                if( cb > 255 ) cb = 255;
                VsPutPixel( cx + dx, cy + dy, ((Pixel)cr << 16) | ((Pixel)cg << 8) | (Pixel)cb );
            }
        }
}

static void VsProject3D( double x, double y, double z, int cx, int cy, int *sx, int *sy, double *depth )
{
    double cyaw = cos(VseprRotY), syaw = sin(VseprRotY);
    double cpitch = cos(VseprRotX), spitch = sin(VseprRotX);
    double x1 = x * cyaw - z * syaw;
    double z1 = x * syaw + z * cyaw;
    double y2 = y * cpitch - z1 * spitch;
    double z2 = y * spitch + z1 * cpitch;
    double persp = 650.0 / (650.0 + z2);
    *sx = cx + (int)(x1 * persp * VseprZoom);
    *sy = cy + (int)(y2 * persp * VseprZoom);
    if( depth ) *depth = z2;
}

void OpenVseprDialog(void)
{
    const char *labels[13] = {
        "AX2   - Linear (180 deg, sp)               [CO2]",
        "AX3   - Trigonal Planar (120 deg, sp2)     [BF3]",
        "AX2E1 - Bent / V-shaped (~119 deg, sp2)    [SO2]",
        "AX4   - Tetrahedral (109.5 deg, sp3)       [CH4]",
        "AX3E1 - Trigonal Pyramidal (107 deg, sp3)  [NH3]",
        "AX2E2 - Bent / V-shaped (104.5 deg, sp3)   [H2O]",
        "AX5   - Trigonal Bipyramidal (90/120, sp3d)[PCl5]",
        "AX4E1 - Seesaw (~86.5/101.5 deg, sp3d)     [SF4]",
        "AX3E2 - T-Shaped (~87.5 deg, sp3d)         [ClF3]",
        "AX2E3 - Linear (180 deg, sp3d)             [XeF2]",
        "AX6   - Octahedral (90 deg, sp3d2)         [SF6]",
        "AX5E1 - Square Pyramidal (84.8 deg, sp3d2) [BrF5]",
        "AX4E2 - Square Planar (90 deg, sp3d2)      [XeF4]"
    };
    const char *vals[13] = { "0","1","2","3","4","5","6","7","8","9","10","11","12" };
    char choice[32] = "";
    if( !FBuffer ) CreateImage();
    if( RunNativeChoiceDialog( "3D VSEPR Molecular Geometry & Hybridization",
                               "Select VSEPR class (or use Left/Right arrows inside 3D view):",
                               labels, vals, 13, NULL, "Open 3D VSEPR Explorer",
                               choice, sizeof(choice) ) )
    {   int idx = atoi( choice );
        if( idx < 0 || idx >= 13 ) idx = 3;
        VseprIdx = idx;
        ResetAll3DViews();
        VseprViewActive = 1;
        ActiveMenu = -1;
        TransferImage();
    }
}

void DrawVseprSimulator(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int panelW = 390;
    int viewW = XRange - panelW;
    int cx = viewW / 2;
    int cy = topY + (botY - topY) / 2;
    const VseprSpec *sp = &VseprList[VseprIdx];
    int total = sp->bondCount + sp->loneCount;
    int order[7];
    double depths[7];
    int sxArr[7], syArr[7];
    int i, j;

    if( VseprAutoRot )
        VseprRotY += 0.015;

    VsFillRect( 0, topY, XRange, botY - topY, 0x00070D19 );

    /* Beregn 3D-projeksjoner for sentralatom (indeks 0) og alle armer (1..total) */
    VsProject3D( 0.0, 0.0, 0.0, cx, cy, &sxArr[0], &syArr[0], &depths[0] );
    order[0] = 0;

    for( i = 0; i < total; i++ )
    {   double len = (i < sp->bondCount) ? 145.0 : 112.0;
        VsProject3D( sp->dirs[i][0] * len, sp->dirs[i][1] * len, sp->dirs[i][2] * len,
                     cx, cy, &sxArr[i+1], &syArr[i+1], &depths[i+1] );
        order[i+1] = i + 1;
    }

    /* Dybdesortering (bak -> foran) */
    for( i = 0; i <= total; i++ )
        for( j = i + 1; j <= total; j++ )
            if( depths[order[j]] > depths[order[i]] )
            {   int tmp = order[i]; order[i] = order[j]; order[j] = tmp; }

    /* Tegn først bindinger og lober, deretter kuler i riktig dybde */
    for( i = 0; i < total; i++ )
    {   int isLone = (i >= sp->bondCount);
        if( !isLone )
            VsDrawThickBond( sxArr[0], syArr[0], sxArr[i+1], syArr[i+1], 0x0094A3B8 );
        else if( ShowLonePairs )
        {   /* Tegn utvidende gul orbital-lobe for fritt elektronpar */
            int s;
            for( s = 1; s <= 10; s++ )
            {   double t = s / 10.0;
                int lx = (int)(sxArr[0] + (sxArr[i+1] - sxArr[0]) * t);
                int ly = (int)(syArr[0] + (syArr[i+1] - syArr[0]) * t);
                VsDrawSphere( lx, ly, (int)(5 + 16 * t), 0x00CA8A04 );
            }
        }
    }

    for( i = 0; i <= total; i++ )
    {   int idx = order[i];
        if( idx == 0 )
            VsDrawSphere( sxArr[0], syArr[0], (int)(26 * VseprZoom), 0x003B82F6 ); /* Sentralatom A */
        else if( idx <= sp->bondCount )
VsDrawSphere( sxArr[idx], syArr[idx], (int)(19 * VseprZoom), 0x0022C55E ); /* Bindende atom X */
else if( ShowLonePairs )
{   /* To elektroner inni det frie elektronparet */
VsDrawSphere( sxArr[idx] - 6, syArr[idx], (int)(6 * VseprZoom), 0x00FEF08A );
VsDrawSphere( sxArr[idx] + 6, syArr[idx], (int)(6 * VseprZoom), 0x00FEF08A );
}
}
/* Høyre kontroll- og teoripanel */
{   int px = XRange - panelW;
char buf[128];
VsFillRect( px, topY, panelW, botY - topY, 0x000F172A );
VsDrawLine( px, topY, px, botY, 0x00334155 );
DrawBoldText( px + 14, topY + 22, "3D VSEPR & HYBRIDIZATION LAB", 4 );
VsDrawLine( px + 14, topY + 32, XRange - 14, topY + 32, 0x0038BDF8 );
snprintf( buf, sizeof(buf), "Class [%d/13]: %s", VseprIdx + 1, sp->formula );
DrawBoldText( px + 14, topY + 56, buf, 4 );
snprintf( buf, sizeof(buf), "Geometry: %s", sp->geomName );
DrawBoldText( px + 14, topY + 78, buf, 4 );
snprintf( buf, sizeof(buf), "Hybridization: %s", sp->hybrid );
DrawBoldText( px + 14, topY + 100, buf, 4 );
snprintf( buf, sizeof(buf), "Bond Angles: %s", sp->angles );
DrawBoldText( px + 14, topY + 122, buf, 3 );
snprintf( buf, sizeof(buf), "Bonding Pairs (X): %d | Lone Pairs (E): %d", sp->bondCount, sp->loneCount );
DrawBoldText( px + 14, topY + 144, buf, 3 );
snprintf( buf, sizeof(buf), "Examples: %s", sp->example );
DrawBoldText( px + 14, topY + 166, buf, 3 );
VsDrawLine( px + 14, topY + 184, XRange - 14, topY + 184, 0x00334155 );
DrawBoldText( px + 14, topY + 206, "VSEPR REPULSION PRINCIPLE:", 4 );
DrawBoldText( px + 14, topY + 228, "- Blue sphere  = Central atom (A)", 3 );
DrawBoldText( px + 14, topY + 248, "- Green spheres = Bonded atoms (X)", 3 );
DrawBoldText( px + 14, topY + 268, "- Gold lobes   = Lone pairs (E)", 3 );
DrawBoldText( px + 14, topY + 292, "- Lone pairs occupy MORE space than", 3 );
DrawBoldText( px + 14, topY + 312, "  bonding pairs, compressing the", 3 );
DrawBoldText( px + 14, topY + 332, "  bond angles (e.g. 109.5 -> 107 -> 104.5).", 3 );
VsDrawLine( px + 14, topY + 354, XRange - 14, topY + 354, 0x00334155 );
DrawBoldText( px + 14, topY + 376, "CONTROLS:", 4 );
DrawBoldText( px + 14, topY + 398, "[Left / Right] or [+ / -] Next Geometry", 3 );
DrawBoldText( px + 14, topY + 418, "[L] Toggle Lone Pair Lobes", 3 );
DrawBoldText( px + 14, topY + 438, "[A] Toggle Auto-Rotation", 3 );
DrawBoldText( px + 14, topY + 458, "[Mouse Drag / Wheel] 3D Rotate & Zoom", 3 );
DrawBoldText( px + 14, topY + 478, "[Esc] Exit VSEPR Lab", 3 );
}
}
int HandleVseprKey( SDL_Keycode sym )
{
if( sym == SDLK_RIGHT || sym == SDLK_PLUS || sym == SDLK_EQUALS || sym == SDLK_KP_PLUS )
{   VseprIdx = (VseprIdx + 1) % 13;
return 1;
}
if( sym == SDLK_LEFT || sym == SDLK_MINUS || sym == SDLK_KP_MINUS )
{   VseprIdx = (VseprIdx + 12) % 13;
return 1;
}
if( sym == SDLK_l )
{   ShowLonePairs = !ShowLonePairs;
return 1;
}
if( sym == SDLK_a )
{   VseprAutoRot = !VseprAutoRot;
return 1;
}
if( sym == SDLK_ESCAPE )
{   VseprViewActive = 0;
return 1;
}
return 0;
}
