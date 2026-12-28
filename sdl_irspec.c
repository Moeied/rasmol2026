#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "rasmol.h"
#include "sdl_gui.h"

extern int CrystalViewActive;
extern int ElectroViewActive;
extern int OrbitalViewActive;
extern int EnzymeViewActive;
extern int ReactionViewActive;
extern int TitrationViewActive;
extern void ResetAll3DViews(void);
extern int LookupElementInfo( const char *sym, const char **outSym, double *outEneg );

int IRSpecViewActive = 0;
double IRSpecPhase = 0.0;
double IRSpecZoom = 1.0;
double IRSpecRotX = 0.22;
double IRSpecRotY = 0.0;
int IRSpecPaused = 0;
int IRSpecSelectedPeak = 0;

#define MAX_IR_ATOMS 16
#define MAX_IR_BONDS 20
#define MAX_IR_PEAKS 8

typedef struct {
    int z;
    const char *sym;
    Pixel col;
    double radius;
    double bx, by, bz; /* Likevektsposisjon */
} IRAtomNode;

typedef struct {
    int a, b;
    int order;
} IRBondEdge;

typedef struct {
    double wavenumber;   /* cm^-1 (4000..500) */
    double intensity;    /* 0.0..1.0 (0 = IR-inaktiv) */
    double width;        /* cm^-1 bredde (f.eks. 180 for bred O-H, 35 for skarp C=O) */
    int irActive;        /* 1 = IR-aktiv, 0 = IR-inaktiv */
    int modeType;        /* 0=sym stretch, 1=asym stretch, 2=bend/scissor, 3=O-H/C=O local stretch */
    int targetAtomA;     /* Indeks for lokal vibrasjon (-1 = hele molekylet) */
    int targetAtomB;
    char label[72];
    char modeDesc[72];
} IRPeakInfo;

static IRAtomNode IRAtoms[MAX_IR_ATOMS];
static int NumIRAtoms = 0;
static IRBondEdge IRBonds[MAX_IR_BONDS];
static int NumIRBonds = 0;
static IRPeakInfo IRPeaks[MAX_IR_PEAKS];
static int NumIRPeaks = 0;
static char IRMolTitle[160] = "Water (H2O) - Bent Triatomic (C2v)";

static void AddIRAtom( int z, const char *sym, Pixel col, double rad, double x, double y, double zpos )
{
    if( NumIRAtoms >= MAX_IR_ATOMS ) return;
    IRAtoms[NumIRAtoms].z = z;
    IRAtoms[NumIRAtoms].sym = sym;
    IRAtoms[NumIRAtoms].col = col;
    IRAtoms[NumIRAtoms].radius = rad;
    IRAtoms[NumIRAtoms].bx = x;
    IRAtoms[NumIRAtoms].by = y;
    IRAtoms[NumIRAtoms].bz = zpos;
    NumIRAtoms++;
}

static void AddIRBond( int a, int b, int order )
{
    if( NumIRBonds >= MAX_IR_BONDS ) return;
    IRBonds[NumIRBonds].a = a;
    IRBonds[NumIRBonds].b = b;
    IRBonds[NumIRBonds].order = order;
    NumIRBonds++;
}

static void AddIRPeak( double wn, double inten, double width, int active, int mode,
                       int aA, int aB, const char *lbl, const char *desc )
{
    if( NumIRPeaks >= MAX_IR_PEAKS ) return;
    IRPeaks[NumIRPeaks].wavenumber = wn;
    IRPeaks[NumIRPeaks].intensity = inten;
    IRPeaks[NumIRPeaks].width = width;
    IRPeaks[NumIRPeaks].irActive = active;
    IRPeaks[NumIRPeaks].modeType = mode;
    IRPeaks[NumIRPeaks].targetAtomA = aA;
    IRPeaks[NumIRPeaks].targetAtomB = aB;
    strncpy( IRPeaks[NumIRPeaks].label, lbl, 71 );
    IRPeaks[NumIRPeaks].label[71] = '\0';
    strncpy( IRPeaks[NumIRPeaks].modeDesc, desc, 71 );
    IRPeaks[NumIRPeaks].modeDesc[71] = '\0';
    NumIRPeaks++;
}

