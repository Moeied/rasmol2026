#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "sdl_gui.h"
extern void ResetAll3DViews(void);

extern int CrystalViewActive;
extern int ElectroViewActive;
extern int OrbitalViewActive;
extern int EnzymeViewActive;
extern int ReactionViewActive;

int TitrationViewActive = 0;
double TitrationPhase = 0.0;
double TitrationZoom = 1.0;
double TitrationRotX = 0.18;
double TitrationRotY = 0.0;
int TitrationPaused = 0;

double TitrationVolAdded = 0.0; /* mL tilsatt fra byrette (0..50 mL) */
int TitrationIndicator = 0;     /* 0 = Fenolftalein, 1 = BTB */

/* Parametere for valgt syre-base-system (beregnes dynamisk fra formel/input) */
static double AnalyteVolMl = 25.0;
static double AnalyteConcM = 0.10;
static double TitrantConcM = 0.10;
static int AnalyteProticity = 1;  /* 1 for HCl/CH3COOH, 2 for H2SO4 */
static int IsWeakAnalyte = 0;     /* 0 = sterk, 1 = svak (buffer) */
static int BaseInFlask = 0;       /* 0 = syre i kolbe + base i byrette, 1 = omvendt */
static double AnalytePKa = 4.76;  /* pKa for svak syre eller korresponderende syre til svak base */
static char TitrationTitle[160] = "Strong Acid - Strong Base: 25.0 mL 0.10 M HCl + 0.10 M NaOH";

static double ComputeTitrationPH( double vAdd )
{
    double nAnalyte = (AnalyteVolMl / 1000.0) * AnalyteConcM * (double)AnalyteProticity;
    double nTitrant = (vAdd / 1000.0) * TitrantConcM;
    double vTotalL  = (AnalyteVolMl + vAdd) / 1000.0;
    double vEqMl    = (nAnalyte / TitrantConcM) * 1000.0;
    double ph = 7.0;

    if( vTotalL <= 1e-6 ) vTotalL = 0.025;

    if( !BaseInFlask )
    {   /* Syre i kolben, sterk base (NaOH) i byretten */
        if( !IsWeakAnalyte )
        {   if( vAdd < vEqMl - 0.02 )
            {   double hConc = (nAnalyte - nTitrant) / vTotalL;
                ph = -log10( fmax(1e-7, hConc) );
            } else if( fabs(vAdd - vEqMl) <= 0.02 )
            {   ph = 7.00;
            } else
            {   double ohConc = (nTitrant - nAnalyte) / vTotalL;
                ph = 14.0 + log10( fmax(1e-7, ohConc) );
            }
        } else
        {   /* Svak syre (HA, pKa) + sterk base (OH-) */
            double ka = pow( 10.0, -AnalytePKa );
            if( vAdd <= 0.01 )
            {   double c0 = nAnalyte / vTotalL;
                double hConc = sqrt( ka * c0 );
                ph = -log10( fmax(1e-7, hConc) );
            } else if( vAdd < vEqMl - 0.05 )
            {   /* Henderson-Hasselbalch bufferomrade */
                double nSalt = nTitrant;
                double nAcidRem = nAnalyte - nTitrant;
                if( nAcidRem < 1e-7 ) nAcidRem = 1e-7;
                ph = AnalytePKa + log10( nSalt / nAcidRem );
            } else if( fabs(vAdd - vEqMl) <= 0.05 )
            {   /* Hydrolyse av korresponderende base A- ved ekvivalenspunktet (pH > 7) */
                double cSalt = nAnalyte / vTotalL;
                double kb = 1e-14 / ka;
                double ohConc = sqrt( kb * cSalt );
                ph = 14.0 + log10( fmax(1e-7, ohConc) );
            } else
            {   double ohConc = (nTitrant - nAnalyte) / vTotalL;
                ph = 14.0 + log10( fmax(1e-7, ohConc) );
            }
        }
    } else
    {   /* Svak base (f.eks. NH3) i kolben, sterk syre (HCl) i byretten */
        double ka = pow( 10.0, -AnalytePKa ); /* pKa(NH4+) = 9.25 */
        double kb = 1e-14 / ka;
        if( vAdd <= 0.01 )
        {   double c0 = nAnalyte / vTotalL;
            double ohConc = sqrt( kb * c0 );
            ph = 14.0 + log10( fmax(1e-7, ohConc) );
        } else if( vAdd < vEqMl - 0.05 )
        {   double nConjAcid = nTitrant;
            double nBaseRem = nAnalyte - nTitrant;
            if( nBaseRem < 1e-7 ) nBaseRem = 1e-7;
            ph = AnalytePKa + log10( nBaseRem / nConjAcid );
        } else if( fabs(vAdd - vEqMl) <= 0.05 )
        {   double cSalt = nAnalyte / vTotalL;
            double hConc = sqrt( ka * cSalt );
            ph = -log10( fmax(1e-7, hConc) );
        } else
        {   double hConc = (nTitrant - nAnalyte) / vTotalL;
            ph = -log10( fmax(1e-7, hConc) );
        }
    }

    if( ph < 0.2 ) ph = 0.2;
    if( ph > 13.8 ) ph = 13.8;
    return ph;
}

