#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "sdl_gui.h"

int AtomViewActive = 0;
int AtomViewElem = 0;
int64_t AtomViewSerNo = 0;
char AtomViewName[16] = "";
char AtomViewRes[16] = "";
int64_t AtomViewResNo = 0;
char AtomViewChain = ' ';
double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
double AtomPhase = 0.0;
double AtomZoom = 1.0;
double AtomRotX = 0.0;
double AtomRotY = 0.0;
int NucleusViewActive = 0;
double NucZoom = 1.0;
double NucRotX = 0.0;
double NucRotY = 0.0;
int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;

typedef struct {
    const char *sym;
    const char *name;
    int neutrons;
    const char *mass;
    const char *config;
    Pixel color;
} ElemInfo;

static const ElemInfo ElemTable[] = {
    { "?",   "Ukjent",         0,   "0.00",   "-",                        0x00AAAAAA },
    { "H",   "Hydrogen",       0,   "1.008",  "1s1",                      0x00E2E8F0 },
    { "He",  "Helium",         2,   "4.003",  "1s2",                      0x00D9FFFF },
    { "Li",  "Litium",         4,   "6.94",   "[He] 2s1",                 0x00CC80FF },
    { "Be",  "Beryllium",      5,   "9.012",  "[He] 2s2",                 0x00C2FF00 },
    { "B",   "Bor",            6,   "10.81",  "[He] 2s2 2p1",             0x00FFB5B5 },
    { "C",   "Karbon",         6,   "12.011", "[He] 2s2 2p2",             0x0094A3B8 },
    { "N",   "Nitrogen",       7,   "14.007", "[He] 2s2 2p3",             0x003B82F6 },
    { "O",   "Oksygen",        8,   "15.999", "[He] 2s2 2p4",             0x00EF4444 },
    { "F",   "Fluor",          10,  "18.998", "[He] 2s2 2p5",             0x0090E050 },
    { "Ne",  "Neon",           10,  "20.180", "[He] 2s2 2p6",             0x00B3E3F5 },
    { "Na",  "Natrium",        12,  "22.990", "[Ne] 3s1",                 0x00AB5CF2 },
    { "Mg",  "Magnesium",      12,  "24.305", "[Ne] 3s2",                 0x008AFF00 },
    { "Al",  "Aluminium",      14,  "26.982", "[Ne] 3s2 3p1",             0x00BFA6A6 },
    { "Si",  "Silisium",       14,  "28.085", "[Ne] 3s2 3p2",             0x00F0C8A0 },
    { "P",   "Fosfor",         16,  "30.974", "[Ne] 3s2 3p3",             0x00FF8000 },
    { "S",   "Svovel",         16,  "32.06",  "[Ne] 3s2 3p4",             0x00FACC15 },
    { "Cl",  "Klor",           18,  "35.45",  "[Ne] 3s2 3p5",             0x0022C55E },
    { "Ar",  "Argon",          22,  "39.948", "[Ne] 3s2 3p6",             0x0080D1E3 },
    { "K",   "Kalium",         20,  "39.098", "[Ar] 4s1",                 0x008F40D4 },
    { "Ca",  "Kalsium",        20,  "40.078", "[Ar] 4s2",                 0x003DFF00 },
    { "Sc",  "Scandium",       24,  "44.956", "[Ar] 3d1 4s2",             0x00E6E6E6 },
    { "Ti",  "Titan",          26,  "47.867", "[Ar] 3d2 4s2",             0x00BFC2C7 },
    { "V",   "Vanadium",       28,  "50.942", "[Ar] 3d3 4s2",             0x00A6A6AB },
    { "Cr",  "Krom",           28,  "51.996", "[Ar] 3d5 4s1",             0x008A99C7 },
    { "Mn",  "Mangan",         30,  "54.938", "[Ar] 3d5 4s2",             0x009C7AC7 },
    { "Fe",  "Jern",           30,  "55.845", "[Ar] 3d6 4s2",             0x00E06633 },
    { "Co",  "Kobolt",         32,  "58.933", "[Ar] 3d7 4s2",             0x00F090A0 },
    { "Ni",  "Nikkel",         31,  "58.693", "[Ar] 3d8 4s2",             0x0050D050 },
    { "Cu",  "Kobber",         35,  "63.546", "[Ar] 3d10 4s1",            0x00C88033 },
    { "Zn",  "Sink",           35,  "65.38",  "[Ar] 3d10 4s2",            0x007D80B0 },
    { "Ga",  "Gallium",        39,  "69.723", "[Ar] 3d10 4s2 4p1",        0x00C28F8F },
    { "Ge",  "Germanium",      41,  "72.630", "[Ar] 3d10 4s2 4p2",        0x00668F8F },
    { "As",  "Arsen",          42,  "74.922", "[Ar] 3d10 4s2 4p3",        0x00BD80E3 },
    { "Se",  "Selen",          45,  "78.971", "[Ar] 3d10 4s2 4p4",        0x00FFA100 },
    { "Br",  "Brom",           45,  "79.904", "[Ar] 3d10 4s2 4p5",        0x00A62929 },
    { "Kr",  "Krypton",        48,  "83.798", "[Ar] 3d10 4s2 4p6",        0x005CB8D1 },
    { "Rb",  "Rubidium",       48,  "85.468", "[Kr] 5s1",                 0x00702EB0 },
    { "Sr",  "Strontium",      50,  "87.62",  "[Kr] 5s2",                 0x0000FF00 },
    { "Y",   "Yttrium",        50,  "88.906", "[Kr] 4d1 5s2",             0x0094FFFF },
    { "Zr",  "Zirkonium",      51,  "91.224", "[Kr] 4d2 5s2",             0x0094E0E0 },
    { "Nb",  "Niob",           52,  "92.906", "[Kr] 4d4 5s1",             0x0073C2C9 },
    { "Mo",  "Molybden",       54,  "95.95",  "[Kr] 4d5 5s1",             0x0054B5B5 },
    { "Tc",  "Technetium",     55,  "[98]",   "[Kr] 4d5 5s2",             0x003B9E9E },
    { "Ru",  "Ruthenium",      57,  "101.07", "[Kr] 4d7 5s1",             0x00248F8F },
    { "Rh",  "Rhodium",        58,  "102.91", "[Kr] 4d8 5s1",             0x000A7D8C },
    { "Pd",  "Palladium",      60,  "106.42", "[Kr] 4d10",                0x00006985 },
    { "Ag",  "Solv",           61,  "107.87", "[Kr] 4d10 5s1",            0x00C0C0C0 },
    { "Cd",  "Kadmium",        64,  "112.41", "[Kr] 4d10 5s2",            0x00FFD98F },
    { "In",  "Indium",         66,  "114.82", "[Kr] 4d10 5s2 5p1",        0x00A67573 },
    { "Sn",  "Tinn",           69,  "118.71", "[Kr] 4d10 5s2 5p2",        0x00668080 },
    { "Sb",  "Antimon",        71,  "121.76", "[Kr] 4d10 5s2 5p3",        0x009E63B5 },
    { "Te",  "Tellur",         76,  "127.60", "[Kr] 4d10 5s2 5p4",        0x00D47A00 },
    { "I",   "Jod",            74,  "126.90", "[Kr] 4d10 5s2 5p5",        0x00940094 },
    { "Xe",  "Xenon",          77,  "131.29", "[Kr] 4d10 5s2 5p6",        0x00429EB0 },
    { "Cs",  "Cesium",         78,  "132.91", "[Xe] 6s1",                 0x0057178F },
    { "Ba",  "Barium",         81,  "137.33", "[Xe] 6s2",                 0x0000C900 },
    { "La",  "Lantan",         82,  "138.91", "[Xe] 5d1 6s2",             0x0070D4FF },
    { "Ce",  "Cerium",         82,  "140.12", "[Xe] 4f1 5d1 6s2",         0x00FFFFC7 },
    { "Pr",  "Praseodym",      82,  "140.91", "[Xe] 4f3 6s2",             0x00D9FFC7 },
    { "Nd",  "Neodym",         84,  "144.24", "[Xe] 4f4 6s2",             0x00C7FFC7 },
    { "Pm",  "Promethium",     84,  "[145]",  "[Xe] 4f5 6s2",             0x00A3FFC7 },
    { "Sm",  "Samarium",       88,  "150.36", "[Xe] 4f6 6s2",             0x008FFFC7 },
    { "Eu",  "Europium",       89,  "151.96", "[Xe] 4f7 6s2",             0x0061FFC7 },
    { "Gd",  "Gadolinium",     93,  "157.25", "[Xe] 4f7 5d1 6s2",         0x0045FFC7 },
    { "Tb",  "Terbium",        94,  "158.93", "[Xe] 4f9 6s2",             0x0030FFC7 },
    { "Dy",  "Dysprosium",     97,  "162.50", "[Xe] 4f10 6s2",            0x001FFFC7 },
    { "Ho",  "Holmium",        98,  "164.93", "[Xe] 4f11 6s2",            0x0000FF9C },
    { "Er",  "Erbium",         99,  "167.26", "[Xe] 4f12 6s2",            0x0000E675 },
    { "Tm",  "Thulium",        100, "168.93", "[Xe] 4f13 6s2",            0x0000D452 },
    { "Yb",  "Ytterbium",      103, "173.05", "[Xe] 4f14 6s2",            0x0000BF38 },
    { "Lu",  "Lutetium",       104, "174.97", "[Xe] 4f14 5d1 6s2",        0x0000AB24 },
    { "Hf",  "Hafnium",        106, "178.49", "[Xe] 4f14 5d2 6s2",        0x004DC2FF },
    { "Ta",  "Tantal",         108, "180.95", "[Xe] 4f14 5d3 6s2",        0x004DA6FF },
    { "W",   "Wolfram",        110, "183.84", "[Xe] 4f14 5d4 6s2",        0x002194D6 },
    { "Re",  "Rhenium",        111, "186.21", "[Xe] 4f14 5d5 6s2",        0x00267DAB },
    { "Os",  "Osmium",         114, "190.23", "[Xe] 4f14 5d6 6s2",        0x00266696 },
    { "Ir",  "Iridium",        115, "192.22", "[Xe] 4f14 5d7 6s2",        0x00175487 },
    { "Pt",  "Platina",        117, "195.08", "[Xe] 4f14 5d9 6s1",        0x00D0D0E0 },
    { "Au",  "Gull",           118, "196.97", "[Xe] 4f14 5d10 6s1",       0x00FFD123 },
    { "Hg",  "Kvikksolv",      121, "200.59", "[Xe] 4f14 5d10 6s2",       0x00B8B8D0 },
    { "Tl",  "Thallium",       123, "204.38", "[Xe] 4f14 5d10 6s2 6p1",   0x00A6544D },
    { "Pb",  "Bly",            125, "207.2",  "[Xe] 4f14 5d10 6s2 6p2",   0x00575961 },
    { "Bi",  "Vismut",         126, "208.98", "[Xe] 4f14 5d10 6s2 6p3",   0x009E4FB5 },
    { "Po",  "Polonium",       125, "[209]",  "[Xe] 4f14 5d10 6s2 6p4",   0x00AB5C00 },
    { "At",  "Astat",          125, "[210]",  "[Xe] 4f14 5d10 6s2 6p5",   0x00754F45 },
    { "Rn",  "Radon",          136, "[222]",  "[Xe] 4f14 5d10 6s2 6p6",   0x00428296 },
    { "Fr",  "Francium",       136, "[223]",  "[Rn] 7s1",                 0x00420066 },
    { "Ra",  "Radium",         138, "[226]",  "[Rn] 7s2",                 0x00007D00 },
    { "Ac",  "Actinium",       138, "[227]",  "[Rn] 6d1 7s2",             0x0070ABFA },
    { "Th",  "Thorium",        142, "232.04", "[Rn] 6d2 7s2",             0x0000BAFF },
    { "Pa",  "Protactinium",   140, "231.04", "[Rn] 5f2 6d1 7s2",         0x0000A1FF },
    { "U",   "Uran",           146, "238.03", "[Rn] 5f3 6d1 7s2",         0x00008FFF },
    { "Np",  "Neptunium",      144, "[237]",  "[Rn] 5f4 6d1 7s2",         0x000080FF },
    { "Pu",  "Plutonium",      150, "[244]",  "[Rn] 5f6 7s2",             0x00006BFF },
    { "Am",  "Americium",      148, "[243]",  "[Rn] 5f7 7s2",             0x00545CF2 },
    { "Cm",  "Curium",         151, "[247]",  "[Rn] 5f7 6d1 7s2",         0x00785CE3 },
    { "Bk",  "Berkelium",      150, "[247]",  "[Rn] 5f9 7s2",             0x008A4FE3 },
    { "Cf",  "Californium",    153, "[251]",  "[Rn] 5f10 7s2",            0x00A136D4 },
    { "Es",  "Einsteinium",    153, "[252]",  "[Rn] 5f11 7s2",            0x00B31FD4 },
    { "Fm",  "Fermium",        157, "[257]",  "[Rn] 5f12 7s2",            0x00B31FBA },
    { "Md",  "Mendelevium",    157, "[258]",  "[Rn] 5f13 7s2",            0x00B30DA6 },
    { "No",  "Nobelium",       157, "[259]",  "[Rn] 5f14 7s2",            0x00BD0D87 },
    { "Lr",  "Lawrencium",     159, "[262]",  "[Rn] 5f14 7s2 7p1",        0x00C70066 },
    { "Rf",  "Rutherfordium",  163, "[267]",  "[Rn] 5f14 6d2 7s2",        0x00CC0059 },
    { "Db",  "Dubnium",        163, "[268]",  "[Rn] 5f14 6d3 7s2",        0x00D1004F },
    { "Sg",  "Seaborgium",     163, "[269]",  "[Rn] 5f14 6d4 7s2",        0x00D90045 },
    { "Bh",  "Bohrium",        163, "[270]",  "[Rn] 5f14 6d5 7s2",        0x00E00038 },
    { "Hs",  "Hassium",        169, "[277]",  "[Rn] 5f14 6d6 7s2",        0x00E6002E },
    { "Mt",  "Meitnerium",     169, "[278]",  "[Rn] 5f14 6d7 7s2",        0x00EB0026 },
    { "Ds",  "Darmstadtium",   171, "[281]",  "[Rn] 5f14 6d8 7s2",        0x00EE0020 },
    { "Rg",  "Roentgenium",    171, "[282]",  "[Rn] 5f14 6d9 7s2",        0x00F0001A },
    { "Cn",  "Copernicium",    173, "[285]",  "[Rn] 5f14 6d10 7s2",       0x00F20015 },
    { "Nh",  "Nihonium",       173, "[286]",  "[Rn] 5f14 6d10 7s2 7p1",   0x00F40012 },
    { "Fl",  "Flerovium",      175, "[289]",  "[Rn] 5f14 6d10 7s2 7p2",   0x00F60010 },
    { "Mc",  "Moscovium",      175, "[290]",  "[Rn] 5f14 6d10 7s2 7p3",   0x00F8000E },
    { "Lv",  "Livermorium",    177, "[293]",  "[Rn] 5f14 6d10 7s2 7p4",   0x00FA000C },
    { "Ts",  "Tenness",        177, "[294]",  "[Rn] 5f14 6d10 7s2 7p5",   0x00FC000A },
    { "Og",  "Oganesson",      176, "[294]",  "[Rn] 5f14 6d10 7s2 7p6",   0x00FE0008 }
};


