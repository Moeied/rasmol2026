#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "sdl_gui.h"

extern int ElectroViewActive;
extern int OrbitalViewActive;
extern int EnzymeViewActive;
extern int ReactionViewActive;

int CrystalViewActive = 0;
double CrystalPhase = 0.0;
double CrystalZoom = 1.0;
double CrystalRotX = 0.34;
double CrystalRotY = 0.48;
int CrystalPaused = 0;

/* 1=NaCl (ionegitter), 2=Diamant (tetraedrisk C), 3=Grafitt (sekskantlag + pi-e-), 4=Is (H2O H-nettverk) */
static int CrystalMode = 1;
static char CrystalTitle[160] = "Ionic Crystal Lattice: Sodium Chloride (NaCl, FCC 6:6 Coordination)";

#define MAX_CRYS_NODES 180
#define MAX_CRYS_BONDS 360

typedef struct {
    double x, y, z;
    Pixel col;
    int radius;
    int kind; /* 1=Kation/C, 2=Anion/O, 3=H/Elektron */
} CryNode;

typedef struct {
    int a, b;
    Pixel col;
    int dashed;
} CryBond;

static CryNode CNodes[MAX_CRYS_NODES];
static int NumCNodes = 0;
static CryBond CBonds[MAX_CRYS_BONDS];
static int NumCBonds = 0;
static double BoxHalf = 96.0;

static char CustomCatSym[12] = "Na+";
static char CustomAnSym[12]  = "Cl-";
static Pixel CustomCatCol    = 0x0038BDF8;
static Pixel CustomAnCol     = 0x0022C55E;
static int CustomCatRad      = 8;
static int CustomAnRad       = 13;


static int AddCryNode( double x, double y, double z, Pixel col, int rad, int kind )
{
    if( NumCNodes >= MAX_CRYS_NODES ) return -1;
    CNodes[NumCNodes].x = x;
    CNodes[NumCNodes].y = y;
    CNodes[NumCNodes].z = z;
    CNodes[NumCNodes].col = col;
    CNodes[NumCNodes].radius = rad;
    CNodes[NumCNodes].kind = kind;
    return NumCNodes++;
}

static void AddCryBond( int a, int b, Pixel col, int dashed )
{
    if( a < 0 || b < 0 || a == b || NumCBonds >= MAX_CRYS_BONDS ) return;
    CBonds[NumCBonds].a = a;
    CBonds[NumCBonds].b = b;
    CBonds[NumCBonds].col = col;
    CBonds[NumCBonds].dashed = dashed;
    NumCBonds++;
}