int StartTitrationSimulation( const char *arg )
{
    char clean[160] = "";
    int i, j = 0;
    if( arg )
    {   for( i = 0; arg[i] && j < 150; i++ )
            if( !isspace((unsigned char)arg[i]) )
                clean[j++] = (char)tolower((unsigned char)arg[i]);
    }
    clean[j] = '\0';

    AnalyteVolMl = 25.0;
    AnalyteConcM = 0.10;
    TitrantConcM = 0.10;
    AnalyteProticity = 1;
    IsWeakAnalyte = 0;
    BaseInFlask = 0;
    AnalytePKa = 4.76;
    TitrationIndicator = 0;

    if( strstr(clean, "ch3cooh") || strstr(clean, "acetic") || strstr(clean, "eddik") || strstr(clean, "weak") || !strcmp(clean, "2") )
    {   IsWeakAnalyte = 1;
        AnalytePKa = 4.76;
        TitrationIndicator = 0; /* Fenolftalein (omslag pH 8.2 passer svak syre) */
        snprintf( TitrationTitle, sizeof(TitrationTitle), "Weak Acid - Strong Base: 25.0 mL 0.10 M CH3COOH (pKa 4.76) + 0.10 M NaOH" );
    } else if( strstr(clean, "h2so4") || strstr(clean, "diprotic") || strstr(clean, "svovel") || !strcmp(clean, "3") )
    {   AnalyteProticity = 2;
        TitrationIndicator = 1; /* BTB */
        snprintf( TitrationTitle, sizeof(TitrationTitle), "Diprotic Acid - Strong Base: 25.0 mL 0.10 M H2SO4 + 0.10 M NaOH (Veq = 50.0 mL)" );
    } else if( strstr(clean, "nh3") || strstr(clean, "ammon") || !strcmp(clean, "4") )
    {   IsWeakAnalyte = 1;
        BaseInFlask = 1;
        AnalytePKa = 9.25;
        TitrationIndicator = 1;
        snprintf( TitrationTitle, sizeof(TitrationTitle), "Weak Base - Strong Acid: 25.0 mL 0.10 M NH3 (pKb 4.75) + 0.10 M HCl" );
    } else
    {   TitrationIndicator = 1; /* BTB viser tydelig omslag ved pH 7.0 */
        snprintf( TitrationTitle, sizeof(TitrationTitle), "Strong Acid - Strong Base: 25.0 mL 0.10 M %s",
                  (arg && arg[0] && strcasecmp(clean, "hcl") && strcmp(clean, "1")) ? arg : "HCl + 0.10 M NaOH" );
    }

    TitrationVolAdded = 0.0;
    TitrationPhase = 0.0;
    TitrationZoom = 1.0;
    TitrationRotX = 0.18;
    TitrationRotY = 0.0;
    TitrationPaused = 0;

    ResetAll3DViews();
    TitrationViewActive = 1;
    ActiveMenu = -1;

    snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(217), TitrationTitle );
    return 1;
}

void OpenTitrationDialog(void)
{
    FILE *fp = NULL;
    char scriptPath[600];
    char choice[160] = "";
    char cmd[800];
    const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";

    GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
    snprintf( cmd, sizeof(cmd), "python \"%s\" --titration-builder --lang \"%s\"", scriptPath, lf );
#else
    snprintf( cmd, sizeof(cmd), "python3 \"%s\" --titration-builder --lang \"%s\"", scriptPath, lf );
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
    {   StartTitrationSimulation( choice );
        TransferImage();
    }
}

