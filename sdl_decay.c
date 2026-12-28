#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "rasmol.h"
#include "sdl_gui.h"

extern void ResetAll3DViews(void);

int DecayViewActive = 0;
double DecayTime = 0.0;
double DecayZoom = 1.0;
double DecayRotX = 0.25;
double DecayRotY = 0.35;
int DecayPaused = 0;
double DecayHalfLivesElapsed = 0.0; /* 0.0 .. 5.0 T1/2 */

static int DecayMode = 0; /* 0 = alpha, 1 = beta-, 2 = beta+, 3 = gamma */
static int ParentZ = 92, ParentA = 238;
static int DaughterZ = 90, DaughterA = 234;
static double HalfLifeVal = 4.47;
static const char *HalfLifeUnit = "billion yr";
static char DecayEq[128] = "238U (Z=92)  -->  234Th (Z=90)  +  4He2+ (alpha)";
static char DecayTitle[160] = "Uranium-238 (238U) - Alpha Decay & Half-Life Curve";

static void SetupDecayPreset( const char *key )
{
    DecayHalfLivesElapsed = 0.0;

    if( !strcasecmp(key, "c14") || !strcasecmp(key, "carbon") || !strcasecmp(key, "beta-") || !strcmp(key, "2") )
    {   DecayMode = 1;
        ParentZ = 6; ParentA = 14;
        DaughterZ = 7; DaughterA = 14;
        HalfLifeVal = 5730.0; HalfLifeUnit = "years";
        snprintf( DecayEq, sizeof(DecayEq), "14C (Z=6)  -->  14N (Z=7)  +  e- (beta-)  +  anti-nu_e" );
        snprintf( DecayTitle, sizeof(DecayTitle), "Carbon-14 (14C) - Beta-Minus Decay & Radiocarbon Dating (T1/2 = 5730 yr)" );
    } else if( !strcasecmp(key, "f18") || !strcasecmp(key, "fluorine") || !strcasecmp(key, "beta+") || !strcmp(key, "3") )
    {   DecayMode = 2;
        ParentZ = 9; ParentA = 18;
        DaughterZ = 8; DaughterA = 18;
        HalfLifeVal = 109.8; HalfLifeUnit = "min";
        snprintf( DecayEq, sizeof(DecayEq), "18F (Z=9)  -->  18O (Z=8)  +  e+ (beta+)  +  nu_e" );
        snprintf( DecayTitle, sizeof(DecayTitle), "Fluorine-18 (18F) - Positron Emission for PET Imaging (T1/2 = 109.8 min)" );
    } else if( !strcasecmp(key, "tc99m") || !strcasecmp(key, "gamma") || !strcmp(key, "4") )
    {   DecayMode = 3;
        ParentZ = 43; ParentA = 99;
        DaughterZ = 43; DaughterA = 99;
        HalfLifeVal = 6.01; HalfLifeUnit = "hours";
        snprintf( DecayEq, sizeof(DecayEq), "99mTc* (Excited, Z=43)  -->  99Tc (Z=43)  +  gamma (140.5 keV)" );
        snprintf( DecayTitle, sizeof(DecayTitle), "Technetium-99m (99mTc) - Isomeric Gamma Transition (T1/2 = 6.01 hr)" );
    } else if( !strcasecmp(key, "i131") || !strcasecmp(key, "iodine") || !strcmp(key, "5") )
    {   DecayMode = 1;
        ParentZ = 53; ParentA = 131;
        DaughterZ = 54; DaughterA = 131;
        HalfLifeVal = 8.02; HalfLifeUnit = "days";
        snprintf( DecayEq, sizeof(DecayEq), "131I (Z=53)  -->  131Xe (Z=54)  +  e- (beta-)  +  gamma" );
        snprintf( DecayTitle, sizeof(DecayTitle), "Iodine-131 (131I) - Beta-Minus & Gamma Therapy Isotope (T1/2 = 8.02 days)" );
    } else
    {   /* Standard: Uran-238 (Alpha) */
        DecayMode = 0;
        ParentZ = 92; ParentA = 238;
        DaughterZ = 90; DaughterA = 234;
        HalfLifeVal = 4.47; HalfLifeUnit = "billion yr";
        snprintf( DecayEq, sizeof(DecayEq), "238U (Z=92)  -->  234Th (Z=90)  +  4He2+ (alpha)" );
        snprintf( DecayTitle, sizeof(DecayTitle), "Uranium-238 (238U) - Alpha Particle Emission (T1/2 = 4.47 billion yr)" );
    }
}

