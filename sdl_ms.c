#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "rasmol.h"
#include "sdl_gui.h"

extern void ResetAll3DViews(void);
extern int LookupElementInfo( const char *sym, const char **outSym, double *outEneg );
extern double GetElementMassByZ( int z );

int MSViewActive = 0;
double MSPhase = 0.0;
double MSZoom = 1.0;
double MSRotX = 0.22;
double MSRotY = 0.0;
int MSPaused = 0;
int MSSelectedPeak = 0;

#define MAX_MS_ATOMS 20
#define MAX_MS_BONDS 24
#define MAX_MS_PEAKS 8

typedef struct {
    int z;
    const char *sym;
    Pixel col;
    double radius;
    double bx, by, bz;
    int fragSide; /* 0 = venstre fragment, 1 = hoyre fragment */
} MSAtomNode;

typedef struct {
    int a, b;
    int order;
    int cleaveGroup; /* Hvilket bruddnummer denne bindingen tilhorer (0 = M+. intakt) */
} MSBondEdge;

typedef struct {
    int mz;              /* Masse-til-ladning (m/z) */
    double relInt;       /* Relativ intensitet (0..100 %) */
    int isMolIon;        /* 1 = Molekylion M+. */
    int isBasePeak;      /* 1 = Basistopp (100%) */
    int cleaveId;        /* Hvilken binding som brytes (0 = ingen, M+. intakt) */
    int chargedSide;     /* 0 = venstre del beholder + ladning, 1 = hoyre del beholder + ladning */
    char label[80];
    char mechDesc[80];
} MSPeakInfo;

static MSAtomNode MSAtoms[MAX_MS_ATOMS];
static int NumMSAtoms = 0;
static MSBondEdge MSBonds[MAX_MS_BONDS];
static int NumMSBonds = 0;
static MSPeakInfo MSPeaks[MAX_MS_PEAKS];
static int NumMSPeaks = 0;
static char MSMolTitle[160] = "Ethanol (C2H5OH, M = 46 g/mol) - Alpha Cleavage";

static void AddMSAtom( int z, const char *sym, Pixel col, double rad,
                       double x, double y, double zpos, int side )
{
    if( NumMSAtoms >= MAX_MS_ATOMS ) return;
    MSAtoms[NumMSAtoms].z = z;
    MSAtoms[NumMSAtoms].sym = sym;
    MSAtoms[NumMSAtoms].col = col;
    MSAtoms[NumMSAtoms].radius = rad;
    MSAtoms[NumMSAtoms].bx = x;
    MSAtoms[NumMSAtoms].by = y;
    MSAtoms[NumMSAtoms].bz = zpos;
    MSAtoms[NumMSAtoms].fragSide = side;
    NumMSAtoms++;
}

static void AddMSBond( int a, int b, int order, int cleaveGrp )
{
    if( NumMSBonds >= MAX_MS_BONDS ) return;
    MSBonds[NumMSBonds].a = a;
    MSBonds[NumMSBonds].b = b;
    MSBonds[NumMSBonds].order = order;
    MSBonds[NumMSBonds].cleaveGroup = cleaveGrp;
    NumMSBonds++;
}

static void AddMSPeak( int mz, double relInt, int isM, int isBase, int cleaveId, int chargedSide,
                       const char *lbl, const char *desc )
{
    if( NumMSPeaks >= MAX_MS_PEAKS ) return;
    MSPeaks[NumMSPeaks].mz = mz;
    MSPeaks[NumMSPeaks].relInt = relInt;
    MSPeaks[NumMSPeaks].isMolIon = isM;
    MSPeaks[NumMSPeaks].isBasePeak = isBase;
    MSPeaks[NumMSPeaks].cleaveId = cleaveId;
    MSPeaks[NumMSPeaks].chargedSide = chargedSide;
    strncpy( MSPeaks[NumMSPeaks].label, lbl, 79 );
    MSPeaks[NumMSPeaks].label[79] = '\0';
    strncpy( MSPeaks[NumMSPeaks].mechDesc, desc, 79 );
    MSPeaks[NumMSPeaks].mechDesc[79] = '\0';
    NumMSPeaks++;
}