typedef struct {
    double x, y, z;
    double r;
    Pixel col;
} Sphere3D;

static void PutPixelSafe( int x, int y, Pixel col )
{
    if( x >= 0 && x < XRange && y >= 0 && y < YRange )
        FBuffer[(Long)y * XRange + x] = col;
}

static void DrawSphere3D( int cx, int cy, int r, Pixel baseCol )
{
    int dy, dx;
    int br = (baseCol >> 16) & 0xFF;
    int bg = (baseCol >> 8)  & 0xFF;
    int bb =  baseCol        & 0xFF;
    double invR = (r > 0) ? (1.0 / r) : 1.0;

    if( r < 1 ) r = 1;
    for( dy = -r; dy <= r; dy++ )
    {   for( dx = -r; dx <= r; dx++ )
        {   int d2 = dx*dx + dy*dy;
            if( d2 <= r*r )
            {   double nx = dx * invR;
                double ny = dy * invR;
                double nz = sqrt( 1.0 - (nx*nx + ny*ny) );
                double diff = -0.45 * nx - 0.45 * ny + 0.77 * nz;
                double spec = (diff > 0.0) ? (pow(diff, 14.0) * 0.75) : 0.0;
                double shade;
                int rr, gg, bb2;
                if( diff < 0.0 ) diff = 0.0;
                shade = 0.22 + 0.78 * diff;
                rr = (int)(br * shade + 255.0 * spec);
                gg = (int)(bg * shade + 255.0 * spec);
                bb2 = (int)(bb * shade + 255.0 * spec);
                if( rr > 255 ) rr = 255;
                if( gg > 255 ) gg = 255;
                if( bb2 > 255 ) bb2 = 255;
                PutPixelSafe( cx + dx, cy + dy, ((Pixel)rr << 16) | ((Pixel)gg << 8) | (Pixel)bb2 );
            }
        }
    }
}

