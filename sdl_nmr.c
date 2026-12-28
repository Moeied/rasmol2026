#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "rasmol.h"
#include "sdl_gui.h"

extern void ResetAll3DViews(void);
extern int LookupElementInfo( const char *sym, const char **outSym, double *outEneg );

int NMRViewActive = 0;
double NMRPhase = 0.0;
double NMRZoom = 1.0;
double NMRRotX = 0.22;
double NMRRotY = 0.0;
int NMRPaused = 0;
int NMRSelectedPeak = 0;
int NMRCarbonMode = 0; /* 0 = 1H-NMR (0..12 ppm), 1 = 13C-NMR (0..220 ppm) */

#define MAX_NMR_ATOMS 20
#define MAX_NMR_BONDS 24
#define MAX_NMR_PEAKS 8

typedef struct {
    int z;
    const char *sym;
    Pixel col;
    double radius;
    double bx, by, bz;
    int hGroup; /* Hvilket 1H-signal atomet tilhorer (-1 hvis ingen) */
    int cGroup; /* Hvilket 13C-signal atomet tilhorer (-1 hvis ingen) */
} NMRAtomNode;

typedef struct {
    int a, b;
    int order;
} NMRBondEdge;

typedef struct {
    double ppm;          /* Kjemisk skift i ppm */
    int multiplicity;    /* 1=s, 2=d, 3=t, 4=q, 5=m */
    int integralH;       /* Antall H (eller C i 13C) */
    double jHz;          /* Koblingskonstant i Hz (f.eks. 7.0 Hz) */
    int groupId;         /* Matcher atomets hGroup / cGroup */
    int neighborGroupId; /* Nabogruppe som gir splitting (-1 hvis singlett) */
    char label[80];
    char splitDesc[80];
} NMRPeakInfo;

static NMRAtomNode NMRAtoms[MAX_NMR_ATOMS];
static int NumNMRAtoms = 0;
static NMRBondEdge NMRBonds[MAX_NMR_BONDS];
static int NumNMRBonds = 0;

static NMRPeakInfo HPeaks[MAX_NMR_PEAKS];
static int NumHPeaks = 0;
static NMRPeakInfo CPeaks[MAX_NMR_PEAKS];
static int NumCPeaks = 0;

static char NMRMolTitle[160] = "Ethanol (CH3-CH2-OH) - Classic 1H & 13C NMR";

static void AddNMRAtom( int z, const char *sym, Pixel col, double rad,
                        double x, double y, double zpos, int hGrp, int cGrp )
{
    if( NumNMRAtoms >= MAX_NMR_ATOMS ) return;
    NMRAtoms[NumNMRAtoms].z = z;
    NMRAtoms[NumNMRAtoms].sym = sym;
    NMRAtoms[NumNMRAtoms].col = col;
    NMRAtoms[NumNMRAtoms].radius = rad;
    NMRAtoms[NumNMRAtoms].bx = x;
    NMRAtoms[NumNMRAtoms].by = y;
    NMRAtoms[NumNMRAtoms].bz = zpos;
    NMRAtoms[NumNMRAtoms].hGroup = hGrp;
    NMRAtoms[NumNMRAtoms].cGroup = cGrp;
    NumNMRAtoms++;
}

static void AddNMRBond( int a, int b, int order )
{
    if( NumNMRBonds >= MAX_NMR_BONDS ) return;
    NMRBonds[NumNMRBonds].a = a;
    NMRBonds[NumNMRBonds].b = b;
    NMRBonds[NumNMRBonds].order = order;
    NumNMRBonds++;
}

static void AddHPeak( double ppm, int mult, int integ, double jHz, int grp, int nbr,
                      const char *lbl, const char *desc )
{
    if( NumHPeaks >= MAX_NMR_PEAKS ) return;
    HPeaks[NumHPeaks].ppm = ppm;
    HPeaks[NumHPeaks].multiplicity = mult;
    HPeaks[NumHPeaks].integralH = integ;
    HPeaks[NumHPeaks].jHz = jHz;
    HPeaks[NumHPeaks].groupId = grp;
    HPeaks[NumHPeaks].neighborGroupId = nbr;
    strncpy( HPeaks[NumHPeaks].label, lbl, 79 );
    HPeaks[NumHPeaks].label[79] = '\0';
    strncpy( HPeaks[NumHPeaks].splitDesc, desc, 79 );
    HPeaks[NumHPeaks].splitDesc[79] = '\0';
    NumHPeaks++;
}

static void AddCPeak( double ppm, int integ, int grp, const char *lbl, const char *desc )
{
    if( NumCPeaks >= MAX_NMR_PEAKS ) return;
    CPeaks[NumCPeaks].ppm = ppm;
    CPeaks[NumCPeaks].multiplicity = 1;
    CPeaks[NumCPeaks].integralH = integ;
    CPeaks[NumCPeaks].jHz = 0.0;
    CPeaks[NumCPeaks].groupId = grp;
    CPeaks[NumCPeaks].neighborGroupId = -1;
    strncpy( CPeaks[NumCPeaks].label, lbl, 79 );
    CPeaks[NumCPeaks].label[79] = '\0';
    strncpy( CPeaks[NumCPeaks].splitDesc, desc, 79 );
    CPeaks[NumCPeaks].splitDesc[79] = '\0';
    NumCPeaks++;
}