static void BuildCrystalLattice( int mode )
{
    int ix, iy, iz, i, j, layer, k;
    NumCNodes = 0;
    NumCBonds = 0;

    if( mode == 2 )
    {   /* Diamant: Tetraedrisk sp3-karbonnettverk (enhetscelle + indre tetraeder-atomer) */
        double sp = 56.0;
        BoxHalf = sp * 1.5;
        /* 3x3x3 kubisk grunngitter + tetraedriske mellomposisjoner */
        for( ix = -1; ix <= 1; ix++ )
            for( iy = -1; iy <= 1; iy++ )
                for( iz = -1; iz <= 1; iz++ )
                    if( ((ix + iy + iz) & 1) == 0 )
                        AddCryNode( ix * sp, iy * sp, iz * sp, CustomCatCol, 9, 1 );

        int baseN = NumCNodes;
        for( ix = -1; ix <= 0; ix++ )
            for( iy = -1; iy <= 0; iy++ )
                for( iz = -1; iz <= 0; iz++ )
                {   double cx = (ix + 0.5) * sp;
                    double cy = (iy + 0.5) * sp;
                    double cz = (iz + 0.5) * sp;
                    int mid = AddCryNode( cx, cy, cz, CustomAnCol, 9, 1 );
                    for( i = 0; i < baseN; i++ )
                    {   double dx = CNodes[i].x - cx;
                        double dy = CNodes[i].y - cy;
                        double dz = CNodes[i].z - cz;
                        double d = sqrt( dx*dx + dy*dy + dz*dz );
                        if( d < sp * 0.95 )
                            AddCryBond( mid, i, 0x00E2E8F0, 0 );
                    }
                }
    } else if( mode == 3 )
    {   /* Grafitt: 3 parallelle sekskantlag av sp2-karbon + svake van der Waals-linjer mellom lag */
        double layerY[3] = { -72.0, 0.0, 72.0 };
        double rRing = 48.0;
        int ringIdx[3][6];
        BoxHalf = 92.0;

        for( layer = 0; layer < 3; layer++ )
        {   double ly = layerY[layer];
            double shiftX = (layer == 1) ? 24.0 : 0.0;
            int centerId = AddCryNode( shiftX, ly, 0.0, 0x0038BDF8, 8, 1 );

            for( k = 0; k < 6; k++ )
            {   double a = (6.2831853 * k) / 6.0;
                double px = shiftX + cos(a) * rRing;
                double pz = sin(a) * rRing;
                ringIdx[layer][k] = AddCryNode( px, ly, pz, 0x0038BDF8, 8, 1 );
                /* Ytre benzen-naboer for utvidet flakfolelse */
                double ox = shiftX + cos(a) * (rRing * 1.85);
                double oz = sin(a) * (rRing * 1.85);
                int outId = AddCryNode( ox, ly, oz, 0x000284C7, 7, 1 );
                AddCryBond( ringIdx[layer][k], outId, 0x00CBD5E1, 0 );
            }
            for( k = 0; k < 6; k++ )
            {   AddCryBond( ringIdx[layer][k], ringIdx[layer][(k + 1) % 6], 0x00F8FAFC, 0 );
                if( k % 2 == 0 )
                    AddCryBond( centerId, ringIdx[layer][k], 0x00CBD5E1, 0 );
            }
        }
        /* Svake van der Waals-interaksjoner mellom lagene */
        for( layer = 0; layer < 2; layer++ )
            for( k = 0; k < 6; k += 2 )
                AddCryBond( ringIdx[layer][k], ringIdx[layer + 1][k], 0x00A855F7, 1 );
    } else if( mode == 4 )
    {   /* Is Ih: Sekskantet hydrogenbundet H2O-nettverk med apne hulrom */
        double layerY[2] = { -46.0, 46.0 };
        double rHex = 68.0;
        int oIds[2][6];
        BoxHalf = 95.0;

        for( layer = 0; layer < 2; layer++ )
        {   double ly = layerY[layer];
            for( k = 0; k < 6; k++ )
            {   double a = (6.2831853 * k) / 6.0;
                double puck = ((k % 2 == 0) ? -10.0 : 10.0);
                double ox = cos(a) * rHex;
                double oy = ly + puck;
                double oz = sin(a) * rHex;
                int oid = AddCryNode( ox, oy, oz, 0x00EF4444, 10, 2 );
                oIds[layer][k] = oid;

                /* To kovalent bundne H-atomer pa hvert O-atom */
                double nextA = (6.2831853 * ((k + 1) % 6)) / 6.0;
                double hx1 = ox + (cos(nextA) * rHex - ox) * 0.34;
                double hy1 = oy + ((ly - puck) - oy) * 0.34;
                double hz1 = oz + (sin(nextA) * rHex - oz) * 0.34;
                int h1 = AddCryNode( hx1, hy1, hz1, 0x00F8FAFC, 5, 3 );
                AddCryBond( oid, h1, 0x00F8FAFC, 0 );

                double hx2 = ox + cos(a) * 16.0;
                double hy2 = oy + ((layer == 0) ? 18.0 : -18.0);
                double hz2 = oz + sin(a) * 16.0;
                int h2 = AddCryNode( hx2, hy2, hz2, 0x00F8FAFC, 5, 3 );
                AddCryBond( oid, h2, 0x00F8FAFC, 0 );
            }
            for( k = 0; k < 6; k++ )
                AddCryBond( oIds[layer][k], oIds[layer][(k + 1) % 6], 0x0038BDF8, 1 );
        }
        /* Hydrogenbindinger mellom de to islagene */
        for( k = 0; k < 6; k++ )
            AddCryBond( oIds[0][k], oIds[1][k], 0x0038BDF8, 1 );
    } else
    {   /* NaCl: 3x3x3 alternerende Na+ (liten bla) og Cl- (stor gronn) ionegitter */
        double sp = 62.0;
        BoxHalf = sp;
        for( ix = -1; ix <= 1; ix++ )
        {   for( iy = -1; iy <= 1; iy++ )
            {   for( iz = -1; iz <= 1; iz++ )
                {   int isCl = ((ix + iy + iz) & 1) != 0;
                    AddCryNode( ix * sp, iy * sp, iz * sp,
                                isCl ? CustomAnCol : CustomCatCol,
                                isCl ? CustomAnRad : CustomCatRad,
                                isCl ? 2 : 1 );
                }
            }
        }
        for( i = 0; i < NumCNodes; i++ )
        {   for( j = i + 1; j < NumCNodes; j++ )
            {   double dx = CNodes[i].x - CNodes[j].x;
                double dy = CNodes[i].y - CNodes[j].y;
                double dz = CNodes[i].z - CNodes[j].z;
                double d = sqrt( dx*dx + dy*dy + dz*dz );
                if( d < sp * 1.05 )
                    AddCryBond( i, j, 0x0094A3B8, 0 );
            }
        }
    }
}