static void Rotate3D( double x, double y, double z,
                      double ax, double ay, double az,
                      double *ox, double *oy, double *oz )
{
    double y1 = y * cos(ax) - z * sin(ax);
    double z1 = y * sin(ax) + z * cos(ax);
    double x2 = x * cos(ay) + z1 * sin(ay);
    double z2 = -x * sin(ay) + z1 * cos(ay);
    double x3 = x2 * cos(az) - y1 * sin(az);
    double y3 = x2 * sin(az) + y1 * cos(az);
    *ox = x3; *oy = y3; *oz = z2;
}

static int ComputeShells( int z, int shells[8] )
{
    static const int cap[7] = { 2, 8, 18, 32, 32, 18, 8 };
    int rem = (z > 0) ? z : 1, count = 0, i;
    for( i = 0; i < 7 && rem > 0; i++ )
    {   int take = (rem > cap[i]) ? cap[i] : rem;
        shells[count++] = take;
        rem -= take;
    }
    return count;
}

static int CmpSphereZ( const void *a, const void *b )
{
    const Sphere3D *sa = (const Sphere3D *)a;
    const Sphere3D *sb = (const Sphere3D *)b;
    return (sa->z < sb->z) ? 1 : ((sa->z > sb->z) ? -1 : 0);
}


