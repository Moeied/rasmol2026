#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "rasmol.h"
#include "sdl_gui.h"

extern void ResetAll3DViews(void);

int PhaseViewActive = 0;
double PhaseTime = 0.0;
double PhaseZoom = 1.0;
double PhaseRotX = 0.25;
double PhaseRotY = 0.35;
int PhasePaused = 0;

double PhaseTempC = 25.0;     /* Naavaerende temperatur i Celsius */
double PhasePressAtm = 1.0;   /* Naavaerende trykk i atm */
int PhaseJumpPreset = 0;
int PhaseAutoSweep = 0;
int PhaseSweepDir = 1;

#define NUM_PHASE_MOLS 27

typedef struct {
    double x, y, z;
    double vx, vy, vz;
    double gx, gy, gz; /* Fast gitterposisjon */
} PhaseParticle;

static PhaseParticle PMols[NUM_PHASE_MOLS];

static double TripleTempC = 0.01;
static double TriplePressAtm = 0.006;
static double CritTempC = 374.0;
static double CritPressAtm = 218.0;
static double TMinC = -60.0, TMaxC = 420.0;
static double PMinAtm = 0.001, PMaxAtm = 300.0;
static int IsWaterAnomaly = 1; /* 1 = Smeltekurve heller mot venstre (H2O) */
static Pixel MolColor = 0x0038BDF8;
static const char *MolSym = "H2O";
static char PhaseTitle[160] = "Water (H2O) - Phase Diagram & 3D States of Matter";

static void InitPhaseParticles(void)
{
    int i = 0, ix, iy, iz;
    for( ix = 0; ix < 3; ix++ )
        for( iy = 0; iy < 3; iy++ )
            for( iz = 0; iz < 3; iz++ )
            {   double gx = (ix - 1) * 44.0;
                double gy = 30.0 + (iy - 1) * 28.0;
                double gz = (iz - 1) * 44.0;
                PMols[i].gx = gx;
                PMols[i].gy = gy;
                PMols[i].gz = gz;
                PMols[i].x = gx;
                PMols[i].y = gy;
                PMols[i].z = gz;
                PMols[i].vx = ((i % 3) - 1) * 1.4 + 0.5;
                PMols[i].vy = (((i / 3) % 3) - 1) * 1.3 - 0.4;
                PMols[i].vz = (((i / 9) % 3) - 1) * 1.5 + 0.3;
                i++;
            }
}

/* Beregn likevektstrykk (atm) for sublimasjon/fordampning ved temperatur T (C) */
static double EvalVaporCurveAtm( double tempC )
{
    double tK = tempC + 273.15;
    double ttK = TripleTempC + 273.15;
    double tcK = CritTempC + 273.15;
    if( tK <= 10.0 ) tK = 10.0;
    if( fabs(tcK - ttK) < 1.0 ) return TriplePressAtm;
    double frac = (1.0 / ttK - 1.0 / tK) / (1.0 / ttK - 1.0 / tcK);
    double logP = log(TriplePressAtm) + frac * (log(CritPressAtm) - log(TriplePressAtm));
    return exp( logP );
}

/* Beregn smeltetemperatur (C) ved trykk P (atm) */
static double EvalMeltingTempC( double pressAtm )
{
    if( pressAtm <= TriplePressAtm ) return TripleTempC;
    double logRatio = log10( pressAtm / TriplePressAtm );
    if( IsWaterAnomaly )
        return TripleTempC - 2.2 * logRatio; /* Vann: hoyere trykk senker smeltepunktet */
    else
        return TripleTempC + 6.5 * logRatio; /* Normalt stoff: hoyere trykk oker smeltepunktet */
}

/* Returner tilstand: 0=Solid, 1=Liquid, 2=Gas, 3=Supercritical */
static int GetCurrentPhaseState(void)
{
    if( PhaseTempC >= CritTempC && PhasePressAtm >= CritPressAtm )
        return 3; /* Superkritisk vaeske */
    if( PhasePressAtm < TriplePressAtm )
    {   double subP = EvalVaporCurveAtm( PhaseTempC );
        return (PhasePressAtm >= subP) ? 0 : 2;
    } else
    {   double meltT = EvalMeltingTempC( PhasePressAtm );
        if( PhaseTempC < meltT )
            return 0; /* Fast stoff */
        if( PhaseTempC >= CritTempC )
            return 2; /* Gass */
        double vapP = EvalVaporCurveAtm( PhaseTempC );
        return (PhasePressAtm >= vapP) ? 1 : 2;
    }
}