int StartDecaySimulation( const char *arg )
{
    const char *p = arg ? arg : "";
    while( *p && isspace((unsigned char)*p) ) p++;

    SetupDecayPreset( *p ? p : "u238" );

    DecayTime = 0.0;
    DecayZoom = 1.0;
    DecayRotX = 0.25;
    DecayRotY = 0.35;
    DecayPaused = 0;

    ResetAll3DViews();
    DecayViewActive = 1;
    ActiveMenu = -1;

    snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(299), DecayTitle );
    return 1;
}

void OpenDecayDialog(void)
{
    FILE *fp = NULL;
    char scriptPath[600];
    char choice[160] = "";
    char cmd[800];
    const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";

    GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
    snprintf( cmd, sizeof(cmd), "python \"%s\" --decay-builder --lang \"%s\"", scriptPath, lf );
#else
    snprintf( cmd, sizeof(cmd), "python3 \"%s\" --decay-builder --lang \"%s\"", scriptPath, lf );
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
    {   StartDecaySimulation( choice );
        TransferImage();
    }
}

static void ProjectDecay3D( double x, double y, double z, int cx, int cy, double scale,
                            int *sx, int *sy )
{
    double cy_rot = cos(DecayRotY), sy_rot = sin(DecayRotY);
    double cx_rot = cos(DecayRotX), sx_rot = sin(DecayRotX);
    double x1 = x * cy_rot + z * sy_rot;
    double z1 = -x * sy_rot + z * cy_rot;
    double y2 = y * cx_rot - z1 * sx_rot;
    double z2 = y * sx_rot + z1 * cx_rot;
    double persp = 700.0 / (700.0 + z2);

    *sx = cx + (int)(x1 * scale * persp);
    *sy = cy + (int)(y2 * scale * persp);
}

static void DrawDecaySphere( int cx, int cy, int rad, Pixel baseCol )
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