void DrawAtomInspector()
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int areaH = botY - topY;
    int cx, cy, maxR, numShells, s, e, i;
    int shells[8];
    const ElemInfo *info;
    int boxX, boxY, boxW, boxH;
    char buf[128];
    int oldFont = FontSize;
    Sphere3D spheres[320];
    int numSpheres = 0;
    double fov = 520.0;

    if( areaH < 120 || XRange < 240 ) return;

    {
        int ix, iy;
        for( iy = topY; iy < botY; iy++ )
        {   Pixel *row = FBuffer + (Long)iy * XRange;
            short *drow = (View.dbuf && iy < View.ymax && View.yskip > 0)
                          ? (View.dbuf + (Long)iy * View.yskip) : NULL;
            for( ix = 0; ix < XRange; ix++ )
            {   row[ix] = 0x0010151E;
                if( drow && ix < View.xmax ) drow[ix] = -32000;
            }
        }
    }

    info = (AtomViewElem >= 1 && AtomViewElem < ELEM_TABLE_LEN)
           ? &ElemTable[AtomViewElem] : &ElemTable[0];

    cx = (int)(XRange * 0.34);
    cy = topY + areaH / 2;
    LastNucCX = cx;
    LastNucCY = cy;
    maxR = (int)(((areaH < (int)(XRange * 0.55) ? areaH : (int)(XRange * 0.55)) / 2 - 24) * AtomZoom);
    if( maxR < 30 ) maxR = 30;

    numShells = ComputeShells( AtomViewElem > 0 ? AtomViewElem : 1, shells );

    for( s = 0; s < numShells; s++ )
    {   double r = 34.0 + (double)(s + 1) / numShells * (maxR - 34.0);
        double tiltX = 1.05 + (s % 2) * 0.22;
        double tiltZ = s * (3.14159265358979 / (numShells > 1 ? numShells : 2)) + 0.35;
        double speed = 1.15 / (1.0 + s * 0.32);
        int seg;

        for( seg = 0; seg < 360; seg++ )
        {   double a = seg * (3.14159265358979 / 180.0);
            double x0 = cos(a) * r;
            double y0 = sin(a) * r;
            double rx, ry, rz, persp;
            Pixel ringCol;

            Rotate3D( x0, y0, 0.0, tiltX, 0.25, tiltZ, &rx, &ry, &rz );
            Rotate3D( rx, ry, rz, AtomRotX, AtomRotY, 0.0, &rx, &ry, &rz );
            persp = fov / (fov + rz);
            ringCol = (rz > 0.0) ? 0x00263347 : 0x004B6587;
            PutPixelSafe( cx + (int)(rx * persp), cy + (int)(ry * persp), ringCol );
        }

        /* Tegn navn pa elektronskallet og underorbitalene (f.eks. K (1s), L (2s 2p), M (3s 3p 3d)) */
        {   static const char *shellNames[7] = {
                "K (1s)",
                "L (2s 2p)",
                "M (3s 3p 3d)",
                "N (4s 4p 4d 4f)",
                "O (5s 5p 5d 5f)",
                "P (6s 6p 6d)",
                "Q (7s 7p)"
            };
            double lx, ly, lz, lpersp;
            char sLbl[40];
            Rotate3D( 0.0, -r, 0.0, tiltX, 0.25, tiltZ, &lx, &ly, &lz );
            Rotate3D( lx, ly, lz, AtomRotX, AtomRotY, 0.0, &lx, &ly, &lz );
            lpersp = fov / (fov + lz);
            snprintf( sLbl, sizeof(sLbl), "%s [%de-]", (s < 7) ? shellNames[s] : "Shell", shells[s] );
            SetFontSize( 9 );
            DrawBoldText( cx + (int)(lx * lpersp) - 18, cy + (int)(ly * lpersp) - 6, sLbl, 4 );
        }

        for( e = 0; e < shells[s] && numSpheres < 300; e++ )
        {   double angle = AtomPhase * speed + (2.0 * 3.14159265358979 * e) / shells[s] + s * 0.8;
            double x0 = cos(angle) * r;
            double y0 = sin(angle) * r;
            double rx, ry, rz;

            Rotate3D( x0, y0, 0.0, tiltX, 0.25, tiltZ, &rx, &ry, &rz );
            Rotate3D( rx, ry, rz, AtomRotX, AtomRotY, 0.0, &rx, &ry, &rz );
            spheres[numSpheres].x = rx;
            spheres[numSpheres].y = ry;
            spheres[numSpheres].z = rz;
            spheres[numSpheres].r = 5.5;
            spheres[numSpheres].col = 0x0038BDF8;
            numSpheres++;
        }
    }

    {
        int pCount = (AtomViewElem > 0) ? AtomViewElem : 1;
        int nCount = info->neutrons;
        int totalNuc = pCount + nCount;
        double nucRadius = (4.0 + pow((double)totalNuc, 0.33) * 3.2) * AtomZoom;
        double goldenAngle = 2.399963229728653;

        LastNucHitR = (int)(nucRadius + 14.0);
        if( LastNucHitR < 22 ) LastNucHitR = 22;

        if( totalNuc > 68 ) totalNuc = 68;
        for( i = 0; i < totalNuc && numSpheres < 318; i++ )
        {   double t = (totalNuc == 1) ? 0.0 : ((double)i / (totalNuc - 1));
            double rad = (totalNuc == 1) ? 0.0 : (nucRadius * 0.62 * sqrt(t));
            double zNorm = 1.0 - 2.0 * t;
            double xyRad = sqrt( 1.0 - zNorm * zNorm );
            double theta = i * goldenAngle;
            double nx0 = xyRad * cos(theta) * rad;
            double ny0 = xyRad * sin(theta) * rad;
            double nz0 = zNorm * rad;
            double rx, ry, rz;

            Rotate3D( nx0, ny0, nz0, AtomPhase * 0.35, AtomPhase * 0.5, 0.2, &rx, &ry, &rz );
            Rotate3D( rx, ry, rz, AtomRotX, AtomRotY, 0.0, &rx, &ry, &rz );
            spheres[numSpheres].x = rx;
            spheres[numSpheres].y = ry;
            spheres[numSpheres].z = rz;
            spheres[numSpheres].r = (totalNuc == 1) ? 13.0 : 6.2;
            spheres[numSpheres].col = (i % 2 == 0) ? 0x00EF4444 : 0x0060A5FA;
            numSpheres++;
        }
    }

    qsort( spheres, numSpheres, sizeof(Sphere3D), CmpSphereZ );
    for( i = 0; i < numSpheres; i++ )
    {   double persp = fov / (fov + spheres[i].z);
        int sx = cx + (int)(spheres[i].x * persp);
        int sy = cy + (int)(spheres[i].y * persp);
        int sr = (int)(spheres[i].r * AtomZoom * persp + 0.5);
        DrawSphere3D( sx, sy, sr, spheres[i].col );
    }

    SetFontSize( 9 );
    DrawBoldText( cx - 95, botY - 14, TR(62), 4 );

    boxW = (int)(XRange * 0.38);
    if( boxW < 235 ) boxW = 235;
    if( boxW > 345 ) boxW = 345;
    boxX = XRange - boxW - 20;
    boxH = 268;
    boxY = cy - boxH / 2;
    if( boxY < topY + 10 ) boxY = topY + 10;

    {
        int ix, iy;
        for( iy = boxY; iy < boxY + boxH && iy < botY - 4; iy++ )
        {   Pixel *row = FBuffer + (Long)iy * XRange;
            for( ix = boxX; ix < boxX + boxW && ix < XRange - 4; ix++ )
                row[ix] = 0x001E2532;
        }
        for( ix = boxX; ix < boxX + boxW && ix < XRange - 4; ix++ )
        {   PutPixelSafe( ix, boxY, 0x005E81AC );
            PutPixelSafe( ix, boxY + boxH - 1, 0x005E81AC );
        }
        for( iy = boxY; iy < boxY + boxH && iy < botY - 4; iy++ )
        {   PutPixelSafe( boxX, iy, 0x005E81AC );
            PutPixelSafe( boxX + boxW - 1, iy, 0x005E81AC );
        }
    }

    SetFontSize( 12 );
    snprintf( buf, sizeof(buf), "%s (%s)", info->name, info->sym );
    DrawBoldText( boxX + 14, boxY + 26, buf, 4 );

    SetFontSize( 10 );
    snprintf( buf, sizeof(buf), "%s: %d", TR(54), AtomViewElem );
    DrawBoldText( boxX + 14, boxY + 54, buf, 4 );

    snprintf( buf, sizeof(buf), "%s: %s u", TR(55), info->mass );
    DrawBoldText( boxX + 14, boxY + 76, buf, 4 );

    snprintf( buf, sizeof(buf), "%s: %d / %d", TR(56), AtomViewElem, info->neutrons );
    DrawBoldText( boxX + 14, boxY + 98, buf, 4 );

    snprintf( buf, sizeof(buf), "%s: %d (%s)", TR(57), AtomViewElem, info->config );
    DrawBoldText( boxX + 14, boxY + 120, buf, 4 );

    snprintf( buf, sizeof(buf), "%s: %s (#%lld)", TR(58), AtomViewName, (long long)AtomViewSerNo );
    DrawBoldText( boxX + 14, boxY + 150, buf, 4 );

    snprintf( buf, sizeof(buf), "%s: %s %lld (%c)", TR(59), AtomViewRes, (long long)AtomViewResNo, AtomViewChain );
    DrawBoldText( boxX + 14, boxY + 172, buf, 4 );

    snprintf( buf, sizeof(buf), "%s: %.2f, %.2f, %.2f A", TR(60), AtomViewX, AtomViewY, AtomViewZ );
    DrawBoldText( boxX + 14, boxY + 194, buf, 4 );

    DrawBoldText( boxX + 14, boxY + 236, TR(61), 4 );

    SetFontSize( oldFont );
}