static int BuildAlgorithmicMSFromFormula( const char *formula )
{
    const char *p = formula;
    int zList[MAX_MS_ATOMS], nTotal = 0;
    int nC = 0, nH = 0, nO = 0, nN = 0, nHal = 0, halZ = 0;
    double exactMass = 0.0;
    int i, heavyIdx[MAX_MS_ATOMS], nHeavy = 0, lightIdx[MAX_MS_ATOMS], nLight = 0;

    while( *p )
    {   char sym[4] = {0};
        const char *canon = NULL;
        double eneg = 1.8;
        int cnt = 0, z;
        while( *p && isspace((unsigned char)*p) ) p++;
        if( !*p ) break;
        if( *p == '(' || *p == ')' || *p == '=' || *p == '-' ) { p++; continue; }
        if( !isupper((unsigned char)*p) ) return 0;
        sym[0] = *p++;
        if( islower((unsigned char)*p) ) sym[1] = *p++;
        while( isdigit((unsigned char)*p) )
            cnt = cnt * 10 + (*p++ - '0');
        if( cnt <= 0 ) cnt = 1;
        z = LookupElementInfo( sym, &canon, &eneg );
        if( z <= 0 ) return 0;
        for( i = 0; i < cnt && nTotal < MAX_MS_ATOMS; i++ )
        {   zList[nTotal++] = z;
            exactMass += GetElementMassByZ( z );
            if( z == 6 ) nC++;
            else if( z == 1 ) nH++;
            else if( z == 8 ) nO++;
            else if( z == 7 ) nN++;
            else if( z == 9 || z == 17 || z == 35 || z == 53 ) { nHal++; halZ = z; }
        }
    }
    if( nTotal < 2 ) return 0;

    int molMz = (int)(exactMass + 0.5);
    if( molMz < 2 ) molMz = 2;

    NumMSAtoms = 0;
    NumMSBonds = 0;
    NumMSPeaks = 0;
    MSSelectedPeak = 0;

    snprintf( MSMolTitle, sizeof(MSMolTitle), "Custom EI-MS Analysis: %s (M+. = %d m/z)", formula, molMz );

    for( i = 0; i < nTotal; i++ )
    {   int z = zList[i];
        Pixel col = (z == 1) ? 0x00F8FAFC : (z == 6) ? 0x00909090 : (z == 7) ? 0x003B82F6 :
                    (z == 8) ? 0x00EF4444 : 0x0022C55E;
        const char *s = (z == 1) ? "H" : (z == 6) ? "C" : (z == 7) ? "N" :
                        (z == 8) ? "O" : "X";
        double rad = (z == 1) ? 9.5 : 14.5;
        AddMSAtom( z, s, col, rad, 0.0, 0.0, 0.0, 0 );
        if( z == 1 && nTotal > 2 ) lightIdx[nLight++] = i;
        else heavyIdx[nHeavy++] = i;
    }

    if( nHeavy == 0 )
    {   for( i = 0; i < nLight; i++ ) heavyIdx[nHeavy++] = lightIdx[i];
        nLight = 0;
    }

    int splitHeavy = (nHeavy > 1) ? (nHeavy / 2) : 1;
    for( i = 0; i < nHeavy; i++ )
    {   double hx = (nHeavy == 1) ? 0.0 : (-((nHeavy - 1) * 34.0) + i * 68.0);
        double hy = (nHeavy > 2 && (i % 2 == 1)) ? -15.0 : ((nHeavy > 2) ? 14.0 : 0.0);
        int side = (i < splitHeavy) ? 0 : 1;
        MSAtoms[heavyIdx[i]].bx = hx;
        MSAtoms[heavyIdx[i]].by = hy;
        MSAtoms[heavyIdx[i]].fragSide = side;
        if( i > 0 )
            AddMSBond( heavyIdx[i - 1], heavyIdx[i], 1, (i == splitHeavy) ? 1 : 2 );
    }

    for( i = 0; i < nLight; i++ )
    {   int host = heavyIdx[i % nHeavy];
        int slot = i / nHeavy;
        double ang = 0.95 + slot * 1.45 + (i % 2 == 0 ? 0.0 : 3.14159);
        MSAtoms[lightIdx[i]].bx = MSAtoms[host].bx + cos(ang) * 50.0;
        MSAtoms[lightIdx[i]].by = MSAtoms[host].by + sin(ang) * 50.0;
        MSAtoms[lightIdx[i]].bz = ((i % 2 == 0) ? 18.0 : -18.0);
        MSAtoms[lightIdx[i]].fragSide = MSAtoms[host].fragSide;
        AddMSBond( host, lightIdx[i], 1, (i == 0) ? 2 : 0 );
    }

    /* Bygg m/z-topper ut fra kjemiske fragmenteringsregler */
    AddMSPeak( molMz, (nC >= 6) ? 65.0 : 28.0, 1, 0, 0, 0,
               "M+. Molecular Ion Peak", "Intact radical cation formed by 70 eV electron loss" );
    snprintf( MSPeaks[0].label, 79, "m/z = %d: Molecular Ion (M+.)", molMz );

    if( strstr(formula, "COOH") || strstr(formula, "cooh") )
    {   if( molMz > 45 )
            AddMSPeak( molMz - 17, 78.0, 0, 0, 1, 0, "m/z = M-17: Acylium Ion [R-C=O]+ (Loss of .OH)", "Alpha-cleavage losing hydroxyl radical (.OH, 17 Da)" );
        snprintf( MSPeaks[NumMSPeaks-1].label, 79, "m/z = %d: [M - OH]+ Acylium Cation", molMz - 17 );
        AddMSPeak( 45, 100.0, 0, 1, 1, 1, "m/z = 45: [COOH]+ Carboxyl Cation (Base Peak, 100%)", "Alpha-cleavage forming resonance-stabilized [COOH]+" );
    } else if( nHal > 0 )
    {   int halMass = (int)(GetElementMassByZ(halZ) + 0.5);
        int alkylMz = (molMz > halMass) ? (molMz - halMass) : 15;
        AddMSPeak( alkylMz, 100.0, 0, 1, 1, 0, "m/z = [M - X]+ Carbocation (Base Peak, 100%)", "Heterolytic C-X cleavage losing halogen radical (.X)" );
        snprintf( MSPeaks[NumMSPeaks-1].label, 79, "m/z = %d: [M - X]+ Carbocation (Base Peak)", alkylMz );
    } else if( nO > 0 && nC >= 2 )
    {   int baseMz = (strstr(formula, "OH") != NULL) ? 31 : 43;
        AddMSPeak( baseMz, 100.0, 0, 1, 1, 1,
                   (baseMz == 31) ? "m/z = 31: [CH2=OH]+ Oxocarbenium (Base Peak)" : "m/z = 43: [CH3-C=O]+ Acylium Ion (Base Peak)",
                   "Resonance-stabilized oxygen cation via alpha-cleavage" );
        if( molMz > 15 )
            AddMSPeak( 15, 34.0, 0, 0, 1, 0, "m/z = 15: [CH3]+ Methyl Cation", "Simple C-C sigma bond cleavage" );
    } else if( nC >= 2 )
    {   int fragA = (molMz >= 29) ? (molMz - 15) : (molMz / 2);
        AddMSPeak( fragA, 100.0, 0, 1, 1, 0, "m/z = [M - 15]+ Alkyl Cation (Base Peak)", "Loss of methyl radical (.CH3, 15 Da)" );
        snprintf( MSPeaks[NumMSPeaks-1].label, 79, "m/z = %d: [M - CH3]+ Cation (Base Peak)", fragA );
        if( nC >= 3 )
            AddMSPeak( 29, 62.0, 0, 0, 1, 1, "m/z = 29: [C2H5]+ Ethyl Cation", "C-C backbone fragmentation" );
    } else if( molMz > 2 )
    {   AddMSPeak( molMz - 1, 100.0, 0, 1, 2, 0, "m/z = [M - H]+ Fragment Cation (Base Peak)", "Loss of hydrogen atom (.H, 1 Da)" );
        snprintf( MSPeaks[NumMSPeaks-1].label, 79, "m/z = %d: [M - H]+ Cation (Base Peak)", molMz - 1 );
    }

    return 1;
}