static void ProjectTit3D( double x, double y, double z, int cx, int cy, double scale,
                          int *sx, int *sy )
{
    double cy_rot = cos(TitrationRotY), sy_rot = sin(TitrationRotY);
    double cx_rot = cos(TitrationRotX), sx_rot = sin(TitrationRotX);
    double x1 = x * cy_rot + z * sy_rot;
    double z1 = -x * sy_rot + z * cy_rot;
    double y2 = y * cx_rot - z1 * sx_rot;
    double z2 = y * sx_rot + z1 * cx_rot;
    double persp = 720.0 / (720.0 + z2);

    *sx = cx + (int)(x1 * scale * persp);
    *sy = cy + (int)(y2 * scale * persp);
}

static void DrawTitSphere( int cx, int cy, int rad, Pixel baseCol )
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

static void DrawTitLine( double x1, double y1, double z1, double x2, double y2, double z2,
                         int cx, int cy, double scale, Pixel col, int thick )
{
    int sx1, sy1, sx2, sy2, s;
    ProjectTit3D( x1, y1, z1, cx, cy, scale, &sx1, &sy1 );
    ProjectTit3D( x2, y2, z2, cx, cy, scale, &sx2, &sy2 );
    for( s = 0; s <= 24; s++ )
    {   double f = (double)s / 24.0;
        FillRectBuffer( sx1 + (int)((sx2 - sx1) * f) - thick / 2,
                        sy1 + (int)((sy2 - sy1) * f) - thick / 2, thick, thick, col );
    }
}