int StartCrystalSimulation( const char *arg )
{
    char clean[128] = "";
    int i, j = 0;
    if( arg )
    {   for( i = 0; arg[i] && j < 120; i++ )
            if( !isspace((unsigned char)arg[i]) )
                clean[j++] = (char)tolower((unsigned char)arg[i]);
    }
    clean[j] = '\0';

    if( strstr(clean, "diam") || !strcmp(clean, "2") )
    {   CrystalMode = 2;
        snprintf( CrystalTitle, sizeof(CrystalTitle), "Covalent Network: Diamond (sp3 Tetrahedral Carbon, 109.5 deg)" );
    } else if( strstr(clean, "graf") || strstr(clean, "graph") || !strcmp(clean, "3") )
    {   CrystalMode = 3;
        snprintf( CrystalTitle, sizeof(CrystalTitle), "Layered Crystal: Graphite (sp2 Hexagonal Sheets + Delocalized Pi e-)" );
    } else if( strstr(clean, "ice") || !strcmp(clean, "is") || strstr(clean, "h2o") || !strcmp(clean, "4") )
    {   CrystalMode = 4;
        snprintf( CrystalTitle, sizeof(CrystalTitle), "Molecular Crystal: Hexagonal Ice Ih (Open H-Bonded H2O Lattice)" );
    } else
    {   CrystalMode = 1;
        CustomCatCol = 0x0038BDF8; CustomAnCol = 0x0022C55E;
        CustomCatRad = 8; CustomAnRad = 13;
        if( strstr(clean, "kbr") )
        {   strcpy( CustomCatSym, "K+" ); strcpy( CustomAnSym, "Br-" );
            CustomCatCol = 0x00A855F7; CustomAnCol = 0x00B91C1C; CustomCatRad = 10; CustomAnRad = 14;
            snprintf( CrystalTitle, sizeof(CrystalTitle), "Ionic Crystal Lattice: Potassium Bromide (KBr, FCC 6:6)" );
        } else if( strstr(clean, "mgo") )
        {   strcpy( CustomCatSym, "Mg2+" ); strcpy( CustomAnSym, "O2-" );
            CustomCatCol = 0x0022C55E; CustomAnCol = 0x00EF4444; CustomCatRad = 7; CustomAnRad = 11;
            snprintf( CrystalTitle, sizeof(CrystalTitle), "Ionic Crystal Lattice: Magnesium Oxide (MgO, FCC 6:6)" );
        } else if( strstr(clean, "lif") || strstr(clean, "naf") || strstr(clean, "kf") )
        {   strcpy( CustomCatSym, "M+" ); strcpy( CustomAnSym, "F-" );
            CustomCatCol = 0x008B5CF6; CustomAnCol = 0x0084CC16; CustomCatRad = 7; CustomAnRad = 10;
            snprintf( CrystalTitle, sizeof(CrystalTitle), "Ionic Crystal Lattice: Alkali Fluoride (%s, FCC 6:6)", arg );
        } else if( strstr(clean, "si") || strstr(clean, "ge") )
        {   CrystalMode = 2;
            CustomCatCol = 0x00F59E0B; CustomAnCol = 0x00D97706;
            snprintf( CrystalTitle, sizeof(CrystalTitle), "Covalent Network: %s (sp3 Tetrahedral Semiconductor)", strstr(clean, "si") ? "Silicon (Si)" : "Germanium (Ge)" );
        } else if( arg && arg[0] && strcasecmp(clean, "nacl") && strcmp(clean, "1") )
        {   snprintf( CustomCatSym, sizeof(CustomCatSym), "Cat+" );
            snprintf( CustomAnSym, sizeof(CustomAnSym), "An-" );
            CustomCatCol = 0x0060A5FA; CustomAnCol = 0x00F472B6;
            snprintf( CrystalTitle, sizeof(CrystalTitle), "Custom Crystal Lattice: %s (3D Unit Cell)", arg );
        } else
        {   strcpy( CustomCatSym, "Na+" ); strcpy( CustomAnSym, "Cl-" );
            snprintf( CrystalTitle, sizeof(CrystalTitle), "Ionic Crystal Lattice: Sodium Chloride (NaCl, FCC 6:6 Coordination)" );
        }
    }

    BuildCrystalLattice( CrystalMode );
    CrystalPhase = 0.0;
    CrystalZoom = 1.0;
    CrystalRotX = 0.34;
    CrystalRotY = 0.48;
    CrystalPaused = 0;
    ElectroViewActive = 0;
    OrbitalViewActive = 0;
    EnzymeViewActive = 0;
    ReactionViewActive = 0;
    NucleusViewActive = 0;
    AtomViewActive = 0;
    CrystalViewActive = 1;
    ActiveMenu = -1;

    snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(174), CrystalTitle );
    return 1;
}