static int BuildAlgorithmicNMRFromFormula( const char *formula )
{
    const char *p = formula;
    int zList[MAX_NMR_ATOMS], nTotal = 0;
    int nC = 0, nH = 0, nO = 0, nN = 0, nHal = 0;
    int hasCOOH = (strstr(formula, "COOH") != NULL || strstr(formula, "cooh") != NULL);
    int hasCHO  = (!hasCOOH && (strstr(formula, "CHO") != NULL || strstr(formula, "cho") != NULL));
    int hasOH   = (!hasCOOH && (strstr(formula, "OH") != NULL || strstr(formula, "oh") != NULL));
    int hasArom = (nC >= 6 && strstr(formula, "C6H5") != NULL);
    int i, heavyIdx[MAX_NMR_ATOMS], nHeavy = 0, lightIdx[MAX_NMR_ATOMS], nLight = 0;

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
        for( i = 0; i < cnt && nTotal < MAX_NMR_ATOMS; i++ )
        {   zList[nTotal++] = z;
            if( z == 6 ) nC++;
            else if( z == 1 ) nH++;
            else if( z == 8 ) nO++;
            else if( z == 7 ) nN++;
            else if( z == 9 || z == 17 || z == 35 || z == 53 ) nHal++;
        }
    }
    if( nTotal < 2 || (nH == 0 && nC == 0) ) return 0;
    if( nC >= 6 && nH <= nC + 2 ) hasArom = 1;

    NumNMRAtoms = 0;
    NumNMRBonds = 0;
    NumHPeaks = 0;
    NumCPeaks = 0;
    NMRSelectedPeak = 0;

    snprintf( NMRMolTitle, sizeof(NMRMolTitle), "Custom NMR Analysis: %s (1H: %d, 13C: %d)", formula, nH, nC );

    for( i = 0; i < nTotal; i++ )
    {   int z = zList[i];
        Pixel col = (z == 1) ? 0x00F8FAFC : (z == 6) ? 0x00909090 : (z == 7) ? 0x003B82F6 :
                    (z == 8) ? 0x00EF4444 : 0x0022C55E;
        const char *s = (z == 1) ? "H" : (z == 6) ? "C" : (z == 7) ? "N" :
                        (z == 8) ? "O" : "X";
        double rad = (z == 1) ? 9.5 : 14.5;
        AddNMRAtom( z, s, col, rad, 0.0, 0.0, 0.0, -1, -1 );
        if( z == 1 ) lightIdx[nLight++] = i;
        else heavyIdx[nHeavy++] = i;
    }

    if( nHeavy == 0 )
    {   for( i = 0; i < nLight; i++ ) heavyIdx[nHeavy++] = lightIdx[i];
        nLight = 0;
    }

    int cSeen = 0;
    for( i = 0; i < nHeavy; i++ )
    {   double hx = (nHeavy == 1) ? 0.0 : (-((nHeavy - 1) * 32.0) + i * 64.0);
        double hy = (nHeavy > 2 && (i % 2 == 1)) ? -16.0 : ((nHeavy > 2) ? 14.0 : 0.0);
        NMRAtoms[heavyIdx[i]].bx = hx;
        NMRAtoms[heavyIdx[i]].by = hy;
        if( NMRAtoms[heavyIdx[i]].z == 6 )
            NMRAtoms[heavyIdx[i]].cGroup = (cSeen < 3) ? cSeen++ : 2;
        if( i > 0 )
            AddNMRBond( heavyIdx[i - 1], heavyIdx[i], (hasCOOH || hasCHO) && i == nHeavy - 1 ? 2 : 1 );
    }

    for( i = 0; i < nLight; i++ )
    {   int host = heavyIdx[i % nHeavy];
        int slot = i / nHeavy;
        double ang = 0.95 + slot * 1.45 + (i % 2 == 0 ? 0.0 : 3.14159);
        NMRAtoms[lightIdx[i]].bx = NMRAtoms[host].bx + cos(ang) * 50.0;
        NMRAtoms[lightIdx[i]].by = NMRAtoms[host].by + sin(ang) * 50.0;
        NMRAtoms[lightIdx[i]].bz = ((i % 2 == 0) ? 18.0 : -18.0);
        NMRAtoms[lightIdx[i]].hGroup = (i == 0 && (hasCOOH || hasCHO || hasOH)) ? 0 : ((i % 2 == 0) ? 1 : 2);
        AddNMRBond( host, lightIdx[i], 1 );
    }

    /* Generer 1H-NMR signaler ut fra funksjonelle grupper */
    if( hasCOOH )
    {   AddHPeak( 11.40, 1, 1, 0.0, 0, -1, "11.4 ppm: -COOH Carboxylic Proton (Singlet)", "Broad singlet (1H) - Strongly deshielded by C=O & -OH" );
        if( nH > 1 )
            AddHPeak( 2.10, (nC >= 3) ? 4 : 1, nH - 1, 7.1, 1, 2, "2.1 ppm: Alpha-CHn Next to C=O", "Deshielded by adjacent carbonyl group" );
        if( nC >= 3 && nH >= 4 )
            AddHPeak( 1.12, 3, 3, 7.1, 2, 1, "1.1 ppm: Terminal -CH3 (Triplet)", "n+1 rule: 2 neighbor H -> Triplet (3H)" );
    } else if( hasCHO )
    {   AddHPeak( 9.75, (nH > 1) ? 4 : 1, 1, 2.8, 0, 1, "9.75 ppm: -CHO Aldehyde Proton", "Strongly deshielded by C=O anisotropy (1H)" );
        if( nH > 1 )
            AddHPeak( 2.20, 2, nH - 1, 2.8, 1, 0, "2.20 ppm: Alpha-CHn Next to -CHO (Doublet)", "Split by 1 aldehyde proton (n+1 = 2)" );
    } else if( hasArom )
    {   AddHPeak( 7.26, 5, (nH >= 5) ? 5 : nH, 7.5, 1, -1, "7.26 ppm: Aromatic Ring Protons (Multiplet)", "Ring-current deshielding (sp2 C-H)" );
        if( nC >= 7 && nH > 5 )
            AddHPeak( 2.34, 1, nH - 5, 0.0, 2, -1, "2.34 ppm: Benzylic -CH3 (Singlet)", "Benzylic protons attached to aromatic ring" );
    } else
    {   if( hasOH || (nO > 0 && nH > 0) )
            AddHPeak( 3.80, 1, 1, 0.0, 0, -1, "3.80 ppm: -OH / -OCHn Deshielded Proton", "Electronegative oxygen pulls electron density" );
        if( nHal > 0 && nH > 0 )
            AddHPeak( 3.45, (nC >= 2) ? 4 : 1, (nH >= 2) ? 2 : nH, 6.8, 1, 2, "3.45 ppm: -CH2-X Halogen-Adjacent Protons", "Deshielded by electronegative halogen (-X)" );
        else if( nN > 0 && nH > 0 )
            AddHPeak( 2.65, 1, (nH >= 2) ? 2 : nH, 0.0, 1, -1, "2.65 ppm: -NH / Alpha-CH Next to N", "Moderately deshielded by nitrogen atom" );
        if( nC >= 1 && nH > 0 && NumHPeaks == 0 )
            AddHPeak( 1.25, (nC >= 2 && nH >= 4) ? 3 : 1, nH, 7.0, 1, 2, "1.25 ppm: Aliphatic C-H Protons (sp3)", "Shielded alkyl protons in high magnetic field" );
        if( nC >= 2 && nH >= 4 && NumHPeaks == 1 )
            AddHPeak( 0.95, 3, (nH >= 3) ? 3 : 1, 7.0, 2, 1, "0.95 ppm: Terminal -CH3 Methyl (Triplet)", "n+1 rule: 2 neighbor H -> Triplet" );
    }

    if( NumHPeaks == 0 )
        AddHPeak( 1.50, 1, nH > 0 ? nH : 1, 0.0, 1, -1, "1.50 ppm: Equivalent Proton Signal (Singlet)", "All protons chemically equivalent (no splitting)" );

    /* Generer 13C-NMR signaler */
    if( hasCOOH || hasCHO )