void DrawNucleusInspector()
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int areaH = botY - topY;
    int cx, cy, i;
    const ElemInfo *info;
    int boxX, boxY, boxW, boxH;
    char buf[128];
    int oldFont = FontSize;
    Sphere3D spheres[320];
    int numSpheres = 0;
    double fov = 520.0;
    int pCount, nCount, totalNuc, massNo;

    if( areaH < 120 || XRange < 240 ) return;

    {
        int ix, iy;
        for( iy = topY; iy < botY; iy++ )
        {   Pixel *row = FBuffer + (Long)iy * XRange;
            short *drow = (View.dbuf && iy < View.ymax && View.yskip > 0)
                          ? (View.dbuf + (Long)iy * View.yskip) : NULL;
            for( ix = 0; ix < XRange; ix++ )
            {   row[ix] = 0x000D121A;
                if( drow && ix < View.xmax ) drow[ix] = -32000;
            }
        }
    }

    info = (AtomViewElem >= 1 && AtomViewElem < ELEM_TABLE_LEN)
           ? &ElemTable[AtomViewElem] : &ElemTable[0];

    pCount = (AtomViewElem > 0) ? AtomViewElem : 1;
    nCount = info->neutrons;
    massNo = pCount + nCount;
    totalNuc = massNo;
    if( totalNuc > 140 ) totalNuc = 140;

    cx = (int)(XRange * 0.67);
    cy = topY + areaH / 2;

    {
        double clusterR = (26.0 + pow((double)totalNuc, 0.36) * 16.5) * NucZoom;
        double goldenAngle = 2.399963229728653;

        for( i = 0; i < totalNuc && numSpheres < 318; i++ )
        {   double t = (totalNuc == 1) ? 0.0 : (((double)i + 0.5) / (double)totalNuc);
            double shellFrac = (totalNuc == 1) ? 0.0 : (0.38 + 0.62 * pow(t, 0.42));
            double rad = clusterR * shellFrac;
            double zNorm = 1.0 - 2.0 * t;
            double xyRad = sqrt( 1.0 - zNorm * zNorm );
            double theta = i * goldenAngle;
            double nx0 = xyRad * cos(theta) * rad;
            double ny0 = xyRad * sin(theta) * rad;
            double nz0 = zNorm * rad;
            double rx, ry, rz;

            Rotate3D( nx0, ny0, nz0, AtomPhase * 0.25, AtomPhase * 0.40, 0.15, &rx, &ry, &rz );
            Rotate3D( rx, ry, rz, NucRotX, NucRotY, 0.0, &rx, &ry, &rz );

            spheres[numSpheres].x = rx;
            spheres[numSpheres].y = ry;
            spheres[numSpheres].z = rz;
            spheres[numSpheres].r = (totalNuc == 1) ? 18.0 : 9.5;
            if( i < pCount && (i % 2 == 0 || i >= nCount * 2) )
                spheres[numSpheres].col = 0x00EF4444;
            else if( i - (i / 2) < nCount )
                spheres[numSpheres].col = 0x0060A5FA;
            else
                spheres[numSpheres].col = 0x00EF4444;
            numSpheres++;
        }
    }

    qsort( spheres, numSpheres, sizeof(Sphere3D), CmpSphereZ );
    for( i = 0; i < numSpheres; i++ )
    {   double persp = fov / (fov + spheres[i].z);
        int sx = cx + (int)(spheres[i].x * persp);
        int sy = cy + (int)(spheres[i].y * persp);
        int sr = (int)(spheres[i].r * NucZoom * persp + 0.5);
        DrawSphere3D( sx, sy, sr, spheres[i].col );
    }

    SetFontSize( 9 );
    DrawBoldText( cx - 95, botY - 14, TR(73), 4 );

    boxW = (int)(XRange * 0.39);
    if( boxW < 245 ) boxW = 245;
    if( boxW > 360 ) boxW = 360;
    boxX = 20;
    boxH = 290;
    boxY = cy - boxH / 2;
    if( boxY < topY + 10 ) boxY = topY + 10;

    {
        int ix, iy;
        for( iy = boxY; iy < boxY + boxH && iy < botY - 4; iy++ )
        {   Pixel *row = FBuffer + (Long)iy * XRange;
            for( ix = boxX; ix < boxX + boxW && ix < XRange - 4; ix++ )
                row[ix] = 0x001E2532;
        }
        for( ix = boxX; ix < boxX + boxW && ix < XRange - 4; ix++ )
        {   PutPixelSafe( ix, boxY, 0x005E81AC );
            PutPixelSafe( ix, boxY + boxH - 1, 0x005E81AC );
        }
        for( iy = boxY; iy < boxY + boxH && iy < botY - 4; iy++ )
        {   PutPixelSafe( boxX, iy, 0x005E81AC );
            PutPixelSafe( boxX + boxW - 1, iy, 0x005E81AC );
        }
    }

    SetFontSize( 12 );
    snprintf( buf, sizeof(buf), "%s: %s-%d", TR(63), info->name, massNo );
    DrawBoldText( boxX + 14, boxY + 26, buf, 4 );

    SetFontSize( 10 );
    snprintf( buf, sizeof(buf), "%s: %d  (+%de)", TR(64), pCount, pCount );
    DrawBoldText( boxX + 14, boxY + 56, buf, 4 );

    snprintf( buf, sizeof(buf), "%s: %d", TR(65), nCount );
    DrawBoldText( boxX + 14, boxY + 78, buf, 4 );

    snprintf( buf, sizeof(buf), "%s: %d", TR(66), massNo );
    DrawBoldText( boxX + 14, boxY + 100, buf, 4 );

    snprintf( buf, sizeof(buf), "%s: %d", TR(67), massNo );
    DrawBoldText( boxX + 14, boxY + 122, buf, 4 );

    DrawBoldText( boxX + 14, boxY + 152, TR(68), 4 );
    DrawBoldText( boxX + 14, boxY + 174, TR(69), 4 );
    DrawBoldText( boxX + 14, boxY + 196, TR(70), 4 );
    DrawBoldText( boxX + 14, boxY + 236, TR(71), 4 );
    DrawBoldText( boxX + 14, boxY + 258, TR(72), 4 );

    SetFontSize( oldFont );
}

