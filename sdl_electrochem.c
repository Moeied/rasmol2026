#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "sdl_gui.h"

extern int OrbitalViewActive;
extern int EnzymeViewActive;
extern int ReactionViewActive;

int ElectroViewActive = 0;
double ElectroPhase = 0.0;
double ElectroZoom = 1.0;
double ElectroRotX = 0.22;
double ElectroRotY = 0.0;
int ElectroPaused = 0;

/* 1=Daniell Zn/Cu galvanisk celle, 2=Vannelektrolyse, 3=Litium-ion batteri */
static int ElectroMode = 1;
static char ElectroTitle[160] = "Galvanic Cell (Daniell): Zn(s) + Cu2+(aq) -> Zn2+(aq) + Cu(s) [E = +1.10 V]";


typedef struct {
    const char *metal;
    const char *ion;
    double e0;
    Pixel col;
} RedoxCouple;

static const RedoxCouple RedoxTable[] = {
    { "LI", "Li+",   -3.04, 0x00CC80FF },
    { "K",  "K+",    -2.93, 0x008F40D4 },
    { "NA", "Na+",   -2.71, 0x00AB5CF2 },
    { "MG", "Mg2+",  -2.37, 0x008AFF00 },
    { "AL", "Al3+",  -1.66, 0x00BFA6A6 },
    { "ZN", "Zn2+",  -0.76, 0x0094A3B8 },
    { "FE", "Fe2+",  -0.44, 0x00E06633 },
    { "NI", "Ni2+",  -0.26, 0x0050D050 },
    { "SN", "Sn2+",  -0.14, 0x00668080 },
    { "PB", "Pb2+",  -0.13, 0x00575961 },
    { "H2", "H+",     0.00, 0x00E2E8F0 },
    { "CU", "Cu2+",  +0.34, 0x00D97706 },
    { "AG", "Ag+",   +0.80, 0x00E2E8F0 },
    { "AU", "Au3+",  +1.50, 0x00FACC15 }
};
#define NUM_REDOX ((int)(sizeof(RedoxTable)/sizeof(RedoxTable[0])))

static char CustomAnodeMetal[16]   = "Zn";
static char CustomAnodeIon[16]     = "Zn2+";
static char CustomCathodeMetal[16] = "Cu";
static char CustomCathodeIon[16]   = "Cu2+";
static char CustomVoltStr[24]      = "1.10 V";
static Pixel CustomAnodeCol        = 0x0094A3B8;
static Pixel CustomCathodeCol      = 0x00D97706;

static int LookupRedox( const char *tok )
{
    char up[16];
    int i, j = 0;
    for( i = 0; tok[i] && j < 12; i++ )
        if( isalpha((unsigned char)tok[i]) )
            up[j++] = (char)toupper((unsigned char)tok[i]);
    up[j] = '\0';
    for( i = 0; i < NUM_REDOX; i++ )
        if( !strcmp(up, RedoxTable[i].metal) )
            return i;
    return -1;
}