AddCPeak( hasCOOH ? 176.0 : 201.0, 1, 0, hasCOOH ? "176 ppm: C=O Carboxylic Carbon" : "201 ppm: C=O Aldehyde Carbon", "Strongly deshielded sp2 carbonyl carbon" );
if( hasArom )
AddCPeak( 128.5, 6, 0, "128.5 ppm: Aromatic sp2 Ring Carbons", "Characteristic aromatic region (120 - 140 ppm)" );
if( (hasOH || nO > 0) && !hasCOOH && !hasCHO && nC > 0 )
AddCPeak( 61.0, 1, 0, "61.0 ppm: C-O Alcohol / Ether Carbon", "Deshielded by C-O single bond (50 - 75 ppm)" );
if( nHal > 0 && nC > 0 )
AddCPeak( 34.0, 1, 0, "34.0 ppm: C-X Carbon-Halogen Bond", "Moderately deshielded sp3 carbon" );
if( nC > 0 && NumCPeaks < 3 )
AddCPeak( 18.5, nC, (NumCPeaks > 0) ? 1 : 0, "18.5 ppm: Aliphatic sp3 Carbon (-CH3 / -CH2-)", "Shielded alkyl carbon region (10 - 35 ppm)" );
if( NumCPeaks == 0 )
AddCPeak( 25.0, 1, 0, "25.0 ppm: Carbon Signal", "13C broadband-decoupled singlet" );
return 1;
}
static void SetupNMRPreset( const char *key )
{
NumNMRAtoms = 0;
NumNMRBonds = 0;
NumHPeaks = 0;
NumCPeaks = 0;
NMRSelectedPeak = 0;
if( !strcasecmp(key, "ethyl_acetate") || !strcasecmp(key, "ester") || !strcmp(key, "2") )
{   snprintf( NMRMolTitle, sizeof(NMRMolTitle), "Ethyl Acetate (CH3-C(=O)-O-CH2-CH3) - Classic Splitting" );
AddNMRAtom( 6, "C", 0x00909090, 14.0, -90.0,  10.0,  0.0, 0, 0 ); /* 0: CH3-C=O /
AddNMRAtom( 6, "C", 0x00909090, 14.5, -32.0, -10.0,  0.0, -1, 1 ); /* 1: C=O /
AddNMRAtom( 8, "O", 0x00EF4444, 14.5, -32.0, -64.0,  0.0, -1, -1 ); /* 2: =O /
AddNMRAtom( 8, "O", 0x00EF4444, 14.5,  24.0,  14.0,  0.0, -1, -1 ); /* 3: -O- /
AddNMRAtom( 6, "C", 0x00909090, 14.0,  80.0, -10.0,  0.0, 1, 2 ); /* 4: -CH2- /
AddNMRAtom( 6, "C", 0x00909090, 14.0, 136.0,  14.0,  0.0, 2, 3 ); /* 5: -CH3 /
/ H-atomer /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.0, -128.0, -16.0,  22.0, 0, -1 ); /* 6 /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.0, -124.0,  42.0, -22.0, 0, -1 ); /* 7 /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.0,  -92.0,  45.0,  28.0, 0, -1 ); /* 8 /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.0,   80.0, -48.0,  26.0, 1, -1 ); /* 9 /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.0,   80.0, -48.0, -26.0, 1, -1 ); /* 10 /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.0,  174.0, -12.0,  20.0, 2, -1 ); /* 11 /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.0,  168.0,  46.0, -22.0, 2, -1 ); /* 12 /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.0,  136.0,  52.0,  26.0, 2, -1 ); /* 13 */
AddNMRBond( 0, 1, 1 ); AddNMRBond( 1, 2, 2 ); AddNMRBond( 1, 3, 1 );
AddNMRBond( 3, 4, 1 ); AddNMRBond( 4, 5, 1 );
AddNMRBond( 0, 6, 1 ); AddNMRBond( 0, 7, 1 ); AddNMRBond( 0, 8, 1 );
AddNMRBond( 4, 9, 1 ); AddNMRBond( 4, 10, 1 );
AddNMRBond( 5, 11, 1 ); AddNMRBond( 5, 12, 1 ); AddNMRBond( 5, 13, 1 );
AddHPeak( 4.12, 4, 2, 7.1, 1, 2, "4.12 ppm: -O-CH2- Methylene (Quartet, 2H)", "n+1 rule: 3 neighbor H on -CH3 -> Quartet (1:3:3:1)" );
AddHPeak( 2.04, 1, 3, 0.0, 0, -1, "2.04 ppm: CH3-C(=O)- Acetyl (Singlet, 3H)", "n+1 rule: 0 neighbor H -> Sharp Singlet (3H)" );
AddHPeak( 1.26, 3, 3, 7.1, 2, 1, "1.26 ppm: -CH2-CH3 Methyl (Triplet, 3H)", "n+1 rule: 2 neighbor H on -CH2- -> Triplet (1:2:1)" );
AddCPeak( 171.1, 1, 1, "171.1 ppm: C=O Ester Carbonyl", "Strongly deshielded ester carbon" );
AddCPeak(  60.4, 1, 2, "60.4 ppm: -O-CH2- Carbon", "Deshielded by single-bonded oxygen" );
AddCPeak(  21.0, 1, 0, "21.0 ppm: CH3-C(=O)- Carbon", "Alpha-methyl carbon next to C=O" );
AddCPeak(  14.2, 1, 3, "14.2 ppm: -CH2-CH3 Terminal Carbon", "Most shielded sp3 carbon" );
} else if( !strcasecmp(key, "bromoethane") || !strcasecmp(key, "ch3ch2br") || !strcmp(key, "3") )
{   snprintf( NMRMolTitle, sizeof(NMRMolTitle), "Bromoethane (CH3-CH2-Br) - Inductive Deshielding" );
AddNMRAtom( 6, "C", 0x00909090, 14.0, -52.0,  12.0,  0.0, 1, 1 );
AddNMRAtom( 6, "C", 0x00909090, 14.0,  16.0, -12.0,  0.0, 0, 0 );
AddNMRAtom( 35, "Br", 0x00B45309, 17.5, 86.0,  16.0,  0.0, -1, -1 );
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.5, -92.0, -16.0, 24.0, 1, -1 );
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.5, -86.0,  46.0,-24.0, 1, -1 );
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.5, -48.0,  48.0, 28.0, 1, -1 );
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.5,  16.0, -52.0, 28.0, 0, -1 );
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.5,  16.0, -52.0,-28.0, 0, -1 );
AddNMRBond( 0, 1, 1 ); AddNMRBond( 1, 2, 1 );
AddNMRBond( 0, 3, 1 ); AddNMRBond( 0, 4, 1 ); AddNMRBond( 0, 5, 1 );
AddNMRBond( 1, 6, 1 ); AddNMRBond( 1, 7, 1 );
AddHPeak( 3.43, 4, 2, 7.3, 0, 1, "3.43 ppm: -CH2-Br Protons (Quartet, 2H)", "3 neighbor H -> Quartet (1:3:3:1), deshielded by Br" );
AddHPeak( 1.68, 3, 3, 7.3, 1, 0, "1.68 ppm: CH3- Protons (Triplet, 3H)", "2 neighbor H -> Triplet (1:2:1)" );
AddCPeak( 27.5, 1, 0, "27.5 ppm: -CH2-Br Carbon", "Deshielded by bromine electronegativity" );
AddCPeak( 19.1, 1, 1, "19.1 ppm: CH3- Methyl Carbon", "Shielded aliphatic sp3 carbon" );
} else if( !strcasecmp(key, "benzene") || !strcasecmp(key, "c6h6") || !strcmp(key, "4") )
{   int k;
snprintf( NMRMolTitle, sizeof(NMRMolTitle), "Benzene (C6H6) - Aromatic Ring Current (D6h Symmetry)" );
for( k = 0; k < 6; k++ )
{   double a = k * 1.04719755;
AddNMRAtom( 6, "C", 0x00909090, 13.5, cos(a) * 58.0, sin(a) * 58.0, 0.0, 0, 0 );
AddNMRAtom( 1, "H", 0x00F8FAFC,  9.0, cos(a) * 104.0, sin(a) * 104.0, 0.0, 0, -1 );
AddNMRBond( k * 2, k * 2 + 1, 1 );
AddNMRBond( k * 2, ((k + 1) % 6) * 2, (k % 2 == 0) ? 2 : 1 );
}
AddHPeak( 7.34, 1, 6, 0.0, 0, -1, "7.34 ppm: 6 Equivalent Aromatic Protons (Singlet, 6H)", "All 6 H are symmetry-equivalent -> Single sharp peak!" );
AddCPeak( 128.4, 6, 0, "128.4 ppm: 6 Equivalent sp2 Carbons", "Single 13C resonance due to D6h symmetry" );
} else if( (!strcasecmp(key, "pdb") || !strcmp(key, "5")) && Database )
{   Chain __far *ch;
Group __far *gr;
Atom __far *ap;
int nC = 0, nN = 0, nO = 0, nAr = 0;
for( ch = Database->clist; ch; ch = ch->cnext )
for( gr = ch->glist; gr; gr = gr->gnext )
for( ap = gr->alist; ap; ap = ap->anext )
{   if( ap->elemno == 6 ) nC++;
else if( ap->elemno == 7 ) nN++;
else if( ap->elemno == 8 ) nO++;
if( gr->refno == 11 || gr->refno == 12 || gr->refno == 13 || gr->refno == 14 ) nAr++;
}
snprintf( NMRMolTitle, sizeof(NMRMolTitle), "Loaded PDB NMR Profile (C:%d, N:%d, O:%d)", nC, nN, nO );
AddNMRAtom( 6, "C", 0x00909090, 14.0, -56.0,  12.0,  0.0, 2, 2 ); /* 0: C-beta /
AddNMRAtom( 6, "C", 0x00909090, 14.0,   0.0, -12.0,  0.0, 1, 1 ); /* 1: C-alpha /
AddNMRAtom( 6, "C", 0x00909090, 14.5,  58.0,  10.0,  0.0, -1, 0 ); /* 2: C=O /
AddNMRAtom( 8, "O", 0x00EF4444, 14.5,  58.0, -48.0,  0.0, -1, -1 ); /* 3: =O /
AddNMRAtom( 7, "N", 0x003B82F6, 14.5, 112.0, -14.0,  0.0, 0, -1 ); /* 4: N-H /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.0,  148.0,  14.0,  0.0, 0, -1 ); /* 5: H(N) /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.0,    0.0, -52.0, 24.0, 1, 2 ); /* 6: H-alpha /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.0,  -94.0, -16.0, 22.0, 2, 1 ); /* 7: H-beta1 /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.0,  -88.0,  46.0,-22.0, 2, 1 ); /* 8: H-beta2 */
AddNMRBond( 0, 1, 1 ); AddNMRBond( 1, 2, 1 ); AddNMRBond( 2, 3, 2 );
AddNMRBond( 2, 4, 1 ); AddNMRBond( 4, 5, 1 ); AddNMRBond( 1, 6, 1 );
AddNMRBond( 0, 7, 1 ); AddNMRBond( 0, 8, 1 );
if( nN > 0 )
AddHPeak( 8.15, 2, 1, 7.8, 0, 1, "8.15 ppm: Amide Backbone -NH- (Doublet)", "Coupled to H-alpha proton (7.5 - 8.5 ppm)" );
if( nAr > 0 )
AddHPeak( 7.18, 5, 4, 7.5, 0, -1, "7.18 ppm: Aromatic Side-Chain Protons (Phe/Tyr/Trp)", "Ring current deshielded region" );
AddHPeak( 4.35, 4, 1, 6.8, 1, 2, "4.35 ppm: Alpha-CH Backbone Proton", "Deshielded between -NH- and -C=O" );
AddHPeak( 1.45, 3, 3, 7.0, 2, 1, "1.45 ppm: Aliphatic Side-Chain -CH2-/-CH3", "Shielded aliphatic region (0.8 - 2.5 ppm)" );
AddCPeak( 174.5, 1, 0, "174.5 ppm: Peptide Backbone C=O", "Amide carbonyl carbon" );
AddCPeak(  54.2, 1, 1, "54.2 ppm: Alpha-Carbon (C-alpha)", "Deshielded by adjacent nitrogen" );
AddCPeak(  24.8, 1, 2, "24.8 ppm: Aliphatic Side-Chain Carbons", "Shielded sp3 carbons" );
} else if( strcasecmp(key, "ethanol") && strcmp(key, "1") && BuildAlgorithmicNMRFromFormula(key) )
{   /* Bygd algoritmisk fra brukerens formel /
} else
{   / Standard: Etanol (CH3-CH2-OH) - Klassisk 1H & 13C NMR /
snprintf( NMRMolTitle, sizeof(NMRMolTitle), "Ethanol (CH3-CH2-OH) - Classic 1H & 13C NMR" );
AddNMRAtom( 6, "C", 0x00909090, 14.0, -56.0,  12.0,  0.0, 2, 1 ); /* 0: CH3 /
AddNMRAtom( 6, "C", 0x00909090, 14.0,  14.0, -12.0,  0.0, 1, 0 ); /* 1: CH2 /
AddNMRAtom( 8, "O", 0x00EF4444, 14.5,  78.0,  18.0,  0.0, 0, -1 ); /* 2: O /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.5,  118.0, -14.0,  0.0, 0, -1 ); /* 3: H(O) /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.5,  -94.0, -16.0, 24.0, 2, -1 ); /* 4: H(CH3) /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.5,  -88.0,  46.0,-24.0, 2, -1 ); /* 5: H(CH3) /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.5,  -52.0,  48.0, 28.0, 2, -1 ); /* 6: H(CH3) /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.5,   14.0, -52.0, 28.0, 1, -1 ); /* 7: H(CH2) /
AddNMRAtom( 1, "H", 0x00F8FAFC, 9.5,   14.0, -52.0,-28.0, 1, -1 ); /* 8: H(CH2) */
AddNMRBond( 0, 1, 1 ); AddNMRBond( 1, 2, 1 ); AddNMRBond( 2, 3, 1 );
AddNMRBond( 0, 4, 1 ); AddNMRBond( 0, 5, 1 ); AddNMRBond( 0, 6, 1 );
AddNMRBond( 1, 7, 1 ); AddNMRBond( 1, 8, 1 );
AddHPeak( 3.69, 4, 2, 7.0, 1, 2, "3.69 ppm: -CH2-OH Methylene (Quartet, 2H)", "n+1 rule: 3 neighbor H on -CH3 -> Quartet (1:3:3:1)" );
AddHPeak( 2.61, 1, 1, 0.0, 0, -1, "2.61 ppm: -OH Hydroxyl Proton (Singlet, 1H)", "Rapid proton exchange -> Broad Singlet (1H)" );
AddHPeak( 1.22, 3, 3, 7.0, 2, 1, "1.22 ppm: CH3- Methyl Protons (Triplet, 3H)", "n+1 rule: 2 neighbor H on -CH2- -> Triplet (1:2:1)" );
AddCPeak( 58.2, 1, 0, "58.2 ppm: -CH2-OH Carbon", "Deshielded by electronegative oxygen atom" );
AddCPeak( 18.4, 1, 1, "18.4 ppm: CH3- Methyl Carbon", "Shielded sp3 methyl carbon" );
}
}
int StartNMRSimulation( const char *arg )
{
const char *p = arg ? arg : "";
while( *p && isspace((unsigned char)*p) ) p++;
NMRCarbonMode = 0;
SetupNMRPreset( *p ? p : "ethanol" );
NMRPhase = 0.0;
NMRZoom = 1.0;
NMRRotX = 0.22;
NMRRotY = 0.0;
NMRPaused = 0;
ResetAll3DViews();
NMRViewActive = 1;
ActiveMenu = -1;
snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(251), NMRMolTitle );
return 1;
}
void OpenNMRDialog(void)
{
FILE *fp = NULL;
char scriptPath[600];
char choice[160] = "";
char cmd[800];
const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";
GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
snprintf( cmd, sizeof(cmd), "python \"%s\" --nmr-builder --lang \"%s\"", scriptPath, lf );
#else
snprintf( cmd, sizeof(cmd), "python3 \"%s\" --nmr-builder --lang \"%s\"", scriptPath, lf );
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
{   StartNMRSimulation( choice );
TransferImage();
}
}