static void SetupPhasePreset( const char *key )
{
    PhaseJumpPreset = 0;

    if( !strcasecmp(key, "co2") || !strcmp(key, "2") )
    {   snprintf( PhaseTitle, sizeof(PhaseTitle), "Carbon Dioxide (CO2) - Sublimation at 1 atm, Liquid > 5.1 atm" );
        TripleTempC = -56.6; TriplePressAtm = 5.11;
        CritTempC = 31.0;    CritPressAtm = 72.8;
        TMinC = -90.0;       TMaxC = 80.0;
        PMinAtm = 0.1;       PMaxAtm = 120.0;
        IsWaterAnomaly = 0;
        MolColor = 0x0094A3B8;
        MolSym = "CO2";
        PhaseTempC = -40.0;
        PhasePressAtm = 1.0; /* Gass/sublimasjon ved 1 atm! */
    } else if( !strcasecmp(key, "n2") || !strcasecmp(key, "nitrogen") || !strcmp(key, "3") )
    {   snprintf( PhaseTitle, sizeof(PhaseTitle), "Nitrogen (N2) - Cryogenic Boiling (-195.8 C) & Supercritical N2" );
        TripleTempC = -210.0; TriplePressAtm = 0.124;
        CritTempC = -147.0;   CritPressAtm = 33.5;
        TMinC = -230.0;       TMaxC = -100.0;
        PMinAtm = 0.02;       PMaxAtm = 60.0;
        IsWaterAnomaly = 0;
        MolColor = 0x0060A5FA;
        MolSym = "N2";
        PhaseTempC = -200.0;
        PhasePressAtm = 1.0; /* Flytende nitrogen ved 1 atm */
    } else if( !strcasecmp(key, "ethanol") || !strcasecmp(key, "c2h5oh") || !strcmp(key, "4") )
    {   snprintf( PhaseTitle, sizeof(PhaseTitle), "Ethanol (C2H5OH) - Melting (-114 C) & Boiling (78.4 C)" );
        TripleTempC = -114.1; TriplePressAtm = 0.0001;
        CritTempC = 241.0;    CritPressAtm = 60.6;
        TMinC = -140.0;       TMaxC = 280.0;
        PMinAtm = 0.00005;    PMaxAtm = 100.0;
        IsWaterAnomaly = 0;
        MolColor = 0x0034D399;
        MolSym = "EtOH";
        PhaseTempC = 25.0;
        PhasePressAtm = 1.0;
    } else
    {   /* Standard: Vann (H2O) */
        snprintf( PhaseTitle, sizeof(PhaseTitle), "Water (H2O) - Triple Point (0.01 C, 0.006 atm) & Critical Point (374 C)" );
        TripleTempC = 0.01;  TriplePressAtm = 0.006;
        CritTempC = 374.0;   CritPressAtm = 218.0;
        TMinC = -50.0;       TMaxC = 430.0;
        PMinAtm = 0.001;     PMaxAtm = 300.0;
        IsWaterAnomaly = 1;
        MolColor = 0x0038BDF8;
        MolSym = "H2O";
        PhaseTempC = 25.0;
        PhasePressAtm = 1.0;
    }
    InitPhaseParticles();
}