void OpenCrystalDialog(void)
{
    FILE *fp = NULL;
    char scriptPath[600];
    char choice[128] = "";
    char cmd[800];
    const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";

    GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
    snprintf( cmd, sizeof(cmd), "python \"%s\" --crystal-builder --lang \"%s\"", scriptPath, lf );
#else
    snprintf( cmd, sizeof(cmd), "python3 \"%s\" --crystal-builder --lang \"%s\"", scriptPath, lf );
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
    {   StartCrystalSimulation( choice );
        TransferImage();
    }
}

static void ProjectCry3D( double x, double y, double z, int cx, int cy, double scale,
                          int *sx, int *sy, double *depth )
{
    double cy_rot = cos(CrystalRotY), sy_rot = sin(CrystalRotY);
    double cx_rot = cos(CrystalRotX), sx_rot = sin(CrystalRotX);
    double x1 = x * cy_rot + z * sy_rot;
    double z1 = -x * sy_rot + z * cy_rot;
    double y2 = y * cx_rot - z1 * sx_rot;
    double z2 = y * sx_rot + z1 * cx_rot;
    double persp = 720.0 / (720.0 + z2);

    *sx = cx + (int)(x1 * scale * persp);
    *sy = cy + (int)(y2 * scale * persp);
    *depth = z2;
}

static void DrawCrySphere( int cx, int cy, int rad, Pixel baseCol )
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

static void DrawCrySegment( double x1, double y1, double z1,
                            double x2, double y2, double z2,
                            int cx, int cy, double scale, Pixel col, int dashed )
{
    int sx1, sy1, sx2, sy2, s;
    double d1, d2;
    ProjectCry3D( x1, y1, z1, cx, cy, scale, &sx1, &sy1, &d1 );
    ProjectCry3D( x2, y2, z2, cx, cy, scale, &sx2, &sy2, &d2 );
    for( s = 0; s <= 22; s++ )
    {   double f = (double)s / 22.0;
        int px, py;
        if( dashed && (s % 4) >= 2 ) continue;
        px = sx1 + (int)((sx2 - sx1) * f);
        py = sy1 + (int)((sy2 - sy1) * f);
        FillRectBuffer( px - 1, py - 1, 2, 2, col );
    }
}