void DrawDecaySimulator(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int cx = (int)(XRange * 0.25);
    int cy = (topY + botY) / 2;
    double scale = (fmin(XRange * 0.45, botY - topY) / 340.0) * DecayZoom;
    double emitCycle = fmod( DecayTime * 0.65, 1.0 ); /* 0..1 syklus for utsendelse */
    int curA = (emitCycle > 0.45) ? DaughterA : ParentA;
    int curZ = (emitCycle > 0.45) ? DaughterZ : ParentZ;
    int nNucleons = (curA < 75) ? curA : (int)(52.0 + (curA - 75) * 0.16);
    double baseShell = 13.0 + pow((double)curA, 0.3333) * 4.4;
    double nucRad = (curA <= 20) ? 11.0 : ((curA <= 105) ? 8.5 : 7.2);
    double protonFrac = (double)curZ / (double)(curA > 0 ? curA : 1);
    double recoilX = (emitCycle > 0.15 && DecayMode == 0) ? (-10.0 * sin(fmin(1.0, emitCycle) * 3.14159)) : 0.0;
    int i, s;

    FillRectBuffer( 0, topY, XRange, botY - topY, 0x00070D19 );

    /* Eksitert energiglorie for metastabil gamma-kjerne (99mTc*) for utsendelse */
    if( DecayMode == 3 && emitCycle < 0.55 )
    {   int gsx, gsy;
        ProjectDecay3D( 0.0, 0.0, 0.0, cx, cy, scale, &gsx, &gsy );
        DrawDecaySphere( gsx, gsy, (int)((baseShell + 16.0 + 4.0 * sin(DecayTime * 9.0)) * scale), 0x00581C87 );
    }

    /* 1. Tegn 3D-atomkjerne skalert etter faktisk massetall A og protonandel Z/A */
    for( i = 0; i < nNucleons; i++ )
    {   double golden = 2.39996323 * i;
        double yNorm = 1.0 - (2.0 * (i + 0.5)) / (double)nNucleons;
        double rSlice = sqrt( fmax(0.0, 1.0 - yNorm * yNorm) );
        double radShell = baseShell + 3.0 * sin( DecayTime * 5.0 + i );
        double nx = recoilX + cos(golden + DecayTime * 0.6) * rSlice * radShell;
        double ny = yNorm * radShell;
        double nz = sin(golden + DecayTime * 0.6) * rSlice * radShell;
        int sx, sy;
        int isProton = (((i * 7 + 3) % 100) < (int)(protonFrac * 100.0));
        if( emitCycle > 0.45 && i == 0 && DecayMode == 1 ) isProton = 1; /* n -> p ved beta- */
        if( emitCycle > 0.45 && i == 0 && DecayMode == 2 ) isProton = 0; /* p -> n ved beta+ */
        ProjectDecay3D( nx, ny, nz, cx, cy, scale, &sx, &sy );
        DrawDecaySphere( sx, sy, (int)(nucRad * scale), isProton ? 0x00EF4444 : 0x003B82F6 );
    }

    /* 2. Tegn utsendt stralingspartikkel / bolge i 3D fra kjernen mot hoyre */
    {   double dist = 36.0 + emitCycle * 155.0;
        int px, py;
        ProjectDecay3D( dist, -emitCycle * 24.0, 0.0, cx, cy, scale, &px, &py );

        if( DecayMode == 0 )
        {   /* Alfapartikkel (4He2+: 2 rode protoner + 2 bla noytroner) */
            DrawDecaySphere( px - 5, py - 4, (int)(7.5 * scale), 0x00EF4444 );
            DrawDecaySphere( px + 5, py + 4, (int)(7.5 * scale), 0x00EF4444 );
            DrawDecaySphere( px + 5, py - 4, (int)(7.5 * scale), 0x003B82F6 );
            DrawDecaySphere( px - 5, py + 4, (int)(7.5 * scale), 0x003B82F6 );
            SetFontSize( 10 );
            DrawBoldText( px - 18, py - 16, "alpha (4He2+)", 4 );
        } else if( DecayMode == 1 )
        {   /* Beta-minus (raskt elektron e- i cyan + antinoytrino) */
            DrawDecaySphere( px, py, (int)(6.0 * scale), 0x0022D3EE );
            DrawDecaySphere( px - 14, py + 12, (int)(3.5 * scale), 0x0094A3B8 );
            SetFontSize( 10 );
            DrawBoldText( px - 14, py - 14, "beta- (e-)", 4 );
        } else if( DecayMode == 2 )
        {   /* Beta-pluss (positron e+ i gull + noytrino) */
            DrawDecaySphere( px, py, (int)(6.0 * scale), 0x00FACC15 );
            DrawDecaySphere( px - 14, py + 12, (int)(3.5 * scale), 0x0094A3B8 );
            SetFontSize( 10 );
            DrawBoldText( px - 14, py - 14, "beta+ (e+)", 4 );
        } else
        {   /* Gammastraling (hoyfrekvent fotonbolge i fiolett) */
            int gx;
            for( gx = -24; gx <= 24; gx += 2 )
            {   int gy = py + (int)(sin(gx * 0.42 - DecayTime * 12.0) * 9.0);
                FillRectBuffer( px + gx, gy, 2, 2, 0x00C084FC );
            }
            SetFontSize( 10 );
            DrawBoldText( px - 18, py - 16, "gamma (hv)", 4 );
        }
    }

    /* 3. Tegn Halveringstidskurve N(t) = N0 * (1/2)^(t / T1/2) pa hoyre side */
    {   int boxW = (int)(XRange * 0.47);
int boxH = botY - topY - 110;
int bx = XRange - boxW - 18;
int by = topY + 22;
if( boxW > 260 && boxH > 200 )
{   int gx0 = bx + 48, gx1 = bx + boxW - 22;
int gyTop = by + 58, gyBot = by + boxH - 36;
int gW = gx1 - gx0, gH = gyBot - gyTop;
int prevX = -1, prevY = -1, hl;
FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
FillRectBuffer( bx, by, boxW, 3,
(DecayMode == 0) ? 0x00EF4444 : ((DecayMode == 1) ? 0x0022D3EE : ((DecayMode == 2) ? 0x00FACC15 : 0x00C084FC)) );
FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );
/* Akser */
FillRectBuffer( gx0, gyTop, 2, gH, 0x0064748B );
FillRectBuffer( gx0, gyBot, gW, 2, 0x0064748B );
SetFontSize( 9 );
DrawBoldText( bx + 6, gyTop + 8, "100%", 4 );
DrawBoldText( bx + 10, gyTop + gH / 2, "50%", 4 );
DrawBoldText( bx + 14, gyBot, "0%", 4 );
/* Stiplede referanselinjer for 1, 2, 3, 4 halveringstider */
for( hl = 1; hl <= 4; hl++ )
{   int hx = gx0 + (int)((hl / 5.0) * gW);
double remFrac = pow( 0.5, (double)hl );
int hy = gyBot - (int)(remFrac * (gH - 10));
int yy;
char hlBuf[16];
for( yy = hy; yy < gyBot; yy += 5 )
FillRectBuffer( hx, yy, 1, 3, 0x00334155 );
snprintf( hlBuf, sizeof(hlBuf), "%d T1/2", hl );
DrawBoldText( hx - 16, gyBot + 14, hlBuf, 4 );
}
DrawBoldText( gx1 - 28, gyBot + 14, "5 T1/2", 4 );
/* Eksponentiell moderkjernekurve N(t) (cyan) og datterkjernekurve D(t) (gronn) */
for( s = 0; s <= gW; s++ )
{   double tHl = ((double)s / (double)gW) * 5.0;
double frac = pow( 0.5, tHl );
int px = gx0 + s;
int py = gyBot - (int)(frac * (gH - 10));
int pyDaugh = gyBot - (int)((1.0 - frac) * (gH - 10));
if( s % 3 == 0 )
FillRectBuffer( px, pyDaugh, 2, 2, 0x0010B981 );
FillRectBuffer( px, py, 2, 2, 0x0038BDF8 );
if( prevX >= 0 )
{   int y1 = (py < prevY) ? py : prevY;
int y2 = (py > prevY) ? py : prevY;
FillRectBuffer( px, y1, 2, (y2 - y1) + 2, 0x0038BDF8 );
}
prevX = px;
prevY = py;
}
/* Levende gul markor for naavaerende tidspunkt t */
{   double remPct = 100.0 * pow( 0.5, DecayHalfLivesElapsed );
int curX = gx0 + (int)((DecayHalfLivesElapsed / 5.0) * gW);
int curY = gyBot - (int)((remPct / 100.0) * (gH - 10));
char statBuf[96];
DrawDecaySphere( curX, curY, 6, 0x00FACC15 );
SetFontSize( 11 );
DrawBoldText( bx + 12, by + 18, DecayEq, 4 );
SetFontSize( 10 );
snprintf( statBuf, sizeof(statBuf), "t = %.2f T1/2 (%.2f %s) | Parent: %.1f%% | Daughter: %.1f%%",
DecayHalfLivesElapsed, DecayHalfLivesElapsed * HalfLifeVal, HalfLifeUnit,
remPct, 100.0 - remPct );
DrawBoldText( bx + 12, by + 38, statBuf, 4 );
}
}
}
/* 4. Topp- og bunntekst */
SetFontSize( 11 );
DrawBoldText( 16, topY + 14, TR(299), 4 );
SetFontSize( 12 );
DrawBoldText( 16, botY - 42, DecayTitle, 4 );
SetFontSize( 10 );
DrawBoldText( 16, botY - 20, TR(307), 4 );
}

int HandleDecayGraphClick( int mx, int my )
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int boxW = (int)(XRange * 0.47);
    int boxH = botY - topY - 110;
    int bx = XRange - boxW - 18;
    int by = topY + 22;
    int gx0 = bx + 48, gx1 = bx + boxW - 22;
    int gyTop = by + 58, gyBot = by + boxH - 36;

    if( mx < gx0 || mx > gx1 || my < gyTop - 12 || my > gyBot + 12 )
        return 0;

    DecayHalfLivesElapsed = ((double)(mx - gx0) / (double)(gx1 - gx0)) * 5.0;
    if( DecayHalfLivesElapsed < 0.0 ) DecayHalfLivesElapsed = 0.0;
    if( DecayHalfLivesElapsed > 5.0 ) DecayHalfLivesElapsed = 5.0;
    DecayPaused = 1;
    return 1;
}