static int BuildAlgorithmicIRFromFormula( const char *formula )
{
    const char *p = formula;
    int zList[MAX_IR_ATOMS], nTotal = 0;
    int nC = 0, nH = 0, nO = 0, nN = 0, nS = 0, nHal = 0;
    int hasCOOH = (strstr(formula, "COOH") != NULL || strstr(formula, "cooh") != NULL);
    int hasOH   = (strstr(formula, "OH")   != NULL || strstr(formula, "oh")   != NULL);
    int hasNH   = (strstr(formula, "NH")   != NULL || strstr(formula, "nh")   != NULL);
    int hasCO   = (strstr(formula, "CO")   != NULL || strstr(formula, "co")   != NULL);
    int i, heavyIdx[MAX_IR_ATOMS], nHeavy = 0, lightIdx[MAX_IR_ATOMS], nLight = 0;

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
        for( i = 0; i < cnt && nTotal < MAX_IR_ATOMS; i++ )
        {   zList[nTotal++] = z;
            if( z == 6 ) nC++;
            else if( z == 1 ) nH++;
            else if( z == 8 ) nO++;
            else if( z == 7 ) nN++;
            else if( z == 16 ) nS++;
            else if( z == 9 || z == 17 || z == 35 || z == 53 ) nHal++;
        }
    }
    if( nTotal < 2 ) return 0;

    NumIRAtoms = 0;
    NumIRBonds = 0;
    NumIRPeaks = 0;
    IRSpecSelectedPeak = 0;

    snprintf( IRMolTitle, sizeof(IRMolTitle), "Custom IR Analysis: %s (%d atoms)", formula, nTotal );

    for( i = 0; i < nTotal; i++ )
    {   int z = zList[i];
        Pixel col = (z == 1) ? 0x00F8FAFC : (z == 6) ? 0x00909090 : (z == 7) ? 0x003B82F6 :
                    (z == 8) ? 0x00EF4444 : (z == 16) ? 0x00FACC15 : 0x0022C55E;
        const char *s = (z == 1) ? "H" : (z == 6) ? "C" : (z == 7) ? "N" :
                        (z == 8) ? "O" : (z == 16) ? "S" : "X";
        double rad = (z == 1) ? 9.5 : 14.5;
        AddIRAtom( z, s, col, rad, 0.0, 0.0, 0.0 );
        if( z == 1 && nTotal > 2 ) lightIdx[nLight++] = i;
        else heavyIdx[nHeavy++] = i;
    }

    if( nHeavy == 0 )
    {   for( i = 0; i < nLight; i++ ) heavyIdx[nHeavy++] = lightIdx[i];
        nLight = 0;
    }

    for( i = 0; i < nHeavy; i++ )
    {   double hx = (nHeavy == 1) ? 0.0 : (-((nHeavy - 1) * 34.0) + i * 68.0);
        double hy = (nHeavy > 2 && (i % 2 == 1)) ? -16.0 : ((nHeavy > 2) ? 14.0 : 0.0);
        IRAtoms[heavyIdx[i]].bx = hx;
        IRAtoms[heavyIdx[i]].by = hy;
        if( i > 0 )
        {   int ord = 1;
            if( (IRAtoms[heavyIdx[i-1]].z == 6 && IRAtoms[heavyIdx[i]].z == 8 && (hasCOOH || hasCO) && i == nHeavy - 1) ||
                (nC >= 2 && nH <= 2 * nC && IRAtoms[heavyIdx[i-1]].z == 6 && IRAtoms[heavyIdx[i]].z == 6 && i == 1) )
                ord = 2;
            AddIRBond( heavyIdx[i - 1], heavyIdx[i], ord );
        }
    }

    for( i = 0; i < nLight; i++ )
    {   int host = heavyIdx[i % nHeavy];
        int slot = i / nHeavy;
        double ang = 1.05 + slot * 1.45 + (i % 2 == 0 ? 0.0 : 3.14159);
        IRAtoms[lightIdx[i]].bx = IRAtoms[host].bx + cos(ang) * 52.0;
        IRAtoms[lightIdx[i]].by = IRAtoms[host].by + sin(ang) * 52.0;
        IRAtoms[lightIdx[i]].bz = ((i % 2 == 0) ? 18.0 : -18.0);
        AddIRBond( host, lightIdx[i], 1 );
    }

    {   int b0a = (NumIRBonds > 0) ? IRBonds[0].a : 0;
        int b0b = (NumIRBonds > 0) ? IRBonds[0].b : (nTotal > 1 ? 1 : 0);
        int bLastA = (NumIRBonds > 0) ? IRBonds[NumIRBonds - 1].a : b0a;
        int bLastB = (NumIRBonds > 0) ? IRBonds[NumIRBonds - 1].b : b0b;

        if( hasCOOH )
        {   AddIRPeak( 3100.0, 0.88, 240.0, 1, 3, bLastA, bLastB, "3300-2500 cm-1: Carboxylic O-H Stretch (Very Broad)", "Strong H-bonded O-H stretching in -COOH" );
            AddIRPeak( 1710.0, 0.98,  30.0, 1, 3, b0a, b0b, "1710 cm-1: C=O Carboxylic Acid Stretch (Intense)", "Intense C=O carbonyl double-bond stretch" );
            AddIRPeak( 1280.0, 0.78,  38.0, 1, 1, b0a, bLastA, "1280 cm-1: C-O Acyl Stretch (Fingerprint)", "C-O single-bond stretching vibration" );
        } else
        {   if( hasOH || (nO > 0 && nH > 0 && nC == 0) )
                AddIRPeak( 3360.0, 0.90, 165.0, 1, 3, bLastA, bLastB, "3360 cm-1: O-H Alcohol / Hydroxyl Stretch (Broad)", "Hydrogen-bonded O-H stretching mode" );
            if( hasNH || (nN > 0 && nH > 0) )
                AddIRPeak( 3340.0, 0.78,  75.0, 1, 1, bLastA, bLastB, "3340 cm-1: N-H Amine / Ammonia Stretch", "N-H symmetric/asymmetric stretching" );
            if( nC > 0 && nH > 0 )
            {   if( nH <= 2 * nC )
                    AddIRPeak( 3080.0, 0.74, 42.0, 1, 3, bLastA, bLastB, "3080 cm-1: =C-H Unsaturated Stretch (sp2)", "Alkene / aromatic C-H stretching" );
                AddIRPeak( 2950.0, 0.82, 46.0, 1, 3, bLastA, bLastB, "2950 cm-1: C-H Saturated Stretch (sp3)", "Aliphatic C-H bond stretching" );
            }
            if( hasCO || (nC > 0 && nO > 0 && !hasOH) )
                AddIRPeak( 1715.0, 0.96, 30.0, 1, 3, b0a, b0b, "1715 cm-1: C=O Carbonyl Stretch (Very Strong)", "Intense C=O double-bond stretching" );
            if( nC >= 2 && nH <= 2 * nC )
                AddIRPeak( 1645.0, 0.76, 34.0, 1, 1, b0a, b0b, "1645 cm-1: C=C Alkene Stretch", "Carbon-carbon double-bond stretching" );
            if( nC == 0 && nH > 0 && nHal > 0 )
                AddIRPeak( 2885.0, 0.92, 42.0, 1, 3, b0a, b0b, "2885 cm-1: H-X Hydrogen Halide Stretch", "Polar H-X bond stretching (Dipole changes)" );
            if( nS > 0 && nO > 0 )
                AddIRPeak( 1360.0, 0.94, 34.0, 1, 1, b0a, b0b, "1360 cm-1: S=O Asymmetric Stretch", "Asymmetric S=O stretching vibration" );
        }

        if( NumIRPeaks == 0 )
        {   int isHomo = (nTotal == 2 && zList[0] == zList[1]);
            AddIRPeak( 1550.0, isHomo ? 0.0 : 0.85, 38.0, !isHomo, 0, b0a, b0b,
                       isHomo ? "1550 cm-1: Homonuclear Stretch (IR-INACTIVE)" : "1550 cm-1: Fundamental Bond Stretch",
                       isHomo ? "Zero dipole change (dMu = 0)" : "Fundamental stretching vibration" );
        }
        if( nTotal >= 3 && NumIRPeaks < MAX_IR_PEAKS )
            AddIRPeak( 960.0, 0.68, 36.0, 1, 2, b0a, bLastB, "960 cm-1: Bending / Rocking Deformation", "Bond-angle bending in fingerprint region" );
    }
    return 1;
}