void DrawCrystalSimulator(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int cx = XRange / 2;
    int cy = (topY + botY) / 2 + 6;
    double scale = (fmin(XRange, botY - topY) / 420.0) * CrystalZoom;
    int i, k;

    FillRectBuffer( 0, topY, XRange, botY - topY, 0x00070D19 );

    /* 1. Tegn enhetscelleramme (Unit Cell wireframe) */
    {   double b = BoxHalf;
        double c[8][3] = {
            {-b,-b,-b}, { b,-b,-b}, { b, b,-b}, {-b, b,-b},
            {-b,-b, b}, { b,-b, b}, { b, b, b}, {-b, b, b}
        };
        int e[12][2] = {
            {0,1},{1,2},{2,3},{3,0},
            {4,5},{5,6},{6,7},{7,4},
            {0,4},{1,5},{2,6},{3,7}
        };
        for( i = 0; i < 12; i++ )
        {   int u = e[i][0], v = e[i][1];
            DrawCrySegment( c[u][0], c[u][1], c[u][2], c[v][0], c[v][1], c[v][2],
                            cx, cy, scale, 0x00D97706, 1 );
        }
    }

    /* 2. Tegn gitterbindinger og hydrogenbindinger */
    for( i = 0; i < NumCBonds; i++ )
    {   int a = CBonds[i].a, b = CBonds[i].b;
        DrawCrySegment( CNodes[a].x, CNodes[a].y, CNodes[a].z,
                        CNodes[b].x, CNodes[b].y, CNodes[b].z,
                        cx, cy, scale, CBonds[i].col, CBonds[i].dashed );
    }

    /* 3. Tegn atomene/ionene med svak termisk gittervibrasjon */
    for( i = 0; i < NumCNodes; i++ )
    {   double vib = sin( CrystalPhase * 2.5 + i * 0.9 ) * 1.4;
        int sx, sy, rad;
        double depth;
        ProjectCry3D( CNodes[i].x + vib, CNodes[i].y - vib * 0.7, CNodes[i].z,
                      cx, cy, scale, &sx, &sy, &depth );
        rad = (int)(CNodes[i].radius * scale * (720.0 / (720.0 + depth)));
        DrawCrySphere( sx, sy, rad, CNodes[i].col );
    }

    /* 4. I grafitt-modus (mode 3): tegn delokaliserte pi-elektroner som beveger seg langs karbonlagene */
    if( CrystalMode == 3 )
    {   double layerY[3] = { -72.0, 0.0, 72.0 };
        for( i = 0; i < 3; i++ )
        {   for( k = 0; k < 4; k++ )
            {   double a = CrystalPhase * 2.2 + i * 1.1 + k * 1.570796;
                double ex = cos(a) * 56.0;
                double ez = sin(a) * 56.0;
                int sx, sy; double d;
                ProjectCry3D( ex, layerY[i] - 9.0, ez, cx, cy, scale, &sx, &sy, &d );
                DrawCrySphere( sx, sy, (int)(4.5 * scale), 0x00FACC15 );
            }
        }
    }

    /* 5. Krystallnavn nederst til venstre */
    SetFontSize( 12 );
    DrawBoldText( 16, botY - 42, CrystalTitle, 4 );

    SetFontSize( 10 );
    DrawBoldText( 16, botY - 20, TR(112), 4 );

    /* 6. Fargeforklaring nederst til hoyre */
    {   int boxW = 240;
        int boxH = 108;
        int bx = XRange - boxW - 14;
        int by = botY - boxH - 12;
        Pixel cols[5] = { 0x0038BDF8, 0x0022C55E, 0x00E2E8F0, 0x00A855F7, 0x00FACC15 };
        int trIdx[5]  = { 177, 178, 179, 180, 181 };

        if( bx > 240 )
        {   FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

            SetFontSize( 10 );
            for( k = 0; k < 5; k++ )
            {   int iy = by + 13 + k * 19;
                DrawCrySphere( bx + 14, iy, 5, cols[k] );
                DrawBoldText( bx + 26, iy - 5, TR(trIdx[k]), 4 );
            }
        }
    }
}