void StepPhaseParticles( double dt )
{
    if( PhaseAutoSweep )
    {   double span = (TMaxC - TMinC) * 0.14;
        PhaseTempC += PhaseSweepDir * span * dt;
        if( PhaseTempC >= TMaxC - 8.0 ) { PhaseTempC = TMaxC - 8.0; PhaseSweepDir = -1; }
        if( PhaseTempC <= TMinC + 8.0 ) { PhaseTempC = TMinC + 8.0; PhaseSweepDir =  1; }
    }
    int state = GetCurrentPhaseState();
    double tNorm = fmax( 0.05, (PhaseTempC - TMinC) / (TMaxC - TMinC) );
    int i;

    for( i = 0; i < NUM_PHASE_MOLS; i++ )
    {   if( state == 0 )
        {   /* Fast stoff: gittervibrasjon rundt (gx, gy, gz) */
            double amp = 2.0 + 4.5 * tNorm;
            PMols[i].x = PMols[i].gx + sin( PhaseTime * 7.5 + i * 1.7 ) * amp;
            PMols[i].y = PMols[i].gy + cos( PhaseTime * 8.2 + i * 2.3 ) * amp;
            PMols[i].z = PMols[i].gz + sin( PhaseTime * 6.9 + i * 1.1 ) * amp;
        } else if( state == 1 )
        {   /* Vaeske: samlet i nedre halvdel (y: 12..78), glir og virvler fritt */
            double spd = (1.2 + 2.6 * tNorm) * dt * 24.0;
            PMols[i].x += PMols[i].vx * spd + sin( PhaseTime * 2.0 + i ) * 0.6;
            PMols[i].y += PMols[i].vy * spd * 0.65 + 0.35;
            PMols[i].z += PMols[i].vz * spd + cos( PhaseTime * 2.1 + i ) * 0.6;
            if( PMols[i].x < -68.0 ) { PMols[i].x = -68.0; PMols[i].vx = fabs(PMols[i].vx); }
            if( PMols[i].x >  68.0 ) { PMols[i].x =  68.0; PMols[i].vx = -fabs(PMols[i].vx); }
            if( PMols[i].y <  10.0 ) { PMols[i].y =  10.0; PMols[i].vy = fabs(PMols[i].vy); }
            if( PMols[i].y >  74.0 ) { PMols[i].y =  74.0; PMols[i].vy = -fabs(PMols[i].vy); }
            if( PMols[i].z < -68.0 ) { PMols[i].z = -68.0; PMols[i].vz = fabs(PMols[i].vz); }
            if( PMols[i].z >  68.0 ) { PMols[i].z =  68.0; PMols[i].vz = -fabs(PMols[i].vz); }
        } else
        {   /* Gass eller Superkritisk vaeske: fyller hele 3D-boksen (-72..72) med hoy fart */
            double spd = (2.8 + 5.2 * tNorm) * dt * 28.0;
            PMols[i].x += PMols[i].vx * spd;
            PMols[i].y += PMols[i].vy * spd;
            PMols[i].z += PMols[i].vz * spd;
            if( PMols[i].x < -72.0 ) { PMols[i].x = -72.0; PMols[i].vx = fabs(PMols[i].vx); }
            if( PMols[i].x >  72.0 ) { PMols[i].x =  72.0; PMols[i].vx = -fabs(PMols[i].vx); }
            if( PMols[i].y < -72.0 ) { PMols[i].y = -72.0; PMols[i].vy = fabs(PMols[i].vy); }
            if( PMols[i].y >  72.0 ) { PMols[i].y =  72.0; PMols[i].vy = -fabs(PMols[i].vy); }
            if( PMols[i].z < -72.0 ) { PMols[i].z = -72.0; PMols[i].vz = fabs(PMols[i].vz); }
            if( PMols[i].z >  72.0 ) { PMols[i].z =  72.0; PMols[i].vz = -fabs(PMols[i].vz); }
        }
    }
}

void JumpPhaseSpecialPoint(void)
{
    PhaseJumpPreset = (PhaseJumpPreset + 1) % 4;
    if( PhaseJumpPreset == 0 )
    {   /* Trippelpunkt */
        PhaseTempC = TripleTempC;
        PhasePressAtm = TriplePressAtm;
    } else if( PhaseJumpPreset == 1 )
    {   /* Normalt trykk (1 atm), vaeske/gass overgang */
        PhasePressAtm = 1.0;
        PhaseTempC = (TripleTempC + CritTempC) * 0.32;
    } else if( PhaseJumpPreset == 2 )
    {   /* Kritisk punkt */
        PhaseTempC = CritTempC;
        PhasePressAtm = CritPressAtm;
    } else
    {   /* Superkritisk omrade */
        PhaseTempC = CritTempC + (TMaxC - CritTempC) * 0.55;
        PhasePressAtm = CritPressAtm * 1.25;
    }
}

