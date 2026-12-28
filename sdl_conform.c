#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "rasmol.h"
#include "sdl_gui.h"

extern void ResetAll3DViews(void);

int ConformViewActive = 0;
double ConformAngleDeg = 180.0; /* 0..360 grader (180 = Anti-periplanar) */
double ConformZoom = 1.0;
double ConformRotX = 0.25;
double ConformRotY = 0.35;
int ConformPaused = 0;
int ConformRingMode = 0; /* 0 = Newman C-C rotasjon, 1 = Sykloheksan Ring-Flip */
int ConformHasMethyl = 0; /* 1 = Metylsykloheksan (viser 1,3-diaxial hindring) */

typedef struct {
    const char *sym;
    Pixel col;
    double rad;
    int isBulky;
} ConformGroup;

static ConformGroup FrontGroups[3];
static ConformGroup BackGroups[3];
static double BarrierSyn = 19.0;    /* 0 deg (Syn-periplanar / fullt formorket) */
static double BarrierEclipsed = 16.0; /* 120 / 240 deg */
static double EnergyGauche = 3.8;     /* 60 / 300 deg */
static char ConformTitle[160] = "Butane (CH3-CH2-CH2-CH3) - C2-C3 Rotational Barrier";

static void SetGroup( ConformGroup *g, const char *sym, Pixel col, double rad, int bulky )
{
    g->sym = sym;
    g->col = col;
    g->rad = rad;
    g->isBulky = bulky;
}

static double EvalConformEnergy( double deg )
{
    while( deg < 0.0 ) deg += 360.0;
    while( deg >= 360.0 ) deg -= 360.0;

    if( ConformRingMode )
    {   /* Sykloheksan ring-flip energiprofil (0..360 deg syklus):
           0 deg: Stol A (0 kJ/mol, eller +7.6 kJ/mol hvis aksial metyl)
           90 deg: Halvstol overgangstilstand (+45 kJ/mol)
           150 deg: Vri-bat (+23 kJ/mol)
           180 deg: Bat (+29 kJ/mol)
           210 deg: Vri-bat (+23 kJ/mol)
           270 deg: Halvstol (+45 kJ/mol)
           360 deg: Omklappet Stol B (0 kJ/mol, ekvatorial metyl) */
        double rad = deg * 0.0174532925;
        double e = 22.5 * (1.0 - cos(2.0 * rad)) - 8.0 * pow(sin(rad), 4.0);
        if( ConformHasMethyl )
            e += 7.6 * (0.5 + 0.5 * cos(rad));
        return fmax( 0.0, e );
    } else
    {   /* Torsjonsenergi E(phi) for C2-C3 rotasjon (Fourier-rekke tilpasset Syn, Eclipsed, Gauche, Anti) */
        double rad = deg * 0.0174532925;
        double v1 = (BarrierSyn - BarrierEclipsed) * 0.5 + EnergyGauche * 0.5;
        double v2 = (BarrierEclipsed - BarrierSyn) * 0.5 + EnergyGauche * 0.5;
        double v3 = (BarrierSyn + BarrierEclipsed) * 0.5 - EnergyGauche * 0.5;
        double e = 0.5 * v1 * (1.0 + cos(rad))
                 + 0.5 * v2 * (1.0 - cos(2.0 * rad))
                 + 0.5 * v3 * (1.0 + cos(3.0 * rad));
        return fmax( 0.0, e );
    }
}