void DrawTitrationSimulator(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int cx = (int)(XRange * 0.34);
    int cy = (topY + botY) / 2 + 16;
    double scale = (fmin(XRange * 0.55, botY - topY) / 430.0) * TitrationZoom;
    double curPH = ComputeTitrationPH( TitrationVolAdded );
    double nAnalyte = (AnalyteVolMl / 1000.0) * AnalyteConcM * (double)AnalyteProticity;
    double vEqMl = (nAnalyte / TitrantConcM) * 1000.0;
    double pHEq = ComputeTitrationPH( vEqMl );
    Pixel solColor;
    int i, k;

    FillRectBuffer( 0, topY, XRange, botY - topY, 0x00070D19 );

    /* Indikatorfarge i losningen ut fra pH */
    if( TitrationIndicator == 0 )
        solColor = (curPH < 8.15) ? 0x001E293B : (curPH < 8.50) ? 0x00A21CAF : 0x00EC4899;
    else
        solColor = (curPH < 6.0) ? 0x00CA8A04 : (curPH <= 7.6) ? 0x0016A34A : 0x002563EB;

    /* 1. Gradert Byrette med volumstreker (0..50 mL) og stoppekran */
    DrawTitLine( -11, -175, 0, -11, -72, 0, cx, cy, scale, 0x0094A3B8, 3 );
    DrawTitLine(  11, -175, 0,  11, -72, 0, cx, cy, scale, 0x0094A3B8, 3 );
    DrawTitLine( -11,  -72, 0,   0, -46, 0, cx, cy, scale, 0x0094A3B8, 3 );
    DrawTitLine(  11,  -72, 0,   0, -46, 0, cx, cy, scale, 0x0094A3B8, 3 );

    /* Titrantvaske inni byretten */
    {   double fillFrac = fmax( 0.05, 1.0 - (TitrationVolAdded / 55.0) );
        double topLiq = -72.0 - fillFrac * 96.0;
        DrawTitLine( 0, topLiq, 0, 0, -72, 0, cx, cy, scale, BaseInFlask ? 0x00EF4444 : 0x003B82F6, 14 );
    }

    /* Volumstreker langs byretten */
    for( i = 0; i <= 5; i++ )
    {   double gy = -165.0 + i * 18.0;
        DrawTitLine( -11, gy, 0, -3, gy, 0, cx, cy, scale, 0x00E2E8F0, 2 );
    }

    /* Stoppekran (roterer mellom apen og lukket stilling) */
    {   double valveW = TitrationPaused ? 6.0 : 18.0;
        DrawTitLine( -valveW, -60, 0, valveW, -60, 0, cx, cy, scale, 0x00FACC15, 5 );
    }

    /* Fallende titrantdrape */
    if( !TitrationPaused && TitrationVolAdded < 54.9 )
    {   double dropU = fmod( TitrationPhase * 1.6, 1.0 );
        double dropY = -43.0 + dropU * 58.0;
        int dsx, dsy;
        ProjectTit3D( 0, dropY, 0, cx, cy, scale, &dsx, &dsy );
        DrawTitSphere( dsx, dsy, (int)(5.5 * scale), BaseInFlask ? 0x00EF4444 : 0x003B82F6 );
    }

    /* 2. Magnetrorer-plate under kolben */
    DrawTitLine( -96, 118, 0, 96, 118, 0, cx, cy, scale, 0x00334155, 8 );
    DrawTitLine( -96, 128, 0, 96, 128, 0, cx, cy, scale, 0x001E293B, 10 );

    /* 3. Erlenmeyerkolbe */
    DrawTitLine( -24, -28, 0, -24,   6, 0, cx, cy, scale, 0x0064748B, 3 );
    DrawTitLine(  24, -28, 0,  24,   6, 0, cx, cy, scale, 0x0064748B, 3 );
    DrawTitLine( -24,   6, 0, -88, 114, 0, cx, cy, scale, 0x0064748B, 3 );
    DrawTitLine(  24,   6, 0,  88, 114, 0, cx, cy, scale, 0x0064748B, 3 );
    DrawTitLine( -88, 114, 0,  88, 114, 0, cx, cy, scale, 0x0064748B, 4 );

    /* 4. Indikatorfarget losning i kolben */
    {   double levelY = 42.0 - (TitrationVolAdded / 55.0) * 24.0;
        double y;
        for( y = levelY; y < 112.0; y += 3.0 )
        {   double halfW = 24.0 + ((y - 6.0) / 108.0) * 62.0;
            DrawTitLine( -halfW, y, 0, halfW, y, 0, cx, cy, scale, solColor, 4 );
        }
    }

    /* Roterende hvit magnetpinne pa bunnen av kolben */
    {   double magAng = TitrationPhase * 4.5;
        double mx = cos( magAng ) * 22.0;
        double mz = sin( magAng ) * 22.0;
        DrawTitLine( -mx, 108, -mz, mx, 108, mz, cx, cy, scale, 0x00F8FAFC, 6 );
    }

    /* 5. Ekte 3D-ioner i losningen: H3O+ (1 O + 3 H), OH- (1 O + 1 H), eller HA */
    for( i = 0; i < 8; i++ )
    {   double ang = TitrationPhase * 1.6 + i * 0.785;
        double py = 52.0 + (i % 4) * 13.0;
        double maxW = 20.0 + ((py - 6.0) / 108.0) * 45.0;
        double px = cos( ang ) * maxW * 0.78;
        double pz = sin( ang ) * maxW * 0.65;
        int sx, sy, hsx, hsy;

        if( curPH < 6.5 )
        {   /* H3O+ (rodt O-sentrum + 3 smaa hvite H-atomer) */
            ProjectTit3D( px, py, pz, cx, cy, scale, &sx, &sy );
            DrawTitSphere( sx, sy, (int)(5.5 * scale), 0x00EF4444 );
            for( k = 0; k < 3; k++ )
            {   double ha = ang + k * 2.094;
                ProjectTit3D( px + cos(ha) * 7.5, py - 3.5, pz + sin(ha) * 7.5, cx, cy, scale, &hsx, &hsy );
                DrawTitSphere( hsx, hsy, (int)(3.0 * scale), 0x00F8FAFC );
            }
        } else if( curPH > 7.5 )
        {   /* OH- (blatt O-sentrum + 1 hvitt H-atom) */
            ProjectTit3D( px, py, pz, cx, cy, scale, &sx, &sy );
            DrawTitSphere( sx, sy, (int)(5.5 * scale), 0x0038BDF8 );
            ProjectTit3D( px + 7.5, py - 2.0, pz, cx, cy, scale, &hsx, &hsy );
            DrawTitSphere( hsx, hsy, (int)(3.0 * scale), 0x00F8FAFC );
        } else
        {   /* Noytralt H2O ved ekvivalenspunktet */
            ProjectTit3D( px, py, pz, cx, cy, scale, &sx, &sy );
            DrawTitSphere( sx, sy, (int)(5.0 * scale), 0x0022C55E );
            ProjectTit3D( px - 6.0, py + 4.0, pz, cx, cy, scale, &hsx, &hsy );
            DrawTitSphere( hsx, hsy, (int)(2.8 * scale), 0x00F8FAFC );
            ProjectTit3D( px + 6.0, py + 4.0, pz, cx, cy, scale, &hsx, &hsy );
            DrawTitSphere( hsx, hsy, (int)(2.8 * scale), 0x00F8FAFC );
        }
    }

    /* 6. Sanntids pH-kurve pa hoyre side */
    {   int boxW = (int)(XRange * 0.36);
        int boxH = botY - topY - 125;
        int bx = XRange - boxW - 18;
        int by = topY + 24;

        if( boxW > 220 && boxH > 180 )
        {   int gx0 = bx + 44, gx1 = bx + boxW - 20;
            int gy0 = by + boxH - 36, gy1 = by + 32;
            int gW = gx1 - gx0, gH = gy0 - gy1;
            int s, curPx, curPy, eqPx, eqPy;
            char hdr[96], eqTxt[96];

            FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

            FillRectBuffer( gx0, gy1, 2, gH, 0x0064748B );
            FillRectBuffer( gx0, gy0, gW, 2, 0x0064748B );

            {   int y7 = gy0 - (int)((7.0 / 14.0) * gH);
                for( s = gx0; s < gx1; s += 6 )
                    FillRectBuffer( s, y7, 3, 1, 0x00475569 );
                SetFontSize( 9 );
                DrawBoldText( bx + 10, y7 + 3, "pH 7", 4 );
                DrawBoldText( bx + 8, gy1 + 6, "pH 14", 4 );
                DrawBoldText( bx + 12, gy0, "pH 0", 4 );
            }

            for( s = 0; s <= 120; s++ )
            {   double v = (TitrationVolAdded * s) / 120.0;
                double ph = ComputeTitrationPH( v );
                int px = gx0 + (int)((v / 55.0) * gW);
                int py = gy0 - (int)((ph / 14.0) * gH);
                FillRectBuffer( px - 1, py - 1, 3, 3, 0x0038BDF8 );
            }

            if( vEqMl <= 55.0 )
            {   eqPx = gx0 + (int)((vEqMl / 55.0) * gW);
                eqPy = gy0 - (int)((pHEq / 14.0) * gH);
                DrawTitSphere( eqPx, eqPy, 5, 0x0022C55E );
            }

            curPx = gx0 + (int)((TitrationVolAdded / 55.0) * gW);
            curPy = gy0 - (int)((curPH / 14.0) * gH);
            DrawTitSphere( curPx, curPy, 6, 0x00FACC15 );

            SetFontSize( 11 );
            snprintf( hdr, sizeof(hdr), "V = %.1f mL  |  pH = %.2f", TitrationVolAdded, curPH );
            DrawBoldText( bx + 14, by + 18, hdr, 4 );

            SetFontSize( 10 );
            snprintf( eqTxt, sizeof(eqTxt), "%s %.1f mL (pH %.2f)", TR(220), vEqMl, pHEq );
            DrawBoldText( bx + 14, by + boxH - 12, eqTxt, 4 );
        }
    }

    SetFontSize( 11 );
    DrawBoldText( 16, topY + 14, (TitrationIndicator == 0) ? TR(221) : TR(222), 4 );

    SetFontSize( 12 );
    DrawBoldText( 16, botY - 42, TitrationTitle, 4 );

    SetFontSize( 10 );
    DrawBoldText( 16, botY - 20, TR(223), 4 );

    {   int boxW = 225, boxH = 72;
        int bx = XRange - boxW - 18;
        int by = botY - boxH - 12;
        Pixel cols[3] = { 0x00EF4444, 0x0038BDF8, 0x0022C55E };
        int trIdx[3]  = { 224, 225, 226 };
        if( bx > 240 )
        {   FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );
            SetFontSize( 10 );
            for( k = 0; k < 3; k++ )
            {   int iy = by + 13 + k * 20;
                DrawTitSphere( bx + 14, iy, 5, cols[k] );
                DrawBoldText( bx + 26, iy - 5, TR(trIdx[k]), 4 );
            }
        }
    }
}

int HandleTitrationGraphClick( int mx, int my )
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int boxW = (int)(XRange * 0.36);
    int boxH = botY - topY - 125;
    int bx = XRange - boxW - 18;
    int by = topY + 24;
    int gx0 = bx + 44, gx1 = bx + boxW - 20;
    int gy0 = by + boxH - 36, gy1 = by + 32;

    if( mx < gx0 || mx > gx1 || my < gy1 - 12 || my > gy0 + 12 )
        return 0;

    TitrationVolAdded = ((double)(mx - gx0) / (double)(gx1 - gx0)) * 55.0;
    if( TitrationVolAdded < 0.0 ) TitrationVolAdded = 0.0;
    if( TitrationVolAdded > 55.0 ) TitrationVolAdded = 55.0;
    TitrationPaused = 1;
    return 1;
}