static void ProjectNMR3D( double x, double y, double z, int cx, int cy, double scale,
                          int *sx, int *sy )
{
    double cy_rot = cos(NMRRotY), sy_rot = sin(NMRRotY);
    double cx_rot = cos(NMRRotX), sx_rot = sin(NMRRotX);
    double x1 = x * cy_rot + z * sy_rot;
    double z1 = -x * sy_rot + z * cy_rot;
    double y2 = y * cx_rot - z1 * sx_rot;
    double z2 = y * sx_rot + z1 * cx_rot;
    double persp = 700.0 / (700.0 + z2);

    *sx = cx + (int)(x1 * scale * persp);
    *sy = cy + (int)(y2 * scale * persp);
}

static void DrawNMRSphere( int cx, int cy, int rad, Pixel baseCol )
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

void DrawNMRSimulator(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int cx = (int)(XRange * 0.27);
    int cy = (topY + botY) / 2;
    double scale = (fmin(XRange * 0.48, botY - topY) / 360.0) * NMRZoom;
    int nPeaks = NMRCarbonMode ? NumCPeaks : NumHPeaks;
    const NMRPeakInfo *pk = (nPeaks > 0) ? (NMRCarbonMode ? &CPeaks[NMRSelectedPeak % nPeaks] : &HPeaks[NMRSelectedPeak % nPeaks]) : NULL;
    double pulse = 0.5 + 0.5 * sin( NMRPhase * 3.0 );
    int i, s;

    FillRectBuffer( 0, topY, XRange, botY - topY, 0x00070D19 );

    /* 0. Tegn ytre magnetfelt (B0) og innkommende RF-radiobolge i 3D */
    {   int fx, fy;
        for( fx = 36; fx <= (int)(XRange * 0.44); fx += 95 )
        {   for( fy = topY + 62; fy < botY - 64; fy += 18 )
                FillRectBuffer( fx, fy, 1, 8, 0x001E293B );
        }
        SetFontSize( 9 );
        DrawBoldText( 30, topY + 56, "B0 (Magnetic Field)", 4 );

        /* Oscillerende RF-radiobolge fra venstre mot molekylet */
        int rfY0 = cy + 68;
        int rx;
        for( rx = 24; rx < cx - 35; rx += 2 )
        {   int ry = rfY0 + (int)(sin((rx * 0.14) - NMRPhase * 4.5) * 10.0);
            FillRectBuffer( rx, ry, 2, 2, 0x00F59E0B );
        }
        DrawBoldText( 24, rfY0 - 16, "RF Pulse (300 MHz)", 4 );
    }

    /* 1. Tegn bindinger i 3D */
    for( i = 0; i < NumNMRBonds; i++ )
    {   int a = NMRBonds[i].a, b = NMRBonds[i].b;
        int x1, y1, x2, y2, ord;
        ProjectNMR3D( NMRAtoms[a].bx, NMRAtoms[a].by, NMRAtoms[a].bz, cx, cy, scale, &x1, &y1 );
        ProjectNMR3D( NMRAtoms[b].bx, NMRAtoms[b].by, NMRAtoms[b].bz, cx, cy, scale, &x2, &y2 );
        for( s = 0; s <= 28; s++ )
        {   double f = (double)s / 28.0;
            int px = x1 + (int)((x2 - x1) * f);
            int py = y1 + (int)((y2 - y1) * f);
            for( ord = 0; ord < NMRBonds[i].order; ord++ )
            {   int off = (ord - (NMRBonds[i].order - 1) / 2) * 5;
                FillRectBuffer( px - 1, py + off - 1, 3, 3, 0x0094A3B8 );
            }
        }
    }

    /* 2. Tegn atomer i 3D med gyllen resonansglod (valgt signal) og cyan naboglød (splitting) */
    for( i = 0; i < NumNMRAtoms; i++ )
    {   int sx, sy;
        int atomGrp = NMRCarbonMode ? NMRAtoms[i].cGroup : NMRAtoms[i].hGroup;
        int isResonating = (pk && atomGrp == pk->groupId &&
                            ((NMRCarbonMode && NMRAtoms[i].z == 6) || (!NMRCarbonMode && NMRAtoms[i].z == 1)));
        int isNeighbor   = (pk && !NMRCarbonMode && NMRAtoms[i].z == 1 && pk->neighborGroupId >= 0 && atomGrp == pk->neighborGroupId);
        int baseRad = (int)(NMRAtoms[i].radius * scale);

        ProjectNMR3D( NMRAtoms[i].bx, NMRAtoms[i].by, NMRAtoms[i].bz, cx, cy, scale, &sx, &sy );

        if( isResonating )
        {   int vx = sx + (int)(cos(NMRPhase * 2.4 + i) * (baseRad + 16));
            int vy = sy - (baseRad + 18) + (int)(sin(NMRPhase * 2.4 + i) * 5.0);
            int st;
            DrawNMRSphere( sx, sy, baseRad + 6 + (int)(5.0 * pulse), 0x00FACC15 );
            for( st = 0; st <= 16; st++ )
            {   double f = (double)st / 16.0;
                FillRectBuffer( sx + (int)((vx - sx) * f) - 1, sy + (int)((vy - sy) * f) - 1, 3, 3, 0x00FDE047 );
            }
            DrawNMRSphere( vx, vy, 4, 0x00FACC15 );
        } else if( isNeighbor )
            DrawNMRSphere( sx, sy, baseRad + 4 + (int)(3.0 * pulse), 0x0038BDF8 );

        DrawNMRSphere( sx, sy, baseRad, isResonating ? 0x00FDE047 : NMRAtoms[i].col );
        SetFontSize( 10 );
        DrawBoldText( sx - 4, sy + 4, NMRAtoms[i].sym, 4 );
    }

    /* 3. Tegn 1H / 13C NMR-Spektrum (hoyre til venstre: hoy ppm til TMS 0 ppm) */
    {   int boxW = (int)(XRange * 0.46);
        int boxH = botY - topY - 110;
        int bx = XRange - boxW - 18;
        int by = topY + 22;

        if( boxW > 260 && boxH > 190 )
        {   int gx0 = bx + 22, gx1 = bx + boxW - 22;
            int gyTop = by + 54, gyBot = by + boxH - 36;
            int gW = gx1 - gx0, gH = gyBot - gyTop;
            double maxPPM = NMRCarbonMode ? 220.0 : 12.0;
            int k, prevX = -1, prevY = -1, prevIntY = -1;
            double cumIntegral = 0.0, totalIntegral = 0.0;

            for( k = 0; k < nPeaks; k++ )
                totalIntegral += (double)(NMRCarbonMode ? CPeaks[k].integralH : HPeaks[k].integralH);
            if( totalIntegral < 1.0 ) totalIntegral = 1.0;

            FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 3, NMRCarbonMode ? 0x00A855F7 : 0x0010B981 );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

            /* Akse og ppm-skala (hoyest ppm til venstre, 0 ppm TMS til hoyre) */
            FillRectBuffer( gx0, gyBot, gW, 2, 0x0064748B );
            SetFontSize( 9 );
            if( NMRCarbonMode )
            {   DrawBoldText( gx0, gyBot + 14, "220 ppm", 4 );
                DrawBoldText( gx0 + (int)((70.0 / 220.0) * gW) - 10, gyBot + 14, "150", 4 );
                DrawBoldText( gx0 + (int)((120.0 / 220.0) * gW) - 10, gyBot + 14, "100", 4 );
                DrawBoldText( gx0 + (int)((170.0 / 220.0) * gW) - 8, gyBot + 14, "50", 4 );
                DrawBoldText( gx1 - 36, gyBot + 14, "0 (TMS)", 4 );
            } else
            {   DrawBoldText( gx0, gyBot + 14, "12 ppm", 4 );
                DrawBoldText( gx0 + (int)((2.0 / 12.0) * gW) - 8, gyBot + 14, "10", 4 );
                DrawBoldText( gx0 + (int)((4.0 / 12.0) * gW) - 6, gyBot + 14, "8", 4 );
                DrawBoldText( gx0 + (int)((6.0 / 12.0) * gW) - 6, gyBot + 14, "6", 4 );
                DrawBoldText( gx0 + (int)((8.0 / 12.0) * gW) - 6, gyBot + 14, "4", 4 );
                DrawBoldText( gx0 + (int)((10.0 / 12.0) * gW) - 6, gyBot + 14, "2", 4 );
                DrawBoldText( gx1 - 36, gyBot + 14, "0 (TMS)", 4 );
            }

            /* Tegn kontinuerlig NMR-spektrum med n+1 spinn-splitting + TMS-referansetopp */
            for( s = 0; s <= gW; s++ )
            {   double ppm = maxPPM * (1.0 - (double)s / (double)gW);
                double sig = 0.0;
                int px = gx0 + s, py;

                /* TMS referansetopp ved 0.0 ppm */
                {   double dtms = (ppm - 0.05) / (NMRCarbonMode ? 0.9 : 0.05);
                    sig += 0.16 * exp( -0.5 * dtms * dtms );
                }

                int isSelBand = 0;
                for( k = 0; k < nPeaks; k++ )
                {   const NMRPeakInfo *pcur = NMRCarbonMode ? &CPeaks[k] : &HPeaks[k];
                    int isSel = (k == (NMRSelectedPeak % nPeaks));
                    int m = NMRCarbonMode ? 1 : pcur->multiplicity;
                    double jPpm = NMRCarbonMode ? 0.6 : (pcur->jHz / 300.0);
                    double sigma = NMRCarbonMode ? 0.75 : (m == 5 ? 0.12 : 0.022);
                    double pulseBoost = isSel ? (0.92 + 0.14 * pulse) : 1.0;
                    int sub;

                    if( isSel && fabs(ppm - pcur->ppm) < (NMRCarbonMode ? 4.5 : 0.32) )
                        isSelBand = 1;

                    for( sub = 0; sub < m; sub++ )
                    {   double w = 1.0;
                        if( m == 3 && sub == 1 ) w = 2.0;
                        else if( m == 4 && (sub == 1 || sub == 2) ) w = 3.0;
                        double offset = (sub - 0.5 * (m - 1)) * jPpm;
                        double d = (ppm - (pcur->ppm + offset)) / sigma;
                        double amp = (0.35 + 0.14 * pcur->integralH) * (w / (m >= 3 ? 2.2 : 1.0)) * pulseBoost;
                        sig += amp * exp( -0.5 * d * d );
                    }
                }
                if( sig > 0.94 ) sig = 0.94;
                py = gyBot - 3 - (int)(sig * (gH - 22));

                {   Pixel curveCol = isSelBand ? 0x00FACC15 : (NMRCarbonMode ? 0x00C084FC : 0x0034D399);
                    FillRectBuffer( px, py, 2, 2, curveCol );
                    if( prevX >= 0 )
                    {   int yMin = (py < prevY) ? py : prevY;
                        int yMax = (py > prevY) ? py : prevY;
                        FillRectBuffer( px, yMin, 2, (yMax - yMin) + 2, curveCol );
                    }
                }
                prevX = px;
                prevY = py;

                /* Tegn trappeformet integralkurve for 1H-NMR */
                if( !NMRCarbonMode )
                {   double stepSum = 0.0;
                    int intY;
                    for( k = 0; k < nPeaks; k++ )
                    {   if( ppm <= HPeaks[k].ppm )
                            stepSum += (double)HPeaks[k].integralH;
                    }
                    intY = gyBot - 16 - (int)((stepSum / totalIntegral) * (gH * 0.65));
                    if( s % 2 == 0 )
                        FillRectBuffer( px, intY, 2, 2, 0x00F59E0B );
                    if( prevIntY >= 0 && abs(intY - prevIntY) > 2 )
                    {   int y1 = (intY < prevIntY) ? intY : prevIntY;
                        int y2 = (intY > prevIntY) ? intY : prevIntY;
                        FillRectBuffer( px, y1, 2, (y2 - y1) + 1, 0x00F59E0B );
                    }
                    prevIntY = intY;
                }
            }
/* Marker alle signaler og fremhev valgt signal med gul vertikal markor */
for( k = 0; k < nPeaks; k++ )
{   const NMRPeakInfo *pcur = NMRCarbonMode ? &CPeaks[k] : &HPeaks[k];
int ppx = gx0 + (int)((1.0 - pcur->ppm / maxPPM) * gW);
int isSel = (k == (NMRSelectedPeak % nPeaks));
if( isSel )
{   int yy;
for( yy = gyTop; yy < gyBot; yy += 5 )
FillRectBuffer( ppx, yy, 2, 3, 0x00FACC15 );
}
DrawNMRSphere( ppx, gyTop + 12, isSel ? 6 : 4, isSel ? 0x00FACC15 : 0x0038BDF8 );
}
if( pk )
{   SetFontSize( 11 );
DrawBoldText( bx + 12, by + 18, pk->label, 4 );
SetFontSize( 10 );
DrawBoldText( bx + 12, by + 36, pk->splitDesc, 4 );
}
}
}
/* 4. Topp- og bunntekst */
SetFontSize( 11 );
DrawBoldText( 16, topY + 14, NMRCarbonMode ? TR(255) : TR(254), 4 );
SetFontSize( 10 );
DrawBoldText( 16, topY + 34, TR(261), 4 );
SetFontSize( 12 );
DrawBoldText( 16, botY - 42, NMRMolTitle, 4 );
SetFontSize( 10 );
DrawBoldText( 16, botY - 20, TR(256), 4 );
}

int HandleNMRGraphClick( int mx, int my )
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int boxW = (int)(XRange * 0.46);
    int boxH = botY - topY - 110;
    int bx = XRange - boxW - 18;
    int by = topY + 22;
    int gx0 = bx + 22, gx1 = bx + boxW - 22;
    int gyTop = by + 54, gyBot = by + boxH - 36;
    int nPeaks = NMRCarbonMode ? NumCPeaks : NumHPeaks;
    double maxPPM = NMRCarbonMode ? 220.0 : 12.0;
    int k, best = -1, bestDist = 9999;

    if( nPeaks <= 0 || mx < gx0 || mx > gx1 || my < gyTop - 16 || my > gyBot + 16 )
        return 0;

    for( k = 0; k < nPeaks; k++ )
    {   const NMRPeakInfo *pcur = NMRCarbonMode ? &CPeaks[k] : &HPeaks[k];
        int ppx = gx0 + (int)((1.0 - pcur->ppm / maxPPM) * (gx1 - gx0));
        int d = abs( mx - ppx );
        if( d < bestDist ) { bestDist = d; best = k; }
    }
    if( best >= 0 )
    {   NMRSelectedPeak = best;
        return 1;
    }
    return 0;
}