static void SetupConformPreset( const char *key )
{
    ConformRingMode = 0;
    ConformHasMethyl = 0;
    ConformAngleDeg = 180.0;

    if( !strcasecmp(key, "ethane") || !strcasecmp(key, "c2h6") || !strcmp(key, "2") )
    {   snprintf( ConformTitle, sizeof(ConformTitle), "Ethane (CH3-CH3) - Staggered (0 kJ/mol) vs Eclipsed (12.1 kJ/mol)" );
        SetGroup( &FrontGroups[0], "H", 0x00F8FAFC, 10.5, 0 );
        SetGroup( &FrontGroups[1], "H", 0x00F8FAFC, 10.5, 0 );
        SetGroup( &FrontGroups[2], "H", 0x00F8FAFC, 10.5, 0 );
        SetGroup( &BackGroups[0],  "H", 0x00F8FAFC, 10.5, 0 );
        SetGroup( &BackGroups[1],  "H", 0x00F8FAFC, 10.5, 0 );
        SetGroup( &BackGroups[2],  "H", 0x00F8FAFC, 10.5, 0 );
        BarrierSyn = 12.1; BarrierEclipsed = 12.1; EnergyGauche = 0.0;
    } else if( !strcasecmp(key, "dichloroethane") || !strcasecmp(key, "c2h4cl2") || !strcmp(key, "3") )
    {   snprintf( ConformTitle, sizeof(ConformTitle), "1,2-Dichloroethane (ClCH2-CH2Cl) - Dipole & Steric Barrier" );
        SetGroup( &FrontGroups[0], "Cl", 0x0022C55E, 15.5, 1 );
        SetGroup( &FrontGroups[1], "H",  0x00F8FAFC, 10.0, 0 );
        SetGroup( &FrontGroups[2], "H",  0x00F8FAFC, 10.0, 0 );
        SetGroup( &BackGroups[0],  "Cl", 0x0022C55E, 15.5, 1 );
        SetGroup( &BackGroups[1],  "H",  0x00F8FAFC, 10.0, 0 );
        SetGroup( &BackGroups[2],  "H",  0x00F8FAFC, 10.0, 0 );
        BarrierSyn = 21.5; BarrierEclipsed = 15.0; EnergyGauche = 4.6;
    } else if( !strcasecmp(key, "cyclohexane") || !strcasecmp(key, "c6h12") || !strcmp(key, "4") )
    {   snprintf( ConformTitle, sizeof(ConformTitle), "Cyclohexane (C6H12) - 3D Chair <-> Twist-Boat <-> Flipped Chair" );
        ConformRingMode = 1;
        ConformHasMethyl = 0;
        ConformAngleDeg = 0.0;
    } else if( !strcasecmp(key, "methylcyclohexane") || !strcasecmp(key, "c7h14") || !strcmp(key, "5") )
    {   snprintf( ConformTitle, sizeof(ConformTitle), "Methylcyclohexane - Axial (+7.6 kJ/mol) vs Equatorial (0 kJ/mol)" );
        ConformRingMode = 1;
        ConformHasMethyl = 1;
        ConformAngleDeg = 0.0;
    } else if( !strcasecmp(key, "propane") || !strcasecmp(key, "c3h8") )
    {   snprintf( ConformTitle, sizeof(ConformTitle), "Propane (CH3-CH2-CH3) - C1-C2 Rotational Barrier (14.2 kJ/mol)" );
        SetGroup( &FrontGroups[0], "CH3", 0x0038BDF8, 15.0, 1 );
        SetGroup( &FrontGroups[1], "H",   0x00F8FAFC, 10.0, 0 );
        SetGroup( &FrontGroups[2], "H",   0x00F8FAFC, 10.0, 0 );
        SetGroup( &BackGroups[0],  "H",   0x00F8FAFC, 10.0, 0 );
        SetGroup( &BackGroups[1],  "H",   0x00F8FAFC, 10.0, 0 );
        SetGroup( &BackGroups[2],  "H",   0x00F8FAFC, 10.0, 0 );
        BarrierSyn = 14.2; BarrierEclipsed = 14.2; EnergyGauche = 0.0;
    } else
    {   /* Standard: Butan (CH3-CH2-CH2-CH3) */
        snprintf( ConformTitle, sizeof(ConformTitle), "Butane (CH3-CH2-CH2-CH3) - Anti (0), Gauche (3.8), Syn (19 kJ/mol)" );
        SetGroup( &FrontGroups[0], "CH3", 0x0038BDF8, 15.5, 1 );
        SetGroup( &FrontGroups[1], "H",   0x00F8FAFC, 10.0, 0 );
        SetGroup( &FrontGroups[2], "H",   0x00F8FAFC, 10.0, 0 );
        SetGroup( &BackGroups[0],  "CH3", 0x00F59E0B, 15.5, 1 );
        SetGroup( &BackGroups[1],  "H",   0x00F8FAFC, 10.0, 0 );
        SetGroup( &BackGroups[2],  "H",   0x00F8FAFC, 10.0, 0 );
        BarrierSyn = 19.0; BarrierEclipsed = 16.0; EnergyGauche = 3.8;
    }
}

int StartConformSimulation( const char *arg )
{
    const char *p = arg ? arg : "";
    while( *p && isspace((unsigned char)*p) ) p++;

    SetupConformPreset( *p ? p : "butane" );

    ConformZoom = 1.0;
    ConformRotX = 0.25;
    ConformRotY = 0.35;
    ConformPaused = 0;

    ResetAll3DViews();
    ConformViewActive = 1;
    ActiveMenu = -1;

    snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(274), ConformTitle );
    return 1;
}