static void GetPTCellPosAndColor( int z, int *outRow, int *outCol, Pixel *outBg )
{
    int r = 0, c = 0;
    Pixel bg = 0x002B3B55;

    if( z == 1 )       { r = 0; c = 0;  bg = 0x001D4ED8; }
    else if( z == 2 )  { r = 0; c = 17; bg = 0x007C3AED; }
    else if( z <= 4 )  { r = 1; c = z - 3; }
    else if( z <= 10 ) { r = 1; c = z + 7; }
    else if( z <= 12 ) { r = 2; c = z - 11; }
    else if( z <= 18 ) { r = 2; c = z - 1; }
    else if( z <= 36 ) { r = 3; c = z - 19; }
    else if( z <= 54 ) { r = 4; c = z - 37; }
    else if( z <= 56 ) { r = 5; c = z - 55; }
    else if( z <= 71 ) { r = 8; c = (z - 57) + 3; bg = 0x000F766E; }
    else if( z <= 86 ) { r = 5; c = z - 69; }
    else if( z <= 88 ) { r = 6; c = z - 87; }
    else if( z <= 103 ){ r = 9; c = (z - 89) + 3; bg = 0x009D174D; }
    else if( z <= 118 ){ r = 6; c = z - 101; }

    if( z > 2 && !(z >= 57 && z <= 71) && !(z >= 89 && z <= 103) )
    {   if( c == 0 ) bg = 0x00B91C1C;                     /* Alkalimetaller */
        else if( c == 1 ) bg = 0x00C2410C;                /* Jordalkalimetaller */
        else if( c >= 2 && c <= 11 ) bg = 0x001E40AF;     /* Overgangsmetaller */
        else if( c == 17 ) bg = 0x007C3AED;               /* Edelgasser */
        else if( c == 16 && r <= 5 ) bg = 0x00047857;     /* Halogener */
        else if( (z==5)||(z==14)||(z==32)||(z==33)||(z==51)||(z==52) ) bg = 0x000E7490; /* Halvmetaller */
        else if( (z==6)||(z==7)||(z==8)||(z==15)||(z==16)||(z==34) ) bg = 0x001D4ED8;   /* Ikke-metaller */
        else bg = 0x00374151;                             /* Ovrige metaller */
    }
    *outRow = r;
    *outCol = c;
    *outBg  = bg;
}