static void SetupIRPreset( const char *key )
{
    NumIRAtoms = 0;
    NumIRBonds = 0;
    NumIRPeaks = 0;
    IRSpecSelectedPeak = 0;

    if( !strcasecmp(key, "co2") || !strcmp(key, "2") )
    {   snprintf( IRMolTitle, sizeof(IRMolTitle), "Carbon Dioxide (CO2) - Linear (D_inf_h)" );
        AddIRAtom( 6, "C", 0x00909090, 14.0,   0.0, 0.0, 0.0 );
        AddIRAtom( 8, "O", 0x00EF4444, 15.0, -78.0, 0.0, 0.0 );
        AddIRAtom( 8, "O", 0x00EF4444, 15.0,  78.0, 0.0, 0.0 );
        AddIRBond( 0, 1, 2 );
        AddIRBond( 0, 2, 2 );
        AddIRPeak( 2349.0, 0.95, 38.0, 1, 1, 0, 2, "2349 cm-1: O=C=O Asymmetric Stretch (Strong)", "Asymmetric C=O stretch (Dipole changes!)" );
        AddIRPeak( 1388.0, 0.00, 30.0, 0, 0, 0, 2, "1388 cm-1: O=C=O Symmetric Stretch (IR-INACTIVE)", "Symmetric stretch (Zero net dipole change)" );
        AddIRPeak(  667.0, 0.82, 34.0, 1, 2, 0, 1, "667 cm-1: O=C=O Bending / Scissoring (Strong)", "In-plane / out-of-plane bending mode" );
    } else if( !strcasecmp(key, "ethanol") || !strcasecmp(key, "ch3ch2oh") || !strcmp(key, "3") )
    {   snprintf( IRMolTitle, sizeof(IRMolTitle), "Ethanol (CH3-CH2-OH) - Alcohol Functional Group" );
        AddIRAtom( 6, "C", 0x00909090, 14.0, -55.0,  10.0,  0.0 ); /* 0: C1 */
        AddIRAtom( 6, "C", 0x00909090, 14.0,  15.0, -12.0,  0.0 ); /* 1: C2 */
        AddIRAtom( 8, "O", 0x00EF4444, 14.5,  78.0,  18.0,  0.0 ); /* 2: O */
        AddIRAtom( 1, "H", 0x00F8FAFC,  9.5, 118.0, -14.0,  0.0 ); /* 3: H(O) */
        AddIRAtom( 1, "H", 0x00F8FAFC,  9.5, -95.0, -25.0, 28.0 ); /* 4: H(C1) */
        AddIRAtom( 1, "H", 0x00F8FAFC,  9.5, -95.0,  45.0,-28.0 ); /* 5: H(C1) */
        AddIRAtom( 1, "H", 0x00F8FAFC,  9.5,  15.0, -52.0, 32.0 ); /* 6: H(C2) */
        AddIRBond( 0, 1, 1 ); AddIRBond( 1, 2, 1 ); AddIRBond( 2, 3, 1 );
        AddIRBond( 0, 4, 1 ); AddIRBond( 0, 5, 1 ); AddIRBond( 1, 6, 1 );
        AddIRPeak( 3350.0, 0.90, 170.0, 1, 3, 2, 3, "3350 cm-1: O-H Stretch (Broad, H-bonded)", "O-H bond stretching vibration" );
        AddIRPeak( 2970.0, 0.78,  45.0, 1, 3, 0, 4, "2970 cm-1: C-H Alkane Stretch (sp3)", "C-H aliphatic stretching" );
        AddIRPeak( 1450.0, 0.48,  35.0, 1, 2, 0, 5, "1450 cm-1: CH2 / CH3 Bending", "C-H scissoring deformation" );
        AddIRPeak( 1050.0, 0.85,  40.0, 1, 3, 1, 2, "1050 cm-1: C-O Primary Alcohol Stretch", "C-O single-bond stretch (Fingerprint)" );
    } else if( !strcasecmp(key, "acetone") || !strcasecmp(key, "carbonyl") || !strcmp(key, "4") )
    {   snprintf( IRMolTitle, sizeof(IRMolTitle), "Acetone (CH3-C(=O)-CH3) - Ketone Carbonyl Group" );
        AddIRAtom( 6, "C", 0x00909090, 14.5,   0.0,   5.0,  0.0 ); /* 0: C=O carbon */
        AddIRAtom( 8, "O", 0x00EF4444, 15.0,   0.0, -68.0,  0.0 ); /* 1: =O */
        AddIRAtom( 6, "C", 0x00909090, 14.0, -68.0,  45.0,  0.0 ); /* 2: CH3 left */
        AddIRAtom( 6, "C", 0x00909090, 14.0,  68.0,  45.0,  0.0 ); /* 3: CH3 right */
        AddIRAtom( 1, "H", 0x00F8FAFC,  9.5, -108.0, 22.0, 25.0 ); /* 4: H */
        AddIRAtom( 1, "H", 0x00F8FAFC,  9.5,  108.0, 22.0,-25.0 ); /* 5: H */
        AddIRBond( 0, 1, 2 ); AddIRBond( 0, 2, 1 ); AddIRBond( 0, 3, 1 );
        AddIRBond( 2, 4, 1 ); AddIRBond( 3, 5, 1 );
        AddIRPeak( 3005.0, 0.52,  42.0, 1, 3, 2, 4, "3005 cm-1: C-H Methyl Stretch", "C-H sp3 stretching" );
        AddIRPeak( 1715.0, 0.98,  28.0, 1, 3, 0, 1, "1715 cm-1: C=O Carbonyl Stretch (Very Strong)", "Intense C=O double-bond stretch" );
        AddIRPeak( 1365.0, 0.65,  32.0, 1, 2, 2, 3, "1365 cm-1: CH3 Symmetric Deformation", "Umbrella bending of methyl groups" );
        AddIRPeak( 1220.0, 0.60,  34.0, 1, 1, 0, 3, "1220 cm-1: C-C(=O)-C Asymmetric Stretch", "Skeletal C-C stretch (Fingerprint)" );
    } else if( (!strcasecmp(key, "pdb") || !strcmp(key, "5")) && Database )
    {   /* Skann innlastet PDB-molekyl for funksjonelle grupper og bygg representativt IR-spektrum */
        Chain __far *ch;
        Group __far *gr;
        Atom __far *ap;
        int nC = 0, nN = 0, nO = 0, nS = 0, nHal = 0;
        for( ch = Database->clist; ch; ch = ch->cnext )
            for( gr = ch->glist; gr; gr = gr->gnext )
                for( ap = gr->alist; ap; ap = ap->anext )
                {   if( ap->elemno == 6 ) nC++;
                    else if( ap->elemno == 7 ) nN++;
                    else if( ap->elemno == 8 ) nO++;
                    else if( ap->elemno == 16 ) nS++;
                    else if( ap->elemno == 9 || ap->elemno == 17 || ap->elemno == 35 ) nHal++;
                }
        snprintf( IRMolTitle, sizeof(IRMolTitle), "Loaded PDB IR Profile (C:%d, N:%d, O:%d, S:%d)", nC, nN, nO, nS );
        /* Bygg peptid-/organisk ryggrad i 3D */
        AddIRAtom( 6, "C", 0x00909090, 14.0, -52.0,  10.0,  0.0 ); /* 0: C-alpha */
        AddIRAtom( 6, "C", 0x00909090, 14.0,   6.0, -10.0,  0.0 ); /* 1: C=O */
        AddIRAtom( 8, "O", 0x00EF4444, 14.5,   6.0, -68.0,  0.0 ); /* 2: =O */
        AddIRAtom( 7, "N", 0x003B82F6, 14.5,  64.0,  18.0,  0.0 ); /* 3: N-H */
        AddIRAtom( 1, "H", 0x00F8FAFC,  9.5, 102.0, -12.0,  0.0 ); /* 4: H(N) */
        AddIRAtom( 1, "H", 0x00F8FAFC,  9.5, -88.0, -24.0, 24.0 ); /* 5: H(C) */
        AddIRBond( 0, 1, 1 ); AddIRBond( 1, 2, 2 ); AddIRBond( 1, 3, 1 );
        AddIRBond( 3, 4, 1 ); AddIRBond( 0, 5, 1 );
        if( nN > 0 || nO > 0 )
            AddIRPeak( 3310.0, 0.88, 130.0, 1, 3, 3, 4, "3310 cm-1: N-H / O-H Stretch (Amide A)", "N-H / O-H hydrogen-bonded stretch" );
        if( nC > 0 )
            AddIRPeak( 2930.0, 0.72,  45.0, 1, 3, 0, 5, "2930 cm-1: C-H Stretch (sp3 / sp2)", "Aliphatic / aromatic C-H stretch" );
        if( nO > 0 )
            AddIRPeak( 1655.0, 0.96,  34.0, 1, 3, 1, 2, "1655 cm-1: C=O Amide I / Carbonyl Stretch", "Strong C=O stretching band" );
        if( nN > 0 )
            AddIRPeak( 1545.0, 0.76,  36.0, 1, 2, 3, 4, "1545 cm-1: N-H Bend + C-N Stretch (Amide II)", "In-plane N-H bending vibration" );
        if( nHal > 0 )
            AddIRPeak(  740.0, 0.70,  30.0, 1, 3, 0, 1, "740 cm-1: C-X Halogen Stretch", "Carbon-halogen stretching mode" );
    } else if( strcasecmp(key, "h2o") && strcmp(key, "1") && BuildAlgorithmicIRFromFormula(key) )
    {   /* Bygd algoritmisk fra brukerens formel */
    } else
    {   /* Standard: Vann (H2O) - 3 fundamentale IR-aktive vibrasjonsmoduser */
        snprintf( IRMolTitle, sizeof(IRMolTitle), "Water (H2O) - Bent Triatomic (C2v, 104.5 deg)" );
        AddIRAtom( 8, "O", 0x00EF4444, 16.0,   0.0, -24.0, 0.0 );
        AddIRAtom( 1, "H", 0x00F8FAFC, 10.5, -56.0,  22.0, 0.0 );
        AddIRAtom( 1, "H", 0x00F8FAFC, 10.5,  56.0,  22.0, 0.0 );
        AddIRBond( 0, 1, 1 );
        AddIRBond( 0, 2, 1 );
        AddIRPeak( 3756.0, 0.88, 55.0, 1, 1, 0, 2, "3756 cm-1: Asymmetric O-H Stretch (v3)", "One O-H stretches while the other compresses" );
        AddIRPeak( 3657.0, 0.76, 55.0, 1, 0, 0, 1, "3657 cm-1: Symmetric O-H Stretch (v1)", "Both O-H bonds stretch in phase" );
AddIRPeak( 1595.0, 0.92, 42.0, 1, 2, 0, 1, "1595 cm-1: H-O-H Scissoring / Bending (v2)", "Bond angle opens and closes around 104.5 deg" );
}
}
int StartIRSpecSimulation( const char *arg )
{
const char *p = arg ? arg : "";
while( *p && isspace((unsigned char)*p) ) p++;
SetupIRPreset( *p ? p : "h2o" );
IRSpecPhase = 0.0;
IRSpecZoom = 1.0;
IRSpecRotX = 0.22;
IRSpecRotY = 0.0;
IRSpecPaused = 0;
ResetAll3DViews();
IRSpecViewActive = 1;
ActiveMenu = -1;
snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(229), IRMolTitle );
return 1;
}
void OpenIRSpecDialog(void)
{
FILE *fp = NULL;
char scriptPath[600];
char choice[160] = "";
char cmd[800];
const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";
GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
snprintf( cmd, sizeof(cmd), "python \"%s\" --ir-builder --lang \"%s\"", scriptPath, lf );
#else
snprintf( cmd, sizeof(cmd), "python3 \"%s\" --ir-builder --lang \"%s\"", scriptPath, lf );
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
{   StartIRSpecSimulation( choice );
TransferImage();
}
}