int StartPhaseSimulation( const char *arg )
{
    const char *p = arg ? arg : "";
    while( *p && isspace((unsigned char)*p) ) p++;

    SetupPhasePreset( *p ? p : "h2o" );

    PhaseTime = 0.0;
    PhaseZoom = 1.0;
    PhaseRotX = 0.25;
    PhaseRotY = 0.35;
    PhasePaused = 0;

    ResetAll3DViews();
    PhaseViewActive = 1;
    ActiveMenu = -1;

    snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(286), PhaseTitle );
    return 1;
}

void OpenPhaseDialog(void)
{
    FILE *fp = NULL;
    char scriptPath[600];
    char choice[160] = "";
    char cmd[800];
    const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";

    GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
    snprintf( cmd, sizeof(cmd), "python \"%s\" --phase-builder --lang \"%s\"", scriptPath, lf );
#else
    snprintf( cmd, sizeof(cmd), "python3 \"%s\" --phase-builder --lang \"%s\"", scriptPath, lf );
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
{   StartPhaseSimulation( choice );
TransferImage();
}
}

static void ProjectPhase3D( double x, double y, double z, int cx, int cy, double scale,
                            int *sx, int *sy )
{
    double cy_rot = cos(PhaseRotY), sy_rot = sin(PhaseRotY);
    double cx_rot = cos(PhaseRotX), sx_rot = sin(PhaseRotX);
    double x1 = x * cy_rot + z * sy_rot;
    double z1 = -x * sy_rot + z * cy_rot;
    double y2 = y * cx_rot - z1 * sx_rot;
    double z2 = y * sx_rot + z1 * cx_rot;
    double persp = 720.0 / (720.0 + z2);

    *sx = cx + (int)(x1 * scale * persp);
    *sy = cy + (int)(y2 * scale * persp);
}

static void DrawPhaseSphere( int cx, int cy, int rad, Pixel baseCol )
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

static void DrawPhaseLine( int x1, int y1, int x2, int y2, int thick, Pixel col )
{
    int s, steps = 28;
    for( s = 0; s <= steps; s++ )
    {   double f = (double)s / (double)steps;
        int px = x1 + (int)((x2 - x1) * f);
        int py = y1 + (int)((y2 - y1) * f);
        FillRectBuffer( px - thick / 2, py - thick / 2, thick, thick, col );
    }
}