int StartElectroSimulation( const char *arg )
{
    char clean[128] = "";
    int i, j = 0;
    if( arg )
    {   for( i = 0; arg[i] && j < 120; i++ )
            if( !isspace((unsigned char)arg[i]) )
                clean[j++] = (char)tolower((unsigned char)arg[i]);
    }
    clean[j] = '\0';

    if( strstr(clean, "elec") || strstr(clean, "water") || strstr(clean, "h2o") || !strcmp(clean, "2") )
    {   ElectroMode = 2;
        snprintf( ElectroTitle, sizeof(ElectroTitle), "Water Electrolysis: 2 H2O(l) -> 2 H2(g) + O2(g) [External Power > 1.23 V]" );
    } else if( strstr(clean, "li") || strstr(clean, "batt") || !strcmp(clean, "3") )
    {   ElectroMode = 3;
        snprintf( ElectroTitle, sizeof(ElectroTitle), "Lithium-Ion Battery (Discharge): LiC6 + CoO2 -> C6 + LiCoO2 [3.7 V]" );
    } else
    {   /* Sjekk om brukeren skrev inn to metaller (f.eks. "Mg | Mg2+ || Ag+ | Ag" eller "Fe Cu") */
        int m1 = -1, m2 = -1;
        const char *p = arg;
        while( p && *p )
        {   while( *p && !isalpha((unsigned char)*p) ) p++;
            if( !*p ) break;
            {   char tok[16] = {0};
                int k = 0, idx;
                while( isalpha((unsigned char)*p) && k < 12 )
                    tok[k++] = *p++;
                while( isdigit((unsigned char)*p) || *p == '+' || *p == '-' ) p++;
                idx = LookupRedox( tok );
                if( idx >= 0 )
                {   if( m1 < 0 ) m1 = idx;
                    else if( m2 < 0 && idx != m1 ) m2 = idx;
                }
            }
        }
        ElectroMode = 1;
        if( m1 >= 0 && m2 >= 0 )
        {   int an = (RedoxTable[m1].e0 < RedoxTable[m2].e0) ? m1 : m2;
            int ca = (RedoxTable[m1].e0 < RedoxTable[m2].e0) ? m2 : m1;
            double eCell = RedoxTable[ca].e0 - RedoxTable[an].e0;
            snprintf( CustomAnodeMetal, sizeof(CustomAnodeMetal), "%s", RedoxTable[an].metal );
            snprintf( CustomAnodeIon, sizeof(CustomAnodeIon), "%s", RedoxTable[an].ion );
            snprintf( CustomCathodeMetal, sizeof(CustomCathodeMetal), "%s", RedoxTable[ca].metal );
            snprintf( CustomCathodeIon, sizeof(CustomCathodeIon), "%s", RedoxTable[ca].ion );
            snprintf( CustomVoltStr, sizeof(CustomVoltStr), "%.2f V", eCell );
            CustomAnodeCol = RedoxTable[an].col;
            CustomCathodeCol = RedoxTable[ca].col;
            snprintf( ElectroTitle, sizeof(ElectroTitle), "Custom Galvanic Cell: %s(s) + %s(aq) -> %s(aq) + %s(s) [E = +%.2f V]",
                      CustomAnodeMetal, CustomCathodeIon, CustomAnodeIon, CustomCathodeMetal, eCell );
        } else
        {   strcpy( CustomAnodeMetal, "Zn" ); strcpy( CustomAnodeIon, "Zn2+" );
            strcpy( CustomCathodeMetal, "Cu" ); strcpy( CustomCathodeIon, "Cu2+" );
            strcpy( CustomVoltStr, "1.10 V" );
            CustomAnodeCol = 0x0094A3B8; CustomCathodeCol = 0x00D97706;
            snprintf( ElectroTitle, sizeof(ElectroTitle), "Galvanic Cell (Daniell): Zn(s) + Cu2+(aq) -> Zn2+(aq) + Cu(s) [+1.10 V]" );
        }
    }

    ElectroPhase = 0.0;
    ElectroZoom = 1.0;
    ElectroRotX = 0.20;
    ElectroRotY = 0.0;
    ElectroPaused = 0;
    OrbitalViewActive = 0;
    EnzymeViewActive = 0;
    ReactionViewActive = 0;
    NucleusViewActive = 0;
    AtomViewActive = 0;
    ElectroViewActive = 1;
    ActiveMenu = -1;

    snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(163), ElectroTitle );
    return 1;
}

void OpenElectroDialog(void)
{
    FILE *fp = NULL;
    char scriptPath[600];
    char choice[128] = "";
    char cmd[800];
    const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";

    GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
    snprintf( cmd, sizeof(cmd), "python \"%s\" --electro-builder --lang \"%s\"", scriptPath, lf );
#else
    snprintf( cmd, sizeof(cmd), "python3 \"%s\" --electro-builder --lang \"%s\"", scriptPath, lf );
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
    {   StartElectroSimulation( choice );
        TransferImage();
    }
}

static void ProjectElec3D( double x, double y, double z, int cx, int cy, double scale,
                           int *sx, int *sy, double *depth )
{
    double cy_rot = cos(ElectroRotY), sy_rot = sin(ElectroRotY);
    double cx_rot = cos(ElectroRotX), sx_rot = sin(ElectroRotX);
    double x1 = x * cy_rot + z * sy_rot;
    double z1 = -x * sy_rot + z * cy_rot;
    double y2 = y * cx_rot - z1 * sx_rot;
    double z2 = y * sx_rot + z1 * cx_rot;
    double persp = 700.0 / (700.0 + z2);

    *sx = cx + (int)(x1 * scale * persp);
    *sy = cy + (int)(y2 * scale * persp);
    *depth = z2;
}