static void ProjectIR3D( double x, double y, double z, int cx, int cy, double scale,
                         int *sx, int *sy )
{
    double cy_rot = cos(IRSpecRotY), sy_rot = sin(IRSpecRotY);
    double cx_rot = cos(IRSpecRotX), sx_rot = sin(IRSpecRotX);
    double x1 = x * cy_rot + z * sy_rot;
    double z1 = -x * sy_rot + z * cy_rot;
    double y2 = y * cx_rot - z1 * sx_rot;
    double z2 = y * sx_rot + z1 * cx_rot;
    double persp = 700.0 / (700.0 + z2);

    *sx = cx + (int)(x1 * scale * persp);
    *sy = cy + (int)(y2 * scale * persp);
}

static void DrawIRSphere( int cx, int cy, int rad, Pixel baseCol )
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

void DrawIRSpecSimulator(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int cx = (int)(XRange * 0.28);
    int cy = (topY + botY) / 2;
    double scale = (fmin(XRange * 0.50, botY - topY) / 360.0) * IRSpecZoom;
    double curX[MAX_IR_ATOMS], curY[MAX_IR_ATOMS], curZ[MAX_IR_ATOMS];
    const IRPeakInfo *pk = (NumIRPeaks > 0) ? &IRPeaks[IRSpecSelectedPeak % NumIRPeaks] : NULL;
    double osc = sin( IRSpecPhase * 3.8 );
    int i, s;

    FillRectBuffer( 0, topY, XRange, botY - topY, 0x00070D19 );

    /* Beregn sanntids atomforskyvning for den valgte vibrasjonsmodusen */
    for( i = 0; i < NumIRAtoms; i++ )
    {   curX[i] = IRAtoms[i].bx;
        curY[i] = IRAtoms[i].by;
        curZ[i] = IRAtoms[i].bz;
    }

    if( pk )
    {   double amp = 22.0 * osc;
        if( pk->modeType == 0 )
        {   /* Symmetrisk strekk: ytteratomer beveger seg ut/inn i fase */
            for( i = 1; i < NumIRAtoms; i++ )
            {   double dx = IRAtoms[i].bx - IRAtoms[0].bx;
                double dy = IRAtoms[i].by - IRAtoms[0].by;
                double len = fmax( 1.0, hypot(dx, dy) );
                curX[i] += (dx / len) * amp;
                curY[i] += (dy / len) * amp;
            }
        } else if( pk->modeType == 1 )
        {   /* Asymmetrisk strekk: ett atom inn mens det andre gaar ut, sentralatom mot-oscillerer */
            for( i = 1; i < NumIRAtoms; i++ )
            {   double sign = (i % 2 == 1) ? 1.0 : -1.0;
                double dx = IRAtoms[i].bx - IRAtoms[0].bx;
                double dy = IRAtoms[i].by - IRAtoms[0].by;
                double len = fmax( 1.0, hypot(dx, dy) );
                curX[i] += (dx / len) * amp * sign;
                curY[i] += (dy / len) * amp * sign;
            }
            curX[0] -= amp * 0.35;
        } else if( pk->modeType == 2 )
        {   /* Saksing / boying (bending): bindingsvinkelen aapnes og lukkes */
            for( i = 1; i < NumIRAtoms; i++ )
            {   double sign = (IRAtoms[i].bx >= IRAtoms[0].bx) ? 1.0 : -1.0;
                curX[i] -= sign * amp * 0.65;
                curY[i] += amp * 0.75;
            }
            curY[0] -= amp * 0.25;
        } else if( pk->modeType == 3 && pk->targetAtomA >= 0 && pk->targetAtomB >= 0 &&
                   pk->targetAtomA < NumIRAtoms && pk->targetAtomB < NumIRAtoms )
        {   /* Lokal funksjonell gruppe-strekk (f.eks. O-H eller C=O) */
            int a = pk->targetAtomA, b = pk->targetAtomB;
            double dx = IRAtoms[b].bx - IRAtoms[a].bx;
            double dy = IRAtoms[b].by - IRAtoms[a].by;
            double len = fmax( 1.0, hypot(dx, dy) );
            curX[b] += (dx / len) * amp * 1.15;
            curY[b] += (dy / len) * amp * 1.15;
            curX[a] -= (dx / len) * amp * 0.25;
            curY[a] -= (dy / len) * amp * 0.25;
        }
    }

    /* 1. Tegn vibrerende bindinger i 3D */
    for( i = 0; i < NumIRBonds; i++ )
    {   int a = IRBonds[i].a, b = IRBonds[i].b;
        int x1, y1, x2, y2, ord;
        int highlight = (pk && ((pk->targetAtomA == a && pk->targetAtomB == b) ||
                                (pk->targetAtomA == b && pk->targetAtomB == a) ||
                                pk->modeType <= 2));
        Pixel bcol = highlight ? (pk && pk->irActive ? 0x00FACC15 : 0x0064748B) : 0x0094A3B8;

        ProjectIR3D( curX[a], curY[a], curZ[a], cx, cy, scale, &x1, &y1 );
        ProjectIR3D( curX[b], curY[b], curZ[b], cx, cy, scale, &x2, &y2 );

        for( s = 0; s <= 28; s++ )
        {   double f = (double)s / 28.0;
            int px = x1 + (int)((x2 - x1) * f);
            int py = y1 + (int)((y2 - y1) * f);
            for( ord = 0; ord < IRBonds[i].order; ord++ )
            {   int off = (ord - (IRBonds[i].order - 1) / 2) * 5;
                FillRectBuffer( px - 1, py + off - 1, 3, 3, bcol );
            }
        }
    }

    /* 2. Tegn vibrerende atomer i 3D */
    for( i = 0; i < NumIRAtoms; i++ )
    {   int sx, sy;
        ProjectIR3D( curX[i], curY[i], curZ[i], cx, cy, scale, &sx, &sy );
        DrawIRSphere( sx, sy, (int)(IRAtoms[i].radius * scale), IRAtoms[i].col );
        SetFontSize( 10 );
        DrawBoldText( sx - 4, sy + 4, IRAtoms[i].sym, 4 );
    }

    /* 3. Tegn IR-Spektrum (4000 -> 500 cm^-1) pa hoyre side */
    {   int boxW = (int)(XRange * 0.44);
        int boxH = botY - topY - 110;
        int bx = XRange - boxW - 18;
        int by = topY + 22;

        if( boxW > 260 && boxH > 190 )
        {   int gx0 = bx + 42, gx1 = bx + boxW - 18;
            int gyTop = by + 48, gyBot = by + boxH - 36;
            int gW = gx1 - gx0, gH = gyBot - gyTop;
            int k, prevX = -1, prevY = -1;

            FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

            /* Marker fingeravtrykksomradet (< 1500 cm^-1) med svak bakgrunn */
            {   int x1500 = gx0 + (int)(((4000.0 - 1500.0) / 3500.0) * gW);
                FillRectBuffer( x1500, gyTop, gx1 - x1500, gH, 0x00131C31 );
                SetFontSize( 9 );
                DrawBoldText( x1500 + 6, gyTop + 14, TR(234), 4 );
            }

            /* Akser */
            FillRectBuffer( gx0, gyTop, 2, gH, 0x0064748B );
            FillRectBuffer( gx0, gyBot, gW, 2, 0x0064748B );

            SetFontSize( 9 );
            DrawBoldText( bx + 6, gyTop + 10, "100%", 4 );
            DrawBoldText( bx + 12, gyBot, "0%", 4 );
            DrawBoldText( gx0, gyBot + 14, "4000", 4 );
            DrawBoldText( gx0 + (int)((1000.0 / 3500.0) * gW) - 12, gyBot + 14, "3000", 4 );
            DrawBoldText( gx0 + (int)((2000.0 / 3500.0) * gW) - 12, gyBot + 14, "2000", 4 );
            DrawBoldText( gx0 + (int)((2500.0 / 3500.0) * gW) - 12, gyBot + 14, "1500", 4 );
            DrawBoldText( gx1 - 28, gyBot + 14, "500 cm-1", 4 );

            /* Tegn kontinuerlig IR-transmisjonskurve (100% oppe, absorpsjon gaar nedover) */
            for( s = 0; s <= gW; s++ )
            {   double wn = 4000.0 - ((double)s / (double)gW) * 3500.0;
                double absSum = 0.0;
                int px = gx0 + s, py;
                for( k = 0; k < NumIRPeaks; k++ )
                {   if( IRPeaks[k].irActive && IRPeaks[k].intensity > 0.01 )
                    {   double diff = (wn - IRPeaks[k].wavenumber) / IRPeaks[k].width;
                        absSum += IRPeaks[k].intensity * exp( -0.5 * diff * diff );
                    }
                }
                if( absSum > 0.96 ) absSum = 0.96;
                py = gyTop + 6 + (int)(absSum * (gH - 14));
                FillRectBuffer( px, py, 2, 2, 0x0038BDF8 );
                if( prevX >= 0 )
                {   int yMin = (py < prevY) ? py : prevY;
                    int yMax = (py > prevY) ? py : prevY;
                    FillRectBuffer( px, yMin, 2, (yMax - yMin) + 2, 0x0038BDF8 );
                }
                prevX = px;
                prevY = py;
            }

            /* Marker alle topper med prikker og fremhev valgt topp med gul vertikal markor */
            for( k = 0; k < NumIRPeaks; k++ )
            {   int ppx = gx0 + (int)(((4000.0 - IRPeaks[k].wavenumber) / 3500.0) * gW);
                int ppy = gyTop + 6 + (int)(IRPeaks[k].intensity * (gH - 14));
                int isSel = (k == (IRSpecSelectedPeak % NumIRPeaks));
                if( isSel )
                {   int yy;
                    for( yy = gyTop; yy < gyBot; yy += 5 )
                        FillRectBuffer( ppx, yy, 2, 3, 0x00FACC15 );
                }
                DrawIRSphere( ppx, ppy, isSel ? 6 : 4,
IRPeaks[k].irActive ? (isSel ? 0x00FACC15 : 0x00EF4444) : 0x0064748B );
}
if( pk )
{   SetFontSize( 11 );
DrawBoldText( bx + 12, by + 18, pk->label, 4 );
SetFontSize( 10 );
DrawBoldText( bx + 12, by + 36, pk->irActive ? TR(232) : TR(233), 4 );
}
}
}
/* 4. Topp- og bunntekst */
if( pk )
{   char mBuf[128];
SetFontSize( 11 );
snprintf( mBuf, sizeof(mBuf), "%s %s", TR(237), pk->modeDesc );
DrawBoldText( 16, topY + 14, mBuf, 4 );
}
SetFontSize( 12 );
DrawBoldText( 16, botY - 42, IRMolTitle, 4 );
SetFontSize( 10 );
DrawBoldText( 16, botY - 20, TR(235), 4 );
}

int HandleIRGraphClick( int mx, int my )
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int boxW = (int)(XRange * 0.44);
    int boxH = botY - topY - 110;
    int bx = XRange - boxW - 18;
    int by = topY + 22;
    int gx0 = bx + 42, gx1 = bx + boxW - 18;
    int gyTop = by + 48, gyBot = by + boxH - 36;
    int k, best = -1, bestDist = 9999;

    if( NumIRPeaks <= 0 || mx < gx0 || mx > gx1 || my < gyTop - 16 || my > gyBot + 16 )
        return 0;

    for( k = 0; k < NumIRPeaks; k++ )
    {   int ppx = gx0 + (int)(((4000.0 - IRPeaks[k].wavenumber) / 3500.0) * (gx1 - gx0));
        int d = abs( mx - ppx );
        if( d < bestDist ) { bestDist = d; best = k; }
    }
    if( best >= 0 )
    {   IRSpecSelectedPeak = best;
        return 1;
    }
    return 0;
}