static void SetupMSPreset( const char *key )
{
    NumMSAtoms = 0;
    NumMSBonds = 0;
    NumMSPeaks = 0;
    MSSelectedPeak = 0;

    if( !strcasecmp(key, "toluene") || !strcasecmp(key, "c7h8") || !strcmp(key, "2") )
    {   int k;
        snprintf( MSMolTitle, sizeof(MSMolTitle), "Toluene (C6H5-CH3, M = 92 g/mol) - Tropylium Rearrangement" );
        for( k = 0; k < 6; k++ )
        {   double a = k * 1.04719755;
            AddMSAtom( 6, "C", 0x00909090, 13.5, -24.0 + cos(a) * 52.0, sin(a) * 52.0, 0.0, 0 );
        }
        AddMSAtom( 6, "C", 0x00909090, 14.0,  82.0,   0.0,  0.0, 1 ); /* 6: CH3 carbon */
        AddMSAtom( 1, "H", 0x00F8FAFC,  9.0, 118.0, -24.0, 22.0, 1 ); /* 7: H on CH3 */
        AddMSAtom( 1, "H", 0x00F8FAFC,  9.0, 118.0,  24.0,-22.0, 1 ); /* 8: H on CH3 */
        AddMSAtom( 1, "H", 0x00F8FAFC,  9.0,  94.0,  36.0, 24.0, 1 ); /* 9: H on CH3 */
        for( k = 0; k < 6; k++ )
            AddMSBond( k, (k + 1) % 6, (k % 2 == 0) ? 2 : 1, (k == 2 || k == 3) ? 3 : 0 );
        AddMSBond( 0, 6, 1, 2 );
AddMSBond( 6, 7, 1, 1 ); AddMSBond( 6, 8, 1, 0 ); AddMSBond( 6, 9, 1, 0 );
AddMSPeak( 92, 68.0, 1, 0, 0, 0, "m/z = 92: [C7H8]+. Molecular Ion (M+.)", "Intact aromatic radical cation (68% intensity)" );
AddMSPeak( 91, 100.0, 0, 1, 1, 0, "m/z = 91: [C7H7]+ Tropylium Cation (Base Peak, 100%)", "Loss of .H -> 7-membered aromatic tropylium ring!" );
AddMSPeak( 77, 18.0, 0, 0, 2, 0, "m/z = 77: [C6H5]+ Phenyl Cation", "Cleavage of C(aryl)-CH3 bond (loss of .CH3, 15 Da)" );
AddMSPeak( 65, 24.0, 0, 0, 3, 0, "m/z = 65: [C5H5]+ Cyclopentadienyl Cation", "Loss of neutral acetylene (C2H2, 26 Da) from m/z 91" );
} else if( !strcasecmp(key, "acetone") || !strcasecmp(key, "ch3coch3") || !strcmp(key, "3") )
{   snprintf( MSMolTitle, sizeof(MSMolTitle), "Acetone (CH3-C(=O)-CH3, M = 58 g/mol) - Acylium Base Peak" );
AddMSAtom( 6, "C", 0x00909090, 14.0, -68.0,  36.0,  0.0, 0 ); /* 0: CH3 left /
AddMSAtom( 6, "C", 0x00909090, 14.5,   0.0,   4.0,  0.0, 0 ); /* 1: C=O /
AddMSAtom( 8, "O", 0x00EF4444, 15.0,   0.0, -58.0,  0.0, 0 ); /* 2: =O /
AddMSAtom( 6, "C", 0x00909090, 14.0,  68.0,  36.0,  0.0, 1 ); /* 3: CH3 right /
AddMSAtom( 1, "H", 0x00F8FAFC,  9.5,-106.0,  14.0, 22.0, 0 ); /* 4 /
AddMSAtom( 1, "H", 0x00F8FAFC,  9.5,-102.0,  66.0,-22.0, 0 ); /* 5 /
AddMSAtom( 1, "H", 0x00F8FAFC,  9.5, 106.0,  14.0, 22.0, 1 ); /* 6 /
AddMSAtom( 1, "H", 0x00F8FAFC,  9.5, 102.0,  66.0,-22.0, 1 ); /* 7 */
AddMSBond( 0, 1, 1, 0 ); AddMSBond( 1, 2, 2, 0 ); AddMSBond( 1, 3, 1, 1 );
AddMSBond( 0, 4, 1, 0 ); AddMSBond( 0, 5, 1, 0 );
AddMSBond( 3, 6, 1, 0 ); AddMSBond( 3, 7, 1, 0 );
AddMSPeak( 58, 32.0, 1, 0, 0, 0, "m/z = 58: [CH3COCH3]+. Molecular Ion (M+.)", "Intact ketone radical cation (32% intensity)" );
AddMSPeak( 43, 100.0, 0, 1, 1, 0, "m/z = 43: [CH3-C=O]+ Acylium Ion (Base Peak, 100%)", "Alpha-cleavage losing .CH3 radical (15 Da)" );
AddMSPeak( 15, 38.0, 0, 0, 1, 1, "m/z = 15: [CH3]+ Methyl Cation", "Charge remains on methyl fragment after C-C cleavage" );
} else if( !strcasecmp(key, "pentane") || !strcasecmp(key, "c5h12") || !strcmp(key, "4") )
{   snprintf( MSMolTitle, sizeof(MSMolTitle), "Pentane (C5H12, M = 72 g/mol) - Alkane Chain Cleavage" );
AddMSAtom( 6, "C", 0x00909090, 14.0,-112.0,  14.0,  0.0, 0 ); /* 0: C1 /
AddMSAtom( 6, "C", 0x00909090, 14.0, -56.0, -14.0,  0.0, 0 ); /* 1: C2 /
AddMSAtom( 6, "C", 0x00909090, 14.0,   0.0,  14.0,  0.0, 0 ); /* 2: C3 /
AddMSAtom( 6, "C", 0x00909090, 14.0,  56.0, -14.0,  0.0, 1 ); /* 3: C4 /
AddMSAtom( 6, "C", 0x00909090, 14.0, 112.0,  14.0,  0.0, 1 ); /* 4: C5 */
AddMSBond( 0, 1, 1, 0 ); AddMSBond( 1, 2, 1, 2 );
AddMSBond( 2, 3, 1, 1 ); AddMSBond( 3, 4, 1, 3 );
AddMSPeak( 72, 14.0, 1, 0, 0, 0, "m/z = 72: [C5H12]+. Molecular Ion (M+.)", "Weak alkane molecular ion (14% intensity)" );
AddMSPeak( 57, 16.0, 0, 0, 3, 0, "m/z = 57: [C4H9]+ Butyl Cation (M - 15)", "Loss of terminal methyl radical (.CH3)" );
AddMSPeak( 43, 100.0, 0, 1, 1, 0, "m/z = 43: [C3H7]+ Propyl Cation (Base Peak, 100%)", "C3-C4 cleavage -> stable secondary propyl cation" );
AddMSPeak( 29, 58.0, 0, 0, 2, 1, "m/z = 29: [C2H5]+ Ethyl Cation", "C2-C3 backbone cleavage (29 Da)" );
} else if( (!strcasecmp(key, "pdb") || !strcmp(key, "5")) && Database )
{   Chain __far *ch;
Group __far *gr;
Atom __far *ap;
int nRes = 0, nAtoms = 0;
for( ch = Database->clist; ch; ch = ch->cnext )
for( gr = ch->glist; gr; gr = gr->gnext )
{   nRes++;
for( ap = gr->alist; ap; ap = ap->anext ) nAtoms++;
}
snprintf( MSMolTitle, sizeof(MSMolTitle), "Loaded PDB Peptide Fragmentation (Residues:%d, Atoms:%d)", nRes, nAtoms );
AddMSAtom( 7, "N", 0x003B82F6, 14.5, -96.0, -12.0,  0.0, 0 ); /* 0: N /
AddMSAtom( 6, "C", 0x00909090, 14.0, -40.0,  14.0,  0.0, 0 ); /* 1: Ca /
AddMSAtom( 6, "C", 0x00909090, 14.5,  16.0, -10.0,  0.0, 0 ); /* 2: C=O /
AddMSAtom( 8, "O", 0x00EF4444, 14.5,  16.0, -64.0,  0.0, 0 ); /* 3: =O /
AddMSAtom( 7, "N", 0x003B82F6, 14.5,  74.0,  14.0,  0.0, 1 ); /* 4: N' /
AddMSAtom( 6, "C", 0x00909090, 14.0, 128.0, -12.0,  0.0, 1 ); /* 5: Ca' */
AddMSBond( 0, 1, 1, 0 ); AddMSBond( 1, 2, 1, 2 ); AddMSBond( 2, 3, 2, 0 );
AddMSBond( 2, 4, 1, 1 ); AddMSBond( 4, 5, 1, 0 );
AddMSPeak( 186, 42.0, 1, 0, 0, 0, "m/z = 186: [M + H]+ Intact Dipeptide Ion", "Soft ESI / MALDI protonated molecular ion" );
AddMSPeak( 114, 100.0, 0, 1, 1, 0, "m/z = 114: b-Ion [H2N-CHR-C=O]+ (Base Peak)", "Peptide amide C-N bond cleavage (b-series ion)" );
AddMSPeak(  86, 68.0, 0, 0, 2, 0, "m/z = 86: a-Ion / Immonium Ion [H2N=CHR]+", "Loss of CO (28 Da) from b-ion (Ca - C=O cleavage)" );
AddMSPeak(  73, 54.0, 0, 0, 1, 1, "m/z = 73: y-Ion C-Terminal Fragment", "Charge retained on C-terminal amine fragment" );
} else if( strcasecmp(key, "ethanol") && strcmp(key, "1") && BuildAlgorithmicMSFromFormula(key) )
{   /* Bygd algoritmisk fra brukerens formel /
} else
{   / Standard: Etanol (CH3-CH2-OH, M = 46 g/mol) /
snprintf( MSMolTitle, sizeof(MSMolTitle), "Ethanol (CH3-CH2-OH, M = 46 g/mol) - Alpha Cleavage" );
AddMSAtom( 6, "C", 0x00909090, 14.0, -64.0,  12.0,  0.0, 0 ); /* 0: CH3 /
AddMSAtom( 6, "C", 0x00909090, 14.0,   6.0, -12.0,  0.0, 1 ); /* 1: CH2 /
AddMSAtom( 8, "O", 0x00EF4444, 15.0,  72.0,  16.0,  0.0, 1 ); /* 2: O /
AddMSAtom( 1, "H", 0x00F8FAFC,  9.5, 114.0, -14.0,  0.0, 1 ); /* 3: H(O) /
AddMSAtom( 1, "H", 0x00F8FAFC,  9.5,-102.0, -16.0, 24.0, 0 ); /* 4: H(CH3) /
AddMSAtom( 1, "H", 0x00F8FAFC,  9.5, -96.0,  46.0,-24.0, 0 ); /* 5: H(CH3) /
AddMSAtom( 1, "H", 0x00F8FAFC,  9.5, -58.0,  48.0, 28.0, 0 ); /* 6: H(CH3) /
AddMSAtom( 1, "H", 0x00F8FAFC,  9.5,   6.0, -52.0, 26.0, 1 ); /* 7: H(CH2) /
AddMSAtom( 1, "H", 0x00F8FAFC,  9.5,   6.0, -52.0,-26.0, 1 ); /* 8: H(CH2) */
AddMSBond( 0, 1, 1, 1 ); AddMSBond( 1, 2, 1, 3 ); AddMSBond( 2, 3, 1, 2 );
AddMSBond( 0, 4, 1, 0 ); AddMSBond( 0, 5, 1, 0 ); AddMSBond( 0, 6, 1, 0 );
AddMSBond( 1, 7, 1, 0 ); AddMSBond( 1, 8, 1, 0 );
AddMSPeak( 46, 22.0, 1, 0, 0, 0, "m/z = 46: [CH3CH2OH]+. Molecular Ion (M+.)", "Intact alcohol radical cation (22% intensity)" );
AddMSPeak( 45, 52.0, 0, 0, 2, 0, "m/z = 45: [CH3CH=OH]+ (M - 1)", "Alpha-cleavage losing a hydrogen atom (.H, 1 Da)" );
AddMSPeak( 31, 100.0, 0, 1, 1, 1, "m/z = 31: [CH2=OH]+ Oxocarbenium (Base Peak, 100%)", "Alpha C-C cleavage losing .CH3 (15 Da) -> Base Peak!" );
AddMSPeak( 29, 34.0, 0, 0, 3, 0, "m/z = 29: [C2H5]+ Ethyl Cation (M - 17)", "C-O cleavage losing hydroxyl radical (.OH, 17 Da)" );
}
}
int StartMSSimulation( const char *arg )
{
const char *p = arg ? arg : "";
while( *p && isspace((unsigned char)*p) ) p++;
SetupMSPreset( *p ? p : "ethanol" );
MSPhase = 0.0;
MSZoom = 1.0;
MSRotX = 0.22;
MSRotY = 0.0;
MSPaused = 0;
ResetAll3DViews();
MSViewActive = 1;
ActiveMenu = -1;
snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(263), MSMolTitle );
return 1;
}
void OpenMSDialog(void)
{
FILE *fp = NULL;
char scriptPath[600];
char choice[160] = "";
char cmd[800];
const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";
GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
snprintf( cmd, sizeof(cmd), "python \"%s\" --ms-builder --lang \"%s\"", scriptPath, lf );
#else
snprintf( cmd, sizeof(cmd), "python3 \"%s\" --ms-builder --lang \"%s\"", scriptPath, lf );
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
{   StartMSSimulation( choice );
TransferImage();
}
}