void OpenConformDialog(void)
{
    FILE *fp = NULL;
    char scriptPath[600];
    char choice[160] = "";
    char cmd[800];
    const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";

    GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
    snprintf( cmd, sizeof(cmd), "python \"%s\" --conform-builder --lang \"%s\"", scriptPath, lf );
#else
    snprintf( cmd, sizeof(cmd), "python3 \"%s\" --conform-builder --lang \"%s\"", scriptPath, lf );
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
    {   StartConformSimulation( choice );
        TransferImage();
    }
}

static void ProjectConf3D( double x, double y, double z, int cx, int cy, double scale,
                           int *sx, int *sy )
{
    double cy_rot = cos(ConformRotY), sy_rot = sin(ConformRotY);
    double cx_rot = cos(ConformRotX), sx_rot = sin(ConformRotX);
    double x1 = x * cy_rot + z * sy_rot;
    double z1 = -x * sy_rot + z * cy_rot;
    double y2 = y * cx_rot - z1 * sx_rot;
    double z2 = y * sx_rot + z1 * cx_rot;
    double persp = 700.0 / (700.0 + z2);

    *sx = cx + (int)(x1 * scale * persp);
    *sy = cy + (int)(y2 * scale * persp);
}

static void DrawConfSphere( int cx, int cy, int rad, Pixel baseCol )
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

static void DrawConfLine( int x1, int y1, int x2, int y2, int thick, Pixel col )
{
    int s, steps = 32;
    for( s = 0; s <= steps; s++ )
    {   double f = (double)s / (double)steps;
        int px = x1 + (int)((x2 - x1) * f);
        int py = y1 + (int)((y2 - y1) * f);
        FillRectBuffer( px - thick / 2, py - thick / 2, thick, thick, col );
    }
}