static void PTFillRect( int x, int y, int w, int h, Pixel col )
{
    int xx, yy;
    if( !FBuffer ) return;
    for( yy = y; yy < y + h; yy++ )
    {   if( yy < 0 || yy >= YRange ) continue;
        for( xx = x; xx < x + w; xx++ )
            if( xx >= 0 && xx < XRange )
                FBuffer[(Long)yy * XRange + xx] = col;
    }
}

static void PTOutlineRect( int x, int y, int w, int h, Pixel col )
{
    PTFillRect( x, y, w, 1, col );
    PTFillRect( x, y + h - 1, w, 1, col );
    PTFillRect( x, y, 1, h, col );
    PTFillRect( x + w - 1, y, 1, h, col );
}

void OpenPeriodicTableDialog(void)
{
    extern int NativeDialogActive;
    int selectedZ = 0;
    int hoverZ = (AtomViewElem >= 1 && AtomViewElem <= 118) ? AtomViewElem : 6;
    int done = 0;
    char typed[24] = "";
    int typedLen = 0;
    SDL_Event ev;

    NativeDialogActive = 1;
    SDL_StartTextInput();

    while( !done )
    {   int boxW = (XRange - 24 < 1140) ? (XRange - 24) : 1140;
        int boxH = (YRange - 24 < 650) ? (YRange - 24) : 650;
        int bx, by, cellW, cellH, gridX, gridY, z;
        int mx = 0, my = 0;

        if( boxW < 640 ) boxW = 640;
        if( boxH < 460 ) boxH = 460;
        bx = (XRange - boxW) / 2;
        by = (YRange - boxH) / 2;

        cellW = (boxW - 36) / 18;
        cellH = (boxH - 165) / 10;
        if( cellW < 32 ) cellW = 32;
        if( cellH < 34 ) cellH = 34;
        gridX = bx + (boxW - cellW * 18) / 2;
        gridY = by + 96;

        SDL_GetMouseState( &mx, &my );

        /* Bakgrunnsramme */
        PTFillRect( bx - 2, by - 2, boxW + 4, boxH + 4, 0x0060A5FA );
        PTFillRect( bx, by, boxW, boxH, 0x000F172A );
        PTFillRect( bx, by, boxW, 38, 0x001E3A8A );
        DrawBoldText( bx + 16, by + 23, TR(22), 4 );
        DrawBoldText( bx + boxW - 125, by + 23, "[Esc] Close", 4 );

        /* Info-linje for valgt/hovered grunnstoff */
        if( hoverZ >= 1 && hoverZ < ELEM_TABLE_LEN )
        {   char infoLine[220];
            const ElemInfo *ei = &ElemTable[hoverZ];
            snprintf( infoLine, sizeof(infoLine),
                      "Z=%d  %s (%s)  |  Mass: %s u  |  Neutrons: %d  |  Config: %s",
                      hoverZ, ei->sym, ei->name, ei->mass ? ei->mass : "-",
                      ei->neutrons, ei->config ? ei->config : "-" );
            PTFillRect( bx + 14, by + 46, boxW - 28, 38, 0x001E293B );
            PTOutlineRect( bx + 14, by + 46, boxW - 28, 38, 0x0038BDF8 );
            DrawBoldText( bx + 24, by + 69, infoLine, 4 );
        }

        /* Tegn alle 118 grunnstoffer */
        for( z = 1; z <= 118; z++ )
        {   int r, c, cx, cy, isHov;
            Pixel bg;
            char zBuf[8];
            GetPTCellPosAndColor( z, &r, &c, &bg );
            cx = gridX + c * cellW;
            cy = gridY + r * cellH;
            isHov = (mx >= cx && mx < cx + cellW - 2 && my >= cy && my < cy + cellH - 2);
            if( isHov )
            {   hoverZ = z;
                bg = 0x002563EB;
            }
            PTFillRect( cx + 1, cy + 1, cellW - 3, cellH - 3, bg );
            PTOutlineRect( cx + 1, cy + 1, cellW - 3, cellH - 3, isHov ? 0x00FACC15 : 0x00475569 );

            snprintf( zBuf, sizeof(zBuf), "%d", z );
            {   int zx = cx + (cellW - (int)strlen(zBuf) * 8) / 2;
                int sx = cx + (cellW - (int)strlen(ElemTable[z].sym) * 8) / 2;
                if( zx < cx + 2 ) zx = cx + 2;
                if( sx < cx + 2 ) sx = cx + 2;
                DrawBoldText( zx, cy + 15, zBuf, 3 );
                DrawBoldText( sx, cy + (cellH / 2) + 14, ElemTable[z].sym, 4 );
            }
        }

        /* Etiketter for Lantanider & Aktinider */
        DrawBoldText( gridX + 2, gridY + 8 * cellH + 26, "*57-71", 3 );
        DrawBoldText( gridX + 2, gridY + 9 * cellH + 26, "**89-103", 3 );

        /* Hurtigsok-felt nederst */
        {   char searchBar[128];
            int footY = by + boxH - 42;
            PTFillRect( bx + 14, footY, boxW - 28, 30, 0x001E293B );
            PTOutlineRect( bx + 14, footY, boxW - 28, 30, 0x00475569 );
            snprintf( searchBar, sizeof(searchBar),
                      "Click any element in the table, or type Z / Symbol + Enter: %s_", typed );
            DrawBoldText( bx + 24, footY + 20, searchBar, 4 );
        }

        TransferImage();

        while( SDL_PollEvent(&ev) )
        {   if( ev.type == SDL_QUIT )
            {   done = 1;
            } else if( ev.type == SDL_TEXTINPUT )
            {   if( typedLen + (int)strlen(ev.text.text) < 20 )
                {   strcat( typed, ev.text.text );
                    typedLen = (int)strlen( typed );
                }
            } else if( ev.type == SDL_KEYDOWN )
            {   SDL_Keycode sym = ev.key.keysym.sym;
                if( sym == SDLK_ESCAPE )
                {   done = 1;
                } else if( sym == SDLK_BACKSPACE && typedLen > 0 )
                {   typed[--typedLen] = '\0';
                } else if( sym == SDLK_RETURN || sym == SDLK_KP_ENTER )
                {   if( typedLen > 0 )
                    {   int kz = atoi( typed );
                        if( kz <= 0 )
                        {   int k;
                            for( k = 1; k <= 118; k++ )
                                if( !strcasecmp(ElemTable[k].sym, typed) || !strcasecmp(ElemTable[k].name, typed) )
                                {   kz = k; break; }
                        }
                        if( kz >= 1 && kz <= 118 ) { selectedZ = kz; done = 1; }
                    } else if( hoverZ >= 1 && hoverZ <= 118 )
                    {   selectedZ = hoverZ;
                        done = 1;
                    }
                }
            } else if( ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT )
            {   int cmx = ev.button.x, cmy = ev.button.y;
                if( cmx < bx || cmx >= bx + boxW || cmy < by || cmy >= by + boxH )
                {   done = 1;
                } else
                {   for( z = 1; z <= 118; z++ )
                    {   int r, c, cx, cy;
                        Pixel dummy;
                        GetPTCellPosAndColor( z, &r, &c, &dummy );
                        cx = gridX + c * cellW;
                        cy = gridY + r * cellH;
                        if( cmx >= cx && cmx < cx + cellW - 2 && cmy >= cy && cmy < cy + cellH - 2 )
                        {   selectedZ = z;
                            done = 1;
                            break;
                        }
                    }
                }
            }
        }
        SDL_Delay( 16 );
    }

    SDL_StopTextInput();
    NativeDialogActive = 0;

    if( selectedZ >= 1 && selectedZ < ELEM_TABLE_LEN )
    {   const ElemInfo *info = &ElemTable[selectedZ];
        snprintf( AtomViewName, sizeof(AtomViewName), "%s", info->sym );
        strcpy( AtomViewRes, "PT " );
        AtomViewElem = selectedZ;
        AtomViewSerNo = selectedZ;
        AtomViewResNo = selectedZ;
        AtomViewChain = '-';
        AtomViewX = 0.0;
        AtomViewY = 0.0;
        AtomViewZ = 0.0;
        AtomPhase = 0.0;
        AtomZoom = 1.0;
        AtomRotX = 0.0;
        AtomRotY = 0.0;
        NucleusViewActive = 0;
        AtomViewActive = 1;
        ActiveMenu = -1;
        snprintf( CmdStatus, sizeof(CmdStatus), "%s (Z=%d) - %s",
                  info->name, selectedZ, TR(61) );
    }
    TransferImage();
}