static void ProjectMS3D( double x, double y, double z, int cx, int cy, double scale,
                         int *sx, int *sy )
{
    double cy_rot = cos(MSRotY), sy_rot = sin(MSRotY);
    double cx_rot = cos(MSRotX), sx_rot = sin(MSRotX);
    double x1 = x * cy_rot + z * sy_rot;
    double z1 = -x * sy_rot + z * cy_rot;
    double y2 = y * cx_rot - z1 * sx_rot;
    double z2 = y * sx_rot + z1 * cx_rot;
    double persp = 700.0 / (700.0 + z2);

    *sx = cx + (int)(x1 * scale * persp);
    *sy = cy + (int)(y2 * scale * persp);
}

static void DrawMSSphere( int cx, int cy, int rad, Pixel baseCol )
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

void DrawMSSimulator(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int cx = (int)(XRange * 0.27);
    int cy = (topY + botY) / 2;
    double scale = (fmin(XRange * 0.48, botY - topY) / 360.0) * MSZoom;
    const MSPeakInfo *pk = (NumMSPeaks > 0) ? &MSPeaks[MSSelectedPeak % NumMSPeaks] : NULL;
    double splitCycle = 0.5 - 0.5 * cos( MSPhase * 1.4 ); /* 0 = samlet, 1 = fragmentert */
    double sepDist = (pk && pk->cleaveId > 0) ? (46.0 * splitCycle) : 0.0;
    double curX[MAX_MS_ATOMS], curY[MAX_MS_ATOMS], curZ[MAX_MS_ATOMS];
    int i, s;

    FillRectBuffer( 0, topY, XRange, botY - topY, 0x00070D19 );

    /* 0. Tegn 70 eV elektronstrale (e-) som treffer molekylet */
    {   int beamY = cy - 72;
        int bx;
        for( bx = 24; bx < cx + 55; bx += 4 )
            FillRectBuffer( bx, beamY, 2, 2, 0x0038BDF8 );
        int ePos = 24 + ((int)(MSPhase * 42.0) % (cx + 30));
        DrawMSSphere( ePos, beamY, 4, 0x0038BDF8 );
        SetFontSize( 9 );
        DrawBoldText( 24, beamY - 12, "70 eV Electron Beam (e-)", 4 );
    }

    /* Bestem hvilke atomer som tilhorer Fragment A (venstre) vs Fragment B (hoyre) ut fra valgt bruddbinding */
    int atomSide[MAX_MS_ATOMS];
    for( i = 0; i < NumMSAtoms; i++ ) atomSide[i] = MSAtoms[i].fragSide;

    if( pk && pk->cleaveId > 0 )
    {   int bIdx, cutA = -1, cutB = -1;
        for( bIdx = 0; bIdx < NumMSBonds; bIdx++ )
        {   if( MSBonds[bIdx].cleaveGroup == pk->cleaveId )
            {   cutA = MSBonds[bIdx].a;
                cutB = MSBonds[bIdx].b;
                break;
            }
        }
        if( cutA >= 0 && cutB >= 0 )
        {   /* BFS fra cutA uten a krysse bruddbindingen(e) med samme cleaveId */
            int vis[MAX_MS_ATOMS] = {0}, q[MAX_MS_ATOMS], qh = 0, qt = 0;
            vis[cutA] = 1;
            q[qt++] = cutA;
            while( qh < qt )
            {   int u = q[qh++];
                for( bIdx = 0; bIdx < NumMSBonds; bIdx++ )
                {   if( MSBonds[bIdx].cleaveGroup == pk->cleaveId ) continue;
                    int v = -1;
                    if( MSBonds[bIdx].a == u ) v = MSBonds[bIdx].b;
                    else if( MSBonds[bIdx].b == u ) v = MSBonds[bIdx].a;
                    if( v >= 0 && !vis[v] )
                    {   vis[v] = 1;
                        q[qt++] = v;
                    }
                }
            }
            for( i = 0; i < NumMSAtoms; i++ )
                atomSide[i] = vis[i] ? 0 : 1;
        }
    }

    /* Beregn 3D-posisjoner med tydelig fragmentseparasjon og rekylbevegelse */
    double dynSep = (pk && pk->cleaveId > 0) ? (64.0 * splitCycle) : (6.0 * sin(MSPhase * 2.5));
    for( i = 0; i < NumMSAtoms; i++ )
    {   double dir = (atomSide[i] == 0) ? -1.0 : 1.0;
        double jitter = sin( MSPhase * 3.2 + i ) * 2.5;
        curX[i] = MSAtoms[i].bx + dir * dynSep + jitter;
        curY[i] = MSAtoms[i].by + dir * (dynSep * 0.28) + cos( MSPhase * 2.8 + i ) * 2.0;
        curZ[i] = MSAtoms[i].bz + dir * (dynSep * 0.15);
    }

    /* 1. Tegn bindinger (eller rod bruddlinje nar bindingen spaltes) */
    for( i = 0; i < NumMSBonds; i++ )
    {   int a = MSBonds[i].a, b = MSBonds[i].b;
        int isBroken = (pk && pk->cleaveId > 0 && MSBonds[i].cleaveGroup == pk->cleaveId);
        int x1, y1, x2, y2, ord;

        ProjectMS3D( curX[a], curY[a], curZ[a], cx, cy, scale, &x1, &y1 );
        ProjectMS3D( curX[b], curY[b], curZ[b], cx, cy, scale, &x2, &y2 );

        if( isBroken && splitCycle > 0.35 )
        {   /* Stiplet rod bruddlinje */
            for( s = 0; s <= 24; s += 3 )
            {   double f = (double)s / 24.0;
                FillRectBuffer( x1 + (int)((x2 - x1) * f) - 1, y1 + (int)((y2 - y1) * f) - 1, 3, 3, 0x00EF4444 );
            }
        } else
        {   Pixel bcol = isBroken ? 0x00F59E0B : 0x0094A3B8;
            for( s = 0; s <= 28; s++ )
            {   double f = (double)s / 28.0;
                int px = x1 + (int)((x2 - x1) * f);
                int py = y1 + (int)((y2 - y1) * f);
                for( ord = 0; ord < MSBonds[i].order; ord++ )
                {   int off = (ord - (MSBonds[i].order - 1) / 2) * 5;
                    FillRectBuffer( px - 1, py + off - 1, 3, 3, bcol );
                }
            }
        }
    }

    /* 2. Tegn atomer: gullglod pa det ladede fragmentionet (+), dempet pa noytralt radikal */
    for( i = 0; i < NumMSAtoms; i++ )
    {   int sx, sy;
        int isCharged = (!pk || pk->cleaveId == 0 || atomSide[i] == pk->chargedSide);
        int rad = (int)(MSAtoms[i].radius * scale);

        ProjectMS3D( curX[i], curY[i], curZ[i], cx, cy, scale, &sx, &sy );
        if( isCharged )
            DrawMSSphere( sx, sy, rad + 5, 0x00FACC15 );
        DrawMSSphere( sx, sy, rad, isCharged ? MSAtoms[i].col : 0x00475569 );
        SetFontSize( 10 );
        DrawBoldText( sx - 4, sy + 4, MSAtoms[i].sym, 4 );
    }

    /* 3. Tegn Massespektrum (m/z stolpediagram 0..100% intensitet) pa hoyre side */
    {   int boxW = (int)(XRange * 0.46);
        int boxH = botY - topY - 110;
        int bx = XRange - boxW - 18;
        int by = topY + 22;

        if( boxW > 260 && boxH > 190 )
        {   int gx0 = bx + 42, gx1 = bx + boxW - 22;
            int gyTop = by + 56, gyBot = by + boxH - 36;
            int gW = gx1 - gx0, gH = gyBot - gyTop;
            int maxMz = 100, k;

            for( k = 0; k < NumMSPeaks; k++ )
                if( MSPeaks[k].mz + 15 > maxMz ) maxMz = MSPeaks[k].mz + 15;

            FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 3, 0x00F59E0B );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

            /* Akser */
            FillRectBuffer( gx0, gyTop, 2, gH, 0x0064748B );
            FillRectBuffer( gx0, gyBot, gW, 2, 0x0064748B );

            SetFontSize( 9 );
            DrawBoldText( bx + 6, gyTop + 8, "100%", 4 );
            DrawBoldText( bx + 10, (gyTop + gyBot) / 2, "50%", 4 );
            DrawBoldText( bx + 14, gyBot, "0%", 4 );
            DrawBoldText( gx0, gyBot + 14, "0", 4 );
            DrawBoldText( gx1 - 24, gyBot + 14, "m/z", 4 );

            /* Tegn m/z-stolper */
            for( k = 0; k < NumMSPeaks; k++ )
            {   int ppx = gx0 + (int)(((double)MSPeaks[k].mz / (double)maxMz) * (gW - 16));
                int barH = (int)((MSPeaks[k].relInt / 100.0) * (gH - 18));
                int ppy = gyBot - barH;
                int isSel = (k == (MSSelectedPeak % NumMSPeaks));
                Pixel barCol = isSel ? 0x00FACC15 : (MSPeaks[k].isMolIon ? 0x00EF4444 : 0x0038BDF8);
                char mzBuf[24];

                {   int dynH = isSel ? (int)(barH * (0.86 + 0.14 * splitCycle)) : barH;
                    int dynY = gyBot - dynH;
                    FillRectBuffer( ppx - (isSel ? 3 : 2), dynY, isSel ? 7 : 5, dynH, barCol );
                    if( isSel )
                        DrawMSSphere( ppx, dynY, 5, 0x00FACC15 );
                    snprintf( mzBuf, sizeof(mzBuf), "%d%s", MSPeaks[k].mz, MSPeaks[k].isMolIon ? " (M+.)" : "" );
                    DrawBoldText( ppx - 10, dynY - 8, mzBuf, 4 );
                }
            }

            if( pk )
            {   SetFontSize( 11 );
                DrawBoldText( bx + 12, by + 18, pk->label, 4 );
                SetFontSize( 10 );
                DrawBoldText( bx + 12, by + 36, pk->mechDesc, 4 );
            }
        }
    }

    /* 4. Topp- og bunntekst */
    SetFontSize( 11 );
    DrawBoldText( 16, topY + 14, TR(266), 4 );

    SetFontSize( 12 );
    DrawBoldText( 16, botY - 42, MSMolTitle, 4 );

    SetFontSize( 10 );
    DrawBoldText( 16, botY - 20, TR(267), 4 );
}

int HandleMSGraphClick( int mx, int my )
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int boxW = (int)(XRange * 0.46);
    int boxH = botY - topY - 110;
    int bx = XRange - boxW - 18;
    int by = topY + 22;
    int gx0 = bx + 42, gx1 = bx + boxW - 22;
    int gyTop = by + 56, gyBot = by + boxH - 36;
    int maxMz = 100, k, best = -1, bestDist = 9999;

    if( NumMSPeaks <= 0 || mx < gx0 || mx > gx1 || my < gyTop - 16 || my > gyBot + 16 )
        return 0;

    for( k = 0; k < NumMSPeaks; k++ )
        if( MSPeaks[k].mz + 15 > maxMz ) maxMz = MSPeaks[k].mz + 15;

    for( k = 0; k < NumMSPeaks; k++ )
    {   int ppx = gx0 + (int)(((double)MSPeaks[k].mz / (double)maxMz) * (gx1 - gx0 - 16));
        int d = abs( mx - ppx );
        if( d < bestDist ) { bestDist = d; best = k; }
    }
    if( best >= 0 )
    {   MSSelectedPeak = best;
        MSPhase = 0.2;
        return 1;
    }
    return 0;
}