void DrawConformSimulator(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int cx = (int)(XRange * 0.27);
    int cy = (topY + botY) / 2;
    double scale = (fmin(XRange * 0.48, botY - topY) / 360.0) * ConformZoom;
    double deg = ConformAngleDeg;
    double curE;
    char stateLbl[96];
    int k, s;

    while( deg < 0.0 ) deg += 360.0;
    while( deg >= 360.0 ) deg -= 360.0;
    curE = EvalConformEnergy( deg );

    FillRectBuffer( 0, topY, XRange, botY - topY, 0x00070D19 );

    if( ConformRingMode )
    {   /* 1A. 3D Sykloheksan Ring-Flip (Stol A <-> Halvstol <-> Vri-bat <-> Omklappet Stol B) */
        double flipCos = cos( deg * 0.0174532925 ); /* +1 = Stol A, 0 = Bat/Vri-bat, -1 = Stol B */
        double twistSin = sin( deg * 0.0174532925 );
        double ringX[6], ringY[6], ringZ[6];
        int sx[6], sy[6];

        for( k = 0; k < 6; k++ )
        {   double a = k * 1.04719755;
            double pucker = ((k % 2 == 0) ? 1.0 : -1.0) * 24.0 * flipCos;
            double boatLift = (k == 0 || k == 3) ? (22.0 * (1.0 - fabs(flipCos))) : 0.0;
            double twist = ((k == 1 || k == 4) ? 1.0 : ((k == 2 || k == 5) ? -1.0 : 0.0)) * 12.0 * twistSin;
            ringX[k] = cos(a) * 76.0;
            ringZ[k] = sin(a) * 76.0;
            ringY[k] = pucker - boatLift + twist;
            ProjectConf3D( ringX[k], ringY[k], ringZ[k], cx, cy, scale, &sx[k], &sy[k] );
        }

        /* Tegn C-C ringbindinger */
        for( k = 0; k < 6; k++ )
            DrawConfLine( sx[k], sy[k], sx[(k + 1) % 6], sy[(k + 1) % 6], 4, 0x0094A3B8 );

        /* Tegn aksiale (rod) og ekvatoriale (gronn) substituenter pa hvert karbon */
        for( k = 0; k < 6; k++ )
        {   double upSign = (k % 2 == 0) ? -1.0 : 1.0;
            /* Aksial vektor blir ekvatorial nar flipCos skifter fortegn */
            double axY = ringY[k] + upSign * (44.0 * flipCos);
            double axR = 76.0 + 42.0 * (1.0 - fabs(flipCos));
            double a = k * 1.04719755;
            double axX = cos(a) * axR;
            double axZ = sin(a) * axR;

            double eqY = ringY[k] - upSign * (14.0 * flipCos);
            double eqR = 76.0 + 44.0 * fabs(flipCos);
            double eqX = cos(a) * eqR;
            double eqZ = sin(a) * eqR;

            int asx, asy, esx, esy;
            int isAxNow = (fabs(flipCos) > 0.45);
            ProjectConf3D( axX, axY, axZ, cx, cy, scale, &asx, &asy );
            ProjectConf3D( eqX, eqY, eqZ, cx, cy, scale, &esx, &esy );

            DrawConfLine( sx[k], sy[k], asx, asy, 2, isAxNow ? 0x00EF4444 : 0x0022C55E );
            DrawConfLine( sx[k], sy[k], esx, esy, 2, isAxNow ? 0x0022C55E : 0x00EF4444 );

            /* Metylgruppe pa C1 (k == 0) hvis Methylcyclohexane */
            if( ConformHasMethyl && k == 0 )
            {   DrawConfSphere( asx, asy, (int)(13.5 * scale), isAxNow ? 0x00EF4444 : 0x0022C55E );
                SetFontSize( 9 );
                DrawBoldText( asx - 10, asy - 12, isAxNow ? "CH3 (Axial)" : "CH3 (Eq)", 4 );
            } else
            {   DrawConfSphere( asx, asy, (int)(8.5 * scale), isAxNow ? 0x00FCA5A5 : 0x0086EFAC );
            }
            DrawConfSphere( esx, esy, (int)(8.5 * scale), isAxNow ? 0x0086EFAC : 0x00FCA5A5 );

            DrawConfSphere( sx[k], sy[k], (int)(14.0 * scale), 0x00909090 );
            SetFontSize( 10 );
            DrawBoldText( sx[k] - 4, sy[k] + 4, "C", 4 );
        }

        if( fabs(flipCos) > 0.85 )
            snprintf( stateLbl, sizeof(stateLbl), "%s (E = %.1f kJ/mol)",
                      (flipCos > 0) ? (ConformHasMethyl ? "Chair A: Axial CH3 (Unstable)" : "Chair Conformation A")
                                    : (ConformHasMethyl ? "Flipped Chair B: Equatorial CH3 (Stable!)" : "Flipped Chair Conformation B"),
                      curE );
        else if( fabs(flipCos) < 0.25 )
            snprintf( stateLbl, sizeof(stateLbl), "Boat / Twist-Boat Intermediate (E = %.1f kJ/mol)", curE );
        else
            snprintf( stateLbl, sizeof(stateLbl), "Half-Chair Transition State (E = %.1f kJ/mol)", curE );
    } else
    {   /* 1B. 3D C2-C3 Rotasjon rundt enkeltbinding */
        double c2x = -46.0, c2y = 0.0, c2z = 0.0;
        double c3x =  46.0, c3y = 0.0, c3z = 0.0;
        int s2x, s2y, s3x, s3y;
        double phiRad = deg * 0.0174532925;

        ProjectConf3D( c2x, c2y, c2z, cx, cy, scale, &s2x, &s2y );
        ProjectConf3D( c3x, c3y, c3z, cx, cy, scale, &s3x, &s3y );

        DrawConfLine( s2x, s2y, s3x, s3y, 5, 0x0038BDF8 );

        /* Bakre C3-substituenter (faste ved 0, 120, 240 grader) */
        for( k = 0; k < 3; k++ )
        {   double a = k * 2.0943951 - 1.5707963;
            double gx = c3x + 24.0;
            double gy = cos(a) * 58.0;
            double gz = sin(a) * 58.0;
            int gsx, gsy;
            ProjectConf3D( gx, gy, gz, cx, cy, scale, &gsx, &gsy );
            DrawConfLine( s3x, s3y, gsx, gsy, 3, 0x0094A3B8 );
            DrawConfSphere( gsx, gsy, (int)(BackGroups[k].rad * scale), BackGroups[k].col );
            SetFontSize( 9 );
            DrawBoldText( gsx - 6, gsy + 4, BackGroups[k].sym, 4 );
        }

        DrawConfSphere( s3x, s3y, (int)(15.0 * scale), 0x0064748B );
        SetFontSize( 10 );
        DrawBoldText( s3x - 7, s3y + 4, "C3", 4 );

        /* Fremre C2-substituenter (roterer med phiRad) */
        for( k = 0; k < 3; k++ )
        {   double a = k * 2.0943951 - 1.5707963 + phiRad;
            double gx = c2x - 24.0;
            double gy = cos(a) * 58.0;
            double gz = sin(a) * 58.0;
            int gsx, gsy;
            ProjectConf3D( gx, gy, gz, cx, cy, scale, &gsx, &gsy );
            DrawConfLine( s2x, s2y, gsx, gsy, 3, 0x00CBD5E1 );
            DrawConfSphere( gsx, gsy, (int)(FrontGroups[k].rad * scale), FrontGroups[k].col );
            SetFontSize( 9 );
            DrawBoldText( gsx - 6, gsy + 4, FrontGroups[k].sym, 4 );
        }

        DrawConfSphere( s2x, s2y, (int)(15.5 * scale), 0x0094A3B8 );
        SetFontSize( 10 );
        DrawBoldText( s2x - 7, s2y + 4, "C2", 4 );

        /* Navngi konformasjon ut fra torsjonsvinkel */
        if( deg < 18.0 || deg > 342.0 )
            snprintf( stateLbl, sizeof(stateLbl), "Syn-Periplanar / Full Eclipse (0 deg, E = %.1f kJ/mol)", curE );
        else if( fabs(deg - 180.0) <= 18.0 )
            snprintf( stateLbl, sizeof(stateLbl), "Anti-Periplanar / Staggered (180 deg, E = %.1f kJ/mol)", curE );
        else if( fabs(deg - 60.0) <= 18.0 || fabs(deg - 300.0) <= 18.0 )
            snprintf( stateLbl, sizeof(stateLbl), "Gauche Conformation (%.0f deg, E = %.1f kJ/mol)", deg, curE );
        else if( fabs(deg - 120.0) <= 18.0 || fabs(deg - 240.0) <= 18.0 )
            snprintf( stateLbl, sizeof(stateLbl), "Eclipsed Barrier (%.0f deg, E = %.1f kJ/mol)", deg, curE );
        else
            snprintf( stateLbl, sizeof(stateLbl), "Skew / Intermediate Torsion (%.0f deg, E = %.1f kJ/mol)", deg, curE );
    }

    /* 2. Hoyre panel: Overst = Live 2D Newman-projeksjon (hvis C-C modus), Nederst = Torsjonsenergikurve */
    {   int boxW = (int)(XRange * 0.45);
        int boxH = botY - topY - 110;
        int bx = XRange - boxW - 18;
        int by = topY + 22;

        if( boxW > 260 && boxH > 200 )
        {   FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 3, 0x0038BDF8 );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

            SetFontSize( 11 );
            DrawBoldText( bx + 12, by + 18, stateLbl, 4 );

/* 2D Newman-projeksjon i ovre halvdel av panelet */
if( !ConformRingMode )
{   int ncx = bx + boxW / 2;
int ncy = by + (int)(boxH * 0.34);
int rCircle = 30;
int rArm = 64;
double phiRad = deg * 0.0174532925;
int aStep;
/* Bakre C3-bindinger (starter ved sirkelens kant) */
for( k = 0; k < 3; k++ )
{   double a = k * 2.0943951 - 1.5707963;
int x1 = ncx + (int)(cos(a) * rCircle);
int y1 = ncy + (int)(sin(a) * rCircle);
int x2 = ncx + (int)(cos(a) * rArm);
int y2 = ncy + (int)(sin(a) * rArm);
DrawConfLine( x1, y1, x2, y2, 3, 0x0064748B );
DrawConfSphere( x2, y2, 11, BackGroups[k].col );
SetFontSize( 9 );
DrawBoldText( x2 - 7, y2 + 4, BackGroups[k].sym, 4 );
}
/* Bakre C3 sirkel */
for( aStep = 0; aStep < 72; aStep++ )
{   double aa = aStep * (6.2831853 / 72.0);
FillRectBuffer( ncx + (int)(cos(aa) * rCircle) - 1, ncy + (int)(sin(aa) * rCircle) - 1, 3, 3, 0x0094A3B8 );
}
/* Fremre C2-bindinger (gaar helt til sentrum ncx, ncy) /
for( k = 0; k < 3; k++ )
{   double a = k * 2.0943951 - 1.5707963 + phiRad;
int x2 = ncx + (int)(cos(a) * (rArm - 4));
int y2 = ncy + (int)(sin(a) * (rArm - 4));
DrawConfLine( ncx, ncy, x2, y2, 3, 0x00F8FAFC );
DrawConfSphere( x2, y2, 10, FrontGroups[k].col );
SetFontSize( 9 );
DrawBoldText( x2 - 7, y2 + 4, FrontGroups[k].sym, 4 );
}
} else
{   / Forklaringskort for aksial vs ekvatorial i sykloheksan */
SetFontSize( 10 );
DrawBoldText( bx + 16, by + 48, "Chair (0 kJ/mol): All C-C bonds staggered (109.5 deg)", 4 );
DrawBoldText( bx + 16, by + 68, "Half-Chair (+45 kJ/mol): Angle & torsional strain peak", 4 );
DrawBoldText( bx + 16, by + 88, "Twist-Boat (+23 kJ/mol): Relieves flagpole H-H clash", 4 );
if( ConformHasMethyl )
DrawBoldText( bx + 16, by + 108, "1,3-Diaxial Strain: Axial CH3 clashes with C3 & C5 axial H (+7.6 kJ/mol)", 4 );
}
/* Torsjonsenergidiagram E(phi) i nedre halvdel av panelet */
{   int gx0 = bx + 44, gx1 = bx + boxW - 22;
int gyTop = by + (int)(boxH * 0.60);
int gyBot = by + boxH - 32;
int gW = gx1 - gx0, gH = gyBot - gyTop;
double maxE = ConformRingMode ? 55.0 : 24.0;
int prevX = -1, prevY = -1;
FillRectBuffer( gx0, gyTop, 2, gH, 0x0064748B );
FillRectBuffer( gx0, gyBot, gW, 2, 0x0064748B );
SetFontSize( 9 );
DrawBoldText( bx + 6, gyTop + 8, ConformRingMode ? "55 kJ" : "24 kJ", 4 );
DrawBoldText( bx + 12, gyBot, "0 kJ", 4 );
DrawBoldText( gx0, gyBot + 14, "0 deg", 4 );
DrawBoldText( gx0 + gW / 2 - 14, gyBot + 14, "180 deg", 4 );
DrawBoldText( gx1 - 32, gyBot + 14, "360 deg", 4 );
for( s = 0; s <= gW; s++ )
{   double d = ((double)s / (double)gW) * 360.0;
double eVal = EvalConformEnergy( d );
int px = gx0 + s;
int py = gyBot - 3 - (int)((eVal / maxE) * (gH - 10));
FillRectBuffer( px, py, 2, 2, 0x0010B981 );
if( prevX >= 0 )
{   int y1 = (py < prevY) ? py : prevY;
int y2 = (py > prevY) ? py : prevY;
FillRectBuffer( px, y1, 2, (y2 - y1) + 2, 0x0010B981 );
}
prevX = px;
prevY = py;
}
/* Lysende gul prikk for navaerende vinkel og energi */
{   int dotX = gx0 + (int)((deg / 360.0) * gW);
int dotY = gyBot - 3 - (int)((curE / maxE) * (gH - 10));
DrawConfSphere( dotX, dotY, 6, 0x00FACC15 );
}
}
}
}
/* 3. Topp- og bunntekst */
SetFontSize( 11 );
DrawBoldText( 16, topY + 14, ConformRingMode ? TR(278) : TR(277), 4 );
SetFontSize( 12 );
DrawBoldText( 16, botY - 42, ConformTitle, 4 );
SetFontSize( 10 );
DrawBoldText( 16, botY - 20, TR(279), 4 );
}

int HandleConformGraphClick( int mx, int my )
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int boxW = (int)(XRange * 0.45);
    int boxH = botY - topY - 110;
    int bx = XRange - boxW - 18;
    int by = topY + 22;
    int gx0 = bx + 44, gx1 = bx + boxW - 22;
    int gyTop = by + (int)(boxH * 0.60);
    int gyBot = by + boxH - 32;

    if( mx < gx0 || mx > gx1 || my < gyTop - 12 || my > gyBot + 12 )
        return 0;

    ConformAngleDeg = ((double)(mx - gx0) / (double)(gx1 - gx0)) * 360.0;
    if( ConformAngleDeg < 0.0 ) ConformAngleDeg = 0.0;
    if( ConformAngleDeg > 359.0 ) ConformAngleDeg = 359.0;
    ConformPaused = 1;
    return 1;
}