Atom __far *FindClickedAtom( int mx, int my )
{
    Chain __far *chain;
    Group __far *group;
    Atom __far *aptr;
    Atom __far *best = (Atom __far*)NULL;
    Long bestDist = 18 * 18;
    int bestZ = -32768;

    if( !Database ) return best;

    for( chain = Database->clist; chain; chain = chain->cnext )
        for( group = chain->glist; group; group = group->gnext )
            for( aptr = group->alist; aptr; aptr = aptr->anext )
            {   int dx = aptr->x - mx;
                int dy = aptr->y - my;
                Long d2 = (Long)dx*dx + (Long)dy*dy;
                if( d2 <= bestDist && aptr->z >= bestZ )
                {   bestDist = d2;
                    bestZ = aptr->z;
                    best = aptr;
                    QChain = chain;
                    QGroup = group;
                    QAtom = aptr;
                }
            }
    return best;
}

double GetElementEnegByZ( int z );
int LookupElementInfo( const char *sym, const char **outSym, double *outEneg )
{
    int z;
    if( !sym || !sym[0] ) return 0;
    for( z = 1; z < ELEM_TABLE_LEN; z++ )
    {   if( !strcmp(ElemTable[z].sym, sym) )
        {   if( outSym ) *outSym = ElemTable[z].sym;
            if( outEneg ) *outEneg = GetElementEnegByZ(z);
            return z;
        }
    }
    return 0;
}

const char *GetElementSymbolByZ( int z )
{
    if( z >= 1 && z < ELEM_TABLE_LEN )
        return ElemTable[z].sym;
    return "?";
}

/* Utleder Pauling-elektronegativitet algoritmisk fra periode og valensgruppe (Z) */
double GetElementEnegByZ( int z )
{
    int period, val;
    double base;
    if( z <= 0 ) return 1.80;
    if( z == 1 ) return 2.20;
    if( z == 2 || z == 10 || z == 18 || z == 36 || z == 54 || z == 86 || z == 118 )
        return 0.00; /* Edelgasser */

    if( z <= 10 )      { period = 2; val = z - 2; }
    else if( z <= 18 ) { period = 3; val = z - 10; }
    else if( z <= 20 ) { period = 4; val = z - 18; }
    else if( z <= 30 ) { return 1.65 + (z - 21) * 0.03; } /* 3d overgangsmetaller */
    else if( z <= 36 ) { period = 4; val = z - 28; }
    else if( z <= 38 ) { period = 5; val = z - 36; }
    else if( z <= 48 ) { return 1.70 + (z - 39) * 0.04; } /* 4d overgangsmetaller */
    else if( z <= 54 ) { period = 5; val = z - 46; }
    else if( z <= 56 ) { period = 6; val = z - 54; }
    else if( z <= 80 ) { return 1.80 + (z - 71) * 0.07; } /* 5d (inkl. Pt, Au, Hg) */
    else if( z <= 86 ) { period = 6; val = z - 78; }
    else               { period = 7; val = 2; }

    /* Hovedgrupper: oker mot hoyre i perioden og avtar nedover i gruppen */
    base = 0.85 + (double)(val - 1) * 0.45 - (double)(period - 2) * 0.08;
    if( base < 0.70 ) base = 0.70;
    if( base > 3.98 ) base = 3.98;
    return base;
}

double GetElementMassByZ( int z )
{
    if( z >= 1 && z < ELEM_TABLE_LEN && ElemTable[z].mass )
        return atof( ElemTable[z].mass );
    return 1.0;
}