static void DrawElecSphere( int cx, int cy, int rad, Pixel baseCol )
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

static void Draw3DSegment( double x1, double y1, double z1,
                           double x2, double y2, double z2,
                           int cx, int cy, double scale, Pixel col, int thick )
{
    int sx1, sy1, sx2, sy2, s;
    double d1, d2;
    ProjectElec3D( x1, y1, z1, cx, cy, scale, &sx1, &sy1, &d1 );
    ProjectElec3D( x2, y2, z2, cx, cy, scale, &sx2, &sy2, &d2 );
    for( s = 0; s <= 24; s++ )
    {   double f = (double)s / 24.0;
        int px = sx1 + (int)((sx2 - sx1) * f);
        int py = sy1 + (int)((sy2 - sy1) * f);
        FillRectBuffer( px - thick / 2, py - thick / 2, thick, thick, col );
    }
}

void DrawElectroSimulator(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int cx = XRange / 2;
    int cy = (topY + botY) / 2 + 12;
    double scale = (fmin(XRange, botY - topY) / 480.0) * ElectroZoom;
    int i, j, k;

    FillRectBuffer( 0, topY, XRange, botY - topY, 0x00070D19 );

    /* 1. Tegn to halvcelle-begre (venstre = Anode, hoyre = Katode) og elektrolytt-overflate */
    {   double cellX[2] = { -115.0, 115.0 };
        Pixel solCol[2];
        solCol[0] = (ElectroMode == 1) ? 0x001E293B : (ElectroMode == 2) ? 0x000C4A6E : 0x001E1B4B;
        solCol[1] = (ElectroMode == 1) ? 0x000C4A6E : (ElectroMode == 2) ? 0x000C4A6E : 0x001E1B4B;

        for( k = 0; k < 2; k++ )
        {   double bx = cellX[k];
            /* Glassvegger og bunn */
            Draw3DSegment( bx - 68, -25, 0, bx - 68, 105, 0, cx, cy, scale, 0x00475569, 3 );
            Draw3DSegment( bx + 68, -25, 0, bx + 68, 105, 0, cx, cy, scale, 0x00475569, 3 );
            Draw3DSegment( bx - 68, 105, 0, bx + 68, 105, 0, cx, cy, scale, 0x00475569, 3 );
            /* Vaeskeoverflate */
            Draw3DSegment( bx - 66, -5, 0, bx + 66, -5, 0, cx, cy, scale, solCol[k], 2 );
        }
    }

    /* 2. Tegn Saltbro (mode 1) eller semipermeabel membran (mode 2 & 3) mellom halvcella */
    if( ElectroMode == 1 )
    {   /* U-formet saltbro mellom -80 og +80 */
        Draw3DSegment( -80,  35, 0, -80, -48, 0, cx, cy, scale, 0x0064748B, 5 );
        Draw3DSegment( -80, -48, 0,  80, -48, 0, cx, cy, scale, 0x0064748B, 5 );
        Draw3DSegment(  80, -48, 0,  80,  35, 0, cx, cy, scale, 0x0064748B, 5 );
    } else
    {   /* Ione-gjennomtrengelig membran i midten */
        for( i = -20; i <= 95; i += 14 )
            Draw3DSegment( 0, (double)i, 0, 0, (double)(i + 7), 0, cx, cy, scale, 0x00475569, 3 );
    }

    /* 3. Tegn Anode (venstre, x=-130) og Katode (hoyre, x=+130) som 3D-atomgitter */
    {   Pixel anodeCol   = (ElectroMode == 1) ? CustomAnodeCol : (ElectroMode == 2) ? 0x0064748B : 0x00334155;
        Pixel cathodeCol = (ElectroMode == 1) ? CustomCathodeCol : (ElectroMode == 2) ? 0x0064748B : 0x004F46E5;
        int sx, sy; double d;

        for( i = 0; i < 6; i++ )
        {   for( j = -1; j <= 1; j++ )
            {   double py = -45.0 + i * 22.0;
                ProjectElec3D( -130.0 + j * 11.0, py, 0.0, cx, cy, scale, &sx, &sy, &d );
                DrawElecSphere( sx, sy, (int)(7.5 * scale), anodeCol );

                ProjectElec3D(  130.0 + j * 11.0, py, 0.0, cx, cy, scale, &sx, &sy, &d );
                DrawElecSphere( sx, sy, (int)(7.5 * scale), cathodeCol );
            }
        }

        /* Etiketter for Anode og Katode */
        SetFontSize( 11 );
        ProjectElec3D( -168.0, -72.0, 0.0, cx, cy, scale, &sx, &sy, &d );
        DrawBoldText( sx, sy, (ElectroMode == 2) ? "Anode (+)" : "Anode (-)", 4 );

        ProjectElec3D( 104.0, -72.0, 0.0, cx, cy, scale, &sx, &sy, &d );
        DrawBoldText( sx, sy, (ElectroMode == 2) ? "Cathode (-)" : "Cathode (+)", 4 );
    }

    /* 4. Tegn ytre ledning fra Anode (-130, -55) opp til (-130, -125) -> (+130, -125) -> (+130, -55) */
    Draw3DSegment( -130,  -55, 0, -130, -125, 0, cx, cy, scale, 0x00334155, 4 );
    Draw3DSegment( -130, -125, 0,  130, -125, 0, cx, cy, scale, 0x00334155, 4 );
    Draw3DSegment(  130, -125, 0,  130,  -55, 0, cx, cy, scale, 0x00334155, 4 );

    /* Voltmeter / Stromkilde midt pa ledningen (0, -125) */
    {   int vx, vy; double vd;
        const char *meterTxt = (ElectroMode == 1) ? CustomVoltStr : (ElectroMode == 2) ? "DC >1.23V" : "3.70 V";
        ProjectElec3D( 0, -125, 0, cx, cy, scale, &vx, &vy, &vd );
        DrawElecSphere( vx, vy, (int)(18.0 * scale), (ElectroMode == 2) ? 0x00DC2626 : 0x00EAB308 );
        SetFontSize( 10 );
        DrawBoldText( vx - 22, vy - 26, meterTxt, 4 );
    }

    /* 5. Animerte elektroner (e-) som vandrer gjennom ytre ledning fra Anode til Katode */
    for( i = 0; i < 10; i++ )
    {   double u = fmod( ElectroPhase * 0.22 + (double)i / 10.0, 1.0 );
        double ex, ey;
        int sx, sy; double ed;
        /* Total veilengde: opp (70) + bort (260) + ned (70) = 400 */
        double dist = u * 400.0;
        if( dist < 70.0 )
        {   ex = -130.0;
            ey = -55.0 - dist;
        } else if( dist < 330.0 )
        {   ex = -130.0 + (dist - 70.0);
            ey = -125.0;
        } else
        {   ex = 130.0;
            ey = -125.0 + (dist - 330.0);
        }
        ProjectElec3D( ex, ey, 0.0, cx, cy, scale, &sx, &sy, &ed );
        DrawElecSphere( sx, sy, (int)(5.0 * scale), 0x00FACC15 );
    }

    /* 6. Animerte ioner og gassbobler i losningen */
    if( ElectroMode == 1 )
    {   /* Daniell-celle: Zn2+ forlater anoden ut i losning, Cu2+ vandrer til katoden og reduseres */
        for( i = 0; i < 4; i++ )
        {   double u = fmod( ElectroPhase * 0.25 + i * 0.25, 1.0 );
            int sx, sy; double d;
            /* Zn2+ (oksidasjon ved anode) */
            ProjectElec3D( -116.0 + u * 44.0, 15.0 + i * 18.0, sin(u * 3.14) * 14.0, cx, cy, scale, &sx, &sy, &d );
            DrawElecSphere( sx, sy, (int)(6.5 * scale), 0x0038BDF8 );
            if( i == 0 ) { SetFontSize( 9 ); DrawBoldText( sx - 10, sy - 14, CustomAnodeIon, 4 ); }

            /* Cu2+ (reduksjon ved katode) */
            ProjectElec3D( 72.0 + u * 46.0, 15.0 + i * 18.0, -sin(u * 3.14) * 14.0, cx, cy, scale, &sx, &sy, &d );
            DrawElecSphere( sx, sy, (int)(6.5 * scale), 0x002563EB );
            if( i == 0 ) { SetFontSize( 9 ); DrawBoldText( sx - 10, sy - 14, CustomCathodeIon, 4 ); }
        }
        /* Saltbro-ioner: Anioner (SO4^2-) mot venstre, Kationer (K+) mot hoyre */
        for( i = 0; i < 3; i++ )
        {   double u = fmod( ElectroPhase * 0.20 + i * 0.33, 1.0 );
            int sx, sy; double d;
            ProjectElec3D( 70.0 - u * 140.0, -48.0, 0.0, cx, cy, scale, &sx, &sy, &d );
            DrawElecSphere( sx, sy, (int)(5.0 * scale), 0x00F43F5E );
            ProjectElec3D( -70.0 + u * 140.0, -48.0, 0.0, cx, cy, scale, &sx, &sy, &d );
            DrawElecSphere( sx, sy, (int)(5.0 * scale), 0x0038BDF8 );
        }
    } else if( ElectroMode == 2 )
    {   /* Vannelektrolyse: O2-bobler stiger fra anode (+), 2x H2-bobler stiger fra katode (-) */
        for( i = 0; i < 4; i++ )
        {   double u = fmod( ElectroPhase * 0.32 + i * 0.25, 1.0 );
            int sx, sy; double d;
            ProjectElec3D( -112.0 + sin(u * 6.0) * 6.0, 75.0 - u * 90.0, 0.0, cx, cy, scale, &sx, &sy, &d );
            DrawElecSphere( sx, sy, (int)(6.0 * scale), 0x00EF4444 );
            if( i == 0 ) { SetFontSize( 9 ); DrawBoldText( sx + 8, sy - 4, "O2(g)", 4 ); }
        }
        for( i = 0; i < 8; i++ )
        {   double u = fmod( ElectroPhase * 0.38 + i * 0.125, 1.0 );
            int sx, sy; double d;
            ProjectElec3D( 112.0 + cos(u * 6.0) * 7.0, 75.0 - u * 90.0, 0.0, cx, cy, scale, &sx, &sy, &d );
            DrawElecSphere( sx, sy, (int)(5.0 * scale), 0x00E2E8F0 );
            if( i == 0 ) { SetFontSize( 9 ); DrawBoldText( sx - 36, sy - 4, "H2(g)", 4 ); }
        }
    } else
    {   /* Litium-ion batteri: Li+-ioner vandrer fra anode til katode gjennom elektrolytten */
        for( i = 0; i < 6; i++ )
        {   double u = fmod( ElectroPhase * 0.24 + (double)i / 6.0, 1.0 );
            int sx, sy; double d;
            ProjectElec3D( -110.0 + u * 220.0, 10.0 + (i % 3) * 28.0, sin(u * 4.0) * 12.0, cx, cy, scale, &sx, &sy, &d );
            DrawElecSphere( sx, sy, (int)(6.0 * scale), 0x0038BDF8 );
            if( i == 0 ) { SetFontSize( 9 ); DrawBoldText( sx - 8, sy - 14, "Li+", 4 ); }
        }
    }

    /* 7. Toppbanner med halvreaksjoner */
    SetFontSize( 11 );
    DrawBoldText( 16, topY + 14, TR(166), 4 );
    DrawBoldText( XRange - 250, topY + 14, TR(167), 4 );

    /* 8. Cellenavn nederst til venstre */
    SetFontSize( 12 );
    DrawBoldText( 16, botY - 42, ElectroTitle, 4 );

    SetFontSize( 10 );
    DrawBoldText( 16, botY - 20, TR(112), 4 );

    /* 9. Fargeforklaring nederst til hoyre */
    {   int boxW = 245;
        int boxH = 92;
        int bx = XRange - boxW - 14;
        int by = botY - boxH - 12;
        Pixel cols[4] = { 0x00FACC15, 0x0038BDF8, 0x00F43F5E, 0x00E2E8F0 };
        int trIdx[4]  = { 168, 169, 170, 171 };

        if( bx > 240 )
        {   FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

            SetFontSize( 10 );
            for( k = 0; k < 4; k++ )
            {   int iy = by + 13 + k * 20;
                DrawElecSphere( bx + 14, iy, 5, cols[k] );
                DrawBoldText( bx + 26, iy - 5, TR(trIdx[k]), 4 );
            }
        }
    }
}