void DrawPhaseSimulator(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int cx = (int)(XRange * 0.26);
    int cy = (topY + botY) / 2;
    double scale = (fmin(XRange * 0.46, botY - topY) / 340.0) * PhaseZoom;
    int state = GetCurrentPhaseState();
    int i, s;

    FillRectBuffer( 0, topY, XRange, botY - topY, 0x00070D19 );

    /* 1. Tegn 3D-beholder (kube -82..82) med stemplingslokk for trykk */
    {   double b = 82.0;
        double topLid = (state == 0 || state == 1) ? 4.0 : -b;
        double vx[8] = { -b,  b,  b, -b, -b,  b,  b, -b };
        double vy[8] = { topLid, topLid, topLid, topLid,  b,  b,  b,  b };
        double vz[8] = { -b, -b,  b,  b, -b, -b,  b,  b };
        int sx[8], sy[8];
        int edges[12][2] = {
            {0,1},{1,2},{2,3},{3,0},
            {4,5},{5,6},{6,7},{7,4},
            {0,4},{1,5},{2,6},{3,7}
        };
        for( i = 0; i < 8; i++ )
            ProjectPhase3D( vx[i], vy[i], vz[i], cx, cy, scale, &sx[i], &sy[i] );
        for( i = 0; i < 12; i++ )
        {   Pixel ecol = (i < 4) ? 0x0038BDF8 : 0x00334155;
            DrawPhaseLine( sx[edges[i][0]], sy[edges[i][0]], sx[edges[i][1]], sy[edges[i][1]], (i < 4) ? 2 : 1, ecol );
        }
    }

    /* 2. Tegn ekte 3D-molekylstrukturer (H2O, CO2, N2 eller Etanol) for hver partikkel */
    for( i = 0; i < NUM_PHASE_MOLS; i++ )
    {   double mx = PMols[i].x, my = PMols[i].y, mz = PMols[i].z;
        double spin = (state == 0) ? (i * 0.4) : (PhaseTime * (1.2 + (i % 4) * 0.4) + i);
        double dx = cos( spin ) * 11.0;
        double dz = sin( spin ) * 11.0;
        int sx0, sy0;
        ProjectPhase3D( mx, my, mz, cx, cy, scale, &sx0, &sy0 );

        if( !strcmp(MolSym, "H2O") )
        {   /* Boyde H2O-molekyler (O i rodt + 2 H i hvitt) */
            int sxh1, syh1, sxh2, syh2;
            ProjectPhase3D( mx + dx, my + 7.5, mz + dz, cx, cy, scale, &sxh1, &syh1 );
            ProjectPhase3D( mx - dx, my + 7.5, mz - dz, cx, cy, scale, &sxh2, &syh2 );
            DrawPhaseLine( sx0, sy0, sxh1, syh1, 2, 0x00CBD5E1 );
            DrawPhaseLine( sx0, sy0, sxh2, syh2, 2, 0x00CBD5E1 );
            DrawPhaseSphere( sx0, sy0, (int)(8.0 * scale), 0x00EF4444 );
            DrawPhaseSphere( sxh1, syh1, (int)(5.0 * scale), 0x00F8FAFC );
            DrawPhaseSphere( sxh2, syh2, (int)(5.0 * scale), 0x00F8FAFC );
        } else if( !strcmp(MolSym, "CO2") )
        {   /* Lineaere O=C=O molekyler (C i gratt + 2 O i rodt) */
            int sxo1, syo1, sxo2, syo2;
            ProjectPhase3D( mx + dx * 1.25, my, mz + dz * 1.25, cx, cy, scale, &sxo1, &syo1 );
            ProjectPhase3D( mx - dx * 1.25, my, mz - dz * 1.25, cx, cy, scale, &sxo2, &syo2 );
            DrawPhaseLine( sx0, sy0, sxo1, syo1, 2, 0x0094A3B8 );
            DrawPhaseLine( sx0, sy0, sxo2, syo2, 2, 0x0094A3B8 );
            DrawPhaseSphere( sx0, sy0, (int)(7.5 * scale), 0x0064748B );
            DrawPhaseSphere( sxo1, syo1, (int)(7.0 * scale), 0x00EF4444 );
            DrawPhaseSphere( sxo2, syo2, (int)(7.0 * scale), 0x00EF4444 );
        } else if( !strcmp(MolSym, "N2") )
        {   /* Trippelbundne N2-molekyler (2 bla N-atomer) */
            int sxn1, syn1, sxn2, syn2;
            ProjectPhase3D( mx + dx * 0.7, my, mz + dz * 0.7, cx, cy, scale, &sxn1, &syn1 );
            ProjectPhase3D( mx - dx * 0.7, my, mz - dz * 0.7, cx, cy, scale, &sxn2, &syn2 );
            DrawPhaseLine( sxn1, syn1, sxn2, syn2, 3, 0x0093C5FD );
            DrawPhaseSphere( sxn1, syn1, (int)(7.5 * scale), 0x003B82F6 );
            DrawPhaseSphere( sxn2, syn2, (int)(7.5 * scale), 0x003B82F6 );
        } else
        {   /* Etanol (C-C-O-H kjede) */
            int sxc2, syc2, sxo, syo, sxh, syh;
            ProjectPhase3D( mx + dx * 0.9, my - 3.0, mz + dz * 0.9, cx, cy, scale, &sxc2, &syc2 );
            ProjectPhase3D( mx + dx * 1.7, my + 3.0, mz + dz * 1.7, cx, cy, scale, &sxo, &syo );
            ProjectPhase3D( mx + dx * 2.3, my - 2.0, mz + dz * 2.3, cx, cy, scale, &sxh, &syh );
            DrawPhaseLine( sx0, sy0, sxc2, syc2, 2, 0x0094A3B8 );
            DrawPhaseLine( sxc2, syc2, sxo, syo, 2, 0x0094A3B8 );
            DrawPhaseLine( sxo, syo, sxh, syh, 2, 0x00CBD5E1 );
            DrawPhaseSphere( sx0, sy0, (int)(7.0 * scale), 0x0064748B );
            DrawPhaseSphere( sxc2, syc2, (int)(7.0 * scale), 0x0064748B );
            DrawPhaseSphere( sxo, syo, (int)(7.0 * scale), 0x00EF4444 );
            DrawPhaseSphere( sxh, syh, (int)(4.5 * scale), 0x00F8FAFC );
        }
    }

    /* 3. Tegn interaktivt P/T-Fasediagram pa hoyre side */
    {   int boxW = (int)(XRange * 0.46);
        int boxH = botY - topY - 110;
        int bx = XRange - boxW - 18;
        int by = topY + 22;

        if( boxW > 260 && boxH > 200 )
        {   int gx0 = bx + 52, gx1 = bx + boxW - 22;
            int gyTop = by + 54, gyBot = by + boxH - 36;
            int gW = gx1 - gx0, gH = gyBot - gyTop;
            double logPMin = log10( PMinAtm );
            double logPMax = log10( PMaxAtm );

            FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 3,
                            (state == 0) ? 0x0038BDF8 : ((state == 1) ? 0x0010B981 : ((state == 2) ? 0x00F59E0B : 0x00A855F7)) );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

            /* Akser: Trykk log(P) pa Y, Temperatur T (C) pa X */
            FillRectBuffer( gx0, gyTop, 2, gH, 0x0064748B );
            FillRectBuffer( gx0, gyBot, gW, 2, 0x0064748B );

            SetFontSize( 9 );
            DrawBoldText( bx + 6, gyTop + 8, "P (atm)", 4 );
            DrawBoldText( bx + 12, gyBot, "Low P", 4 );
            DrawBoldText( gx1 - 44, gyBot + 14, "T (deg C)", 4 );

            /* Hjelpefunksjon-koordinater for Trippelpunkt og Kritisk punkt */
            int tx = gx0 + (int)(((TripleTempC - TMinC) / (TMaxC - TMinC)) * gW);
            int ty = gyBot - (int)(((log10(TriplePressAtm) - logPMin) / (logPMax - logPMin)) * gH);

            int cxPt = gx0 + (int)(((CritTempC - TMinC) / (TMaxC - TMinC)) * gW);
            int cyPt = gyBot - (int)(((log10(CritPressAtm) - logPMin) / (logPMax - logPMin)) * gH);

            /* Tegn 1 atm horisontal referanselinje */
            if( 1.0 >= PMinAtm && 1.0 <= PMaxAtm )
            {   int y1Atm = gyBot - (int)(((0.0 - logPMin) / (logPMax - logPMin)) * gH);
                int xx;
                for( xx = gx0; xx < gx1; xx += 6 )
                    FillRectBuffer( xx, y1Atm, 3, 1, 0x00334155 );
                DrawBoldText( gx0 + 4, y1Atm - 4, "1 atm", 4 );
            }

            /* Tegn Sublimasjonskurve (TMinC -> TripleTempC) og Damptrykkurve (TripleTempC -> CritTempC) */
            for( s = 0; s < 80; s++ )
            {   double t1 = TMinC + (CritTempC - TMinC) * ((double)s / 80.0);
                double t2 = TMinC + (CritTempC - TMinC) * ((double)(s + 1) / 80.0);
                double p1 = fmax( PMinAtm, fmin(PMaxAtm, EvalVaporCurveAtm(t1)) );
                double p2 = fmax( PMinAtm, fmin(PMaxAtm, EvalVaporCurveAtm(t2)) );
                int x1 = gx0 + (int)(((t1 - TMinC) / (TMaxC - TMinC)) * gW);
                int y1 = gyBot - (int)(((log10(p1) - logPMin) / (logPMax - logPMin)) * gH);
                int x2 = gx0 + (int)(((t2 - TMinC) / (TMaxC - TMinC)) * gW);
                int y2 = gyBot - (int)(((log10(p2) - logPMin) / (logPMax - logPMin)) * gH);
                DrawPhaseLine( x1, y1, x2, y2, 3, 0x0038BDF8 );
            }

            /* Tegn Smeltekurve (fra Trippelpunkt opp til PMaxAtm) */
            {   double topMeltT = EvalMeltingTempC( PMaxAtm );
                int mxTop = gx0 + (int)(((topMeltT - TMinC) / (TMaxC - TMinC)) * gW);
                DrawPhaseLine( tx, ty, mxTop, gyTop + 4, 3, IsWaterAnomaly ? 0x00F43F5E : 0x0022C55E );
            }

            /* Tegn Superkritisk grense (stiplet fra Kritisk punkt) */
            {   int xx, yy;
                for( xx = cxPt; xx < gx1; xx += 5 ) FillRectBuffer( xx, cyPt, 3, 1, 0x00A855F7 );
                for( yy = gyTop; yy < cyPt; yy += 5 ) FillRectBuffer( cxPt, yy, 1, 3, 0x00A855F7 );
            }

            /* Fase-etiketter */
            DrawBoldText( gx0 + 18, gyTop + 36, "SOLID", 4 );
            DrawBoldText( (tx + cxPt) / 2 - 16, (ty + cyPt) / 2 - 12, "LIQUID", 4 );
            DrawBoldText( (tx + gx1) / 2 - 10, gyBot - 22, "GAS", 4 );
            if( cxPt < gx1 - 45 )
                DrawBoldText( cxPt + 6, gyTop + 20, "SUPERCRITICAL", 4 );

            /* Marker Trippelpunkt (cyan) og Kritisk punkt (lilla) */
            DrawPhaseSphere( tx, ty, 5, 0x0022D3EE );
            DrawBoldText( tx - 28, ty + 14, "Triple Pt", 4 );

            DrawPhaseSphere( cxPt, cyPt, 5, 0x00C084FC );
            DrawBoldText( cxPt - 28, cyPt - 10, "Critical Pt", 4 );

            /* Marker naavaerende (T, P) tilstand med pulserende gul prikk og glodering */
            {   double clT = fmax( TMinC, fmin(TMaxC, PhaseTempC) );
                double clP = fmax( PMinAtm, fmin(PMaxAtm, PhasePressAtm) );
                int curX = gx0 + (int)(((clT - TMinC) / (TMaxC - TMinC)) * gW);
                int curY = gyBot - (int)(((log10(clP) - logPMin) / (logPMax - logPMin)) * gH);
                int pulseR = 10 + (int)(4.0 * sin(PhaseTime * 4.5));
                DrawPhaseSphere( curX, curY, pulseR, 0x00854D0E );
                DrawPhaseSphere( curX, curY, 7, 0x00FACC15 );
            }

            /* Topptekst i fasediagram-boksen */
            {   char condBuf[96];
                SetFontSize( 11 );
                DrawBoldText( bx + 12, by + 18, TR(289 + state), 4 );
                SetFontSize( 10 );
                snprintf( condBuf, sizeof(condBuf), "T = %.2f C (%.2f K)   |   P = %.4g atm",
                          PhaseTempC, PhaseTempC + 273.15, PhasePressAtm );
                DrawBoldText( bx + 12, by + 36, condBuf, 4 );
            }
        }
    }

    /* 4. Topp- og bunntekst */
    SetFontSize( 11 );
    DrawBoldText( 16, topY + 14, TR(286), 4 );

    SetFontSize( 12 );
    DrawBoldText( 16, botY - 42, PhaseTitle, 4 );

    SetFontSize( 10 );
    DrawBoldText( 16, botY - 20, TR(293), 4 );
}

int HandlePhaseGraphClick( int mx, int my )
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int boxW = (int)(XRange * 0.46);
    int boxH = botY - topY - 110;
    int bx = XRange - boxW - 18;
    int by = topY + 22;
    int gx0 = bx + 52, gx1 = bx + boxW - 22;
    int gyTop = by + 54, gyBot = by + boxH - 36;
    double logPMin = log10( PMinAtm );
    double logPMax = log10( PMaxAtm );
    double fracX, fracY;

    if( mx < gx0 || mx > gx1 || my < gyTop || my > gyBot )
        return 0;

    fracX = (double)(mx - gx0) / (double)(gx1 - gx0);
    fracY = (double)(gyBot - my) / (double)(gyBot - gyTop);
    PhaseTempC = TMinC + fracX * (TMaxC - TMinC);
    PhasePressAtm = pow( 10.0, logPMin + fracY * (logPMax - logPMin) );
    PhaseAutoSweep = 0;
    return 1;
}
