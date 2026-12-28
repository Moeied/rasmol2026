#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "sdl_gui.h"
extern void ResetAll3DViews(void);
extern double ReactTempC;
extern int ReactCatalyst;
extern double ReactBaseEa;
extern double ReactDeltaH;
extern int PredictBannerActive;
extern int PredictHasLimiting;
extern char PredictLimitingInfo[200];
extern char PredictReactantMassLine[200];
extern char PredictYieldLine[200];
extern char PredictExcessLine[200];
extern int PredictWillReact;
extern int PredictNeverReacts;
extern char PredictAlternative[160];
extern char PredictEquation[160];
extern char PredictConditions[160];
extern char PredictTimeEst[128];
extern char PredictMechanism[160];


int ReactionViewActive = 0;
double ReactPhase = 0.0;
double ReactZoom = 1.0;
double ReactRotX = 0.25;
double ReactRotY = 0.0;
int ReactPaused = 0;

#define MAX_REACT_ATOMS 16
#define MAX_REACT_BONDS 24

typedef struct {
    const char *sym;
    int z;
    int neutrons;
    int valence;
    int maxValence;
    double eneg;
    Pixel col;
} ReactElemInfo;

extern int LookupElementInfo( const char *sym, const char **outSym, double *outEneg );
extern double GetElementEnegByZ( int z );

static ReactElemInfo ReactElems[128];
static int NumReactElems = 0;

static int GetOrAddReactElemBySym( const char *sym )
{
    const char *canonSym = NULL;
    double eneg = 1.80;
    int z = LookupElementInfo( sym, &canonSym, &eneg );
    int i, val, maxV, neut;
    Pixel col;

    if( z <= 0 || !canonSym ) return -1;

    for( i = 0; i < NumReactElems; i++ )
        if( ReactElems[i].z == z )
            return i;

    if( NumReactElems >= 128 ) return -1;

    /* Utled valenselektroner og nøytroner algoritmisk fra Z */
    if( z == 1 )       { val = 1; maxV = 2; }
    else if( z == 2 )  { val = 2; maxV = 2; }
    else if( z <= 10 ) { val = z - 2;  maxV = 8; }
    else if( z <= 18 ) { val = z - 10; maxV = 8; }
    else if( z <= 20 ) { val = z - 18; maxV = 8; }
    else if( z <= 30 ) { val = 2;      maxV = 8; }
    else if( z <= 36 ) { val = z - 28; maxV = 8; }
    else if( z <= 38 ) { val = z - 36; maxV = 8; }
    else if( z <= 48 ) { val = 2;      maxV = 8; }
    else if( z <= 54 ) { val = z - 46; maxV = 8; }
    else if( z <= 56 ) { val = z - 54; maxV = 8; }
    else if( z <= 80 ) { val = 2;      maxV = 8; }
    else if( z <= 86 ) { val = z - 78; maxV = 8; }
    else               { val = 2;      maxV = 8; }

    neut = (z == 1) ? 0 : (int)(z * 1.25);
    col = (z == 1) ? 0x00F8FAFC : (z == 6) ? 0x00909090 : (z == 7) ? 0x003050F8 :
          (z == 8) ? 0x00FF2020 : (z == 17) ? 0x001FF01F : (z == 79) ? 0x00FACC15 :
          (z == 47) ? 0x00E2E8F0 : (z == 29) ? 0x00D97706 : 0x008B5CF6;

    i = NumReactElems++;
    ReactElems[i].sym = canonSym;
    ReactElems[i].z = z;
    ReactElems[i].neutrons = neut;
    ReactElems[i].valence = val;
    ReactElems[i].maxValence = maxV;
    ReactElems[i].eneg = eneg;
    ReactElems[i].col = col;
    return i;
}

typedef struct {
    int elemIdx;
    double sx, sy, sz;
    double ex, ey, ez;
    int charge;
    int valenceCount;
} ReactAtomNode;

typedef struct {
    int a, b;
    int order;
    int ionic;
} ReactBondEdge;

static ReactAtomNode RAtoms[MAX_REACT_ATOMS];
static int NumRAtoms = 0;
static ReactBondEdge RBonds[MAX_REACT_BONDS];
static int NumRBonds = 0;
static char ReactionTitle[160] = "2H + O -> H2O";
static int HasIonicBond = 0;

int ReactEquilibriumMode = 0;
double ReactPressureAtm = 1.0;
static int LeftGasMols = 1;
static int RightGasMols = 1;


static int LookupReactElem( const char *sym )
{
    return GetOrAddReactElemBySym( sym );
}

static int ParseFormulaSide( const char *side, int *atomElemList, int maxAtoms )
{
    const char *p = side;
    int count = 0;

    while( *p )
    {   int coeff = 1;
        int termStart = count;

        while( *p == ' ' || *p == '\t' || *p == '+' )
            p++;
        if( !*p ) break;

        if( isdigit((unsigned char)*p) )
        {   coeff = 0;
            while( isdigit((unsigned char)*p) )
                coeff = coeff * 10 + (*p++ - '0');
            if( coeff <= 0 ) coeff = 1;
        }

        while( *p && *p != '+' && !isspace((unsigned char)*p) )
        {   char sym[4] = {0};
            int sub = 1;
            int eIdx, k;

            if( !isupper((unsigned char)*p) )
            {   p++;
                continue;
            }
            sym[0] = *p++;
            if( islower((unsigned char)*p) )
                sym[1] = *p++;

            if( isdigit((unsigned char)*p) )
            {   sub = 0;
                while( isdigit((unsigned char)*p) )
                    sub = sub * 10 + (*p++ - '0');
                if( sub <= 0 ) sub = 1;
            }

            eIdx = LookupReactElem( sym );
            if( eIdx < 0 ) return -1;

            for( k = 0; k < sub && count < maxAtoms; k++ )
                atomElemList[count++] = eIdx;
        }

        {   int termLen = count - termStart;
            int c, k;
            for( c = 1; c < coeff; c++ )
                for( k = 0; k < termLen && count < maxAtoms; k++ )
                    atomElemList[count++] = atomElemList[termStart + k];
        }
    }
    return count;
}

typedef struct {
    int a, b;
    int order;
    int ionic;
} MolBond;

static MolBond ReactantBonds[MAX_REACT_BONDS];
static int NumReactantBonds = 0;

static void LayoutSingleMolecule( const int *idx, int n, double ox, double oy, double oz,
                                  double bondLen, int isProduct, MolBond *bondArr, int *numBonds )
{
    int i, k, center = 0, bestNeed = -1;
    int ligs[MAX_REACT_ATOMS];
    int numLigs = 0;

    if( n <= 0 ) return;
    if( n == 1 )
    {   int a = idx[0];
        if( isProduct ) { RAtoms[a].ex = ox; RAtoms[a].ey = oy; RAtoms[a].ez = oz; }
        else            { RAtoms[a].sx = ox; RAtoms[a].sy = oy; RAtoms[a].sz = oz; }
        return;
    }

    /* Spesialgeometri for organiske molekyler med >= 2 karbonatomer (f.eks. C2H4, C2H6, C2H4Br2) */
    {   int cAtoms[MAX_REACT_ATOMS], nC = 0;
        int otherAtoms[MAX_REACT_ATOMS], nOther = 0;
        for( i = 0; i < n; i++ )
        {   if( ReactElems[RAtoms[idx[i]].elemIdx].z == 6 ) cAtoms[nC++] = idx[i];
            else otherAtoms[nOther++] = idx[i];
        }
        if( nC >= 2 )
        {   double ccSpacing = bondLen * 0.95;
            double startX = ox - ((nC - 1) * ccSpacing) * 0.5;
            /* Beregn bindingsorden mellom karbonatomene fra antall tilgjengelige substituenter */
            int maxSingleSubst = 2 * nC + 2;
            int ccOrder = (nOther <= maxSingleSubst - 4) ? 3 : ((nOther <= maxSingleSubst - 2) ? 2 : 1);

            for( i = 0; i < nC; i++ )
            {   double cx0 = startX + i * ccSpacing;
                double cy0 = oy + ((i % 2 == 1 && ccOrder == 1) ? 14.0 : 0.0);
                if( isProduct ) { RAtoms[cAtoms[i]].ex = cx0; RAtoms[cAtoms[i]].ey = cy0; RAtoms[cAtoms[i]].ez = oz; }
                else            { RAtoms[cAtoms[i]].sx = cx0; RAtoms[cAtoms[i]].sy = cy0; RAtoms[cAtoms[i]].sz = oz; }

                if( i > 0 && *numBonds < MAX_REACT_BONDS )
                {   bondArr[*numBonds].a = cAtoms[i - 1];
                    bondArr[*numBonds].b = cAtoms[i];
                    bondArr[*numBonds].order = (i == 1) ? ccOrder : 1;
                    bondArr[*numBonds].ionic = 0;
                    (*numBonds)++;
                }
            }

            /* Fordel H- og halogenatomer jevnt pa karbonatomene langs kjeden */
            for( k = 0; k < nOther; k++ )
            {   int cIdx = k % nC;
                int slot = k / nC;
                int hostC = cAtoms[cIdx];
                int li = otherAtoms[k];
                double hx = isProduct ? RAtoms[hostC].ex : RAtoms[hostC].sx;
                double hy = isProduct ? RAtoms[hostC].ey : RAtoms[hostC].sy;
                double hz = isProduct ? RAtoms[hostC].ez : RAtoms[hostC].sz;
                double dirX = (cIdx == 0) ? -0.52 : ((cIdx == nC - 1) ? 0.52 : 0.0);
                double ang = (slot == 0) ? 1.15 : ((slot == 1) ? -1.15 : 3.14159);
                double dx = dirX * bondLen * 0.85;
                double dy = sin(ang) * bondLen * 0.88;
                double dz = cos(ang) * bondLen * 0.75;

                if( isProduct )
                {   RAtoms[li].ex = hx + dx; RAtoms[li].ey = hy + dy; RAtoms[li].ez = hz + dz;
                } else
                {   RAtoms[li].sx = hx + dx; RAtoms[li].sy = hy + dy; RAtoms[li].sz = hz + dz;
                }

                if( *numBonds < MAX_REACT_BONDS )
                {   bondArr[*numBonds].a = hostC;
                    bondArr[*numBonds].b = li;
                    bondArr[*numBonds].order = 1;
                    bondArr[*numBonds].ionic = 0;
                    (*numBonds)++;
                }
            }
            return;
        }
    }

    for( i = 0; i < n; i++ )
    {   const ReactElemInfo *ei = &ReactElems[RAtoms[idx[i]].elemIdx];
        int need = ei->maxValence - ei->valence;
        if( ei->z == 1 ) need = 1;
        if( ei->z != 1 && need > bestNeed )
        {   bestNeed = need;
            center = i;
        }
    }

    {   int cAtom = idx[center];
        const ReactElemInfo *ce = &ReactElems[RAtoms[cAtom].elemIdx];
        int remCenterNeed = (ce->z == 1) ? 1 : (ce->maxValence - ce->valence);
        int lonePairs;

        if( isProduct ) { RAtoms[cAtom].ex = ox; RAtoms[cAtom].ey = oy; RAtoms[cAtom].ez = oz; }
        else            { RAtoms[cAtom].sx = ox; RAtoms[cAtom].sy = oy; RAtoms[cAtom].sz = oz; }

        for( i = 0; i < n; i++ )
            if( i != center ) ligs[numLigs++] = idx[i];

        lonePairs = (ce->valence - numLigs) / 2;
        if( lonePairs < 0 ) lonePairs = 0;

        for( k = 0; k < numLigs; k++ )
        {   int li = ligs[k];
            const ReactElemInfo *le = &ReactElems[RAtoms[li].elemIdx];
            double dEN = fabs( ce->eneg - le->eneg );
            int lNeed = (le->z == 1) ? 1 : (le->maxValence - le->valence);

            if( *numBonds < MAX_REACT_BONDS )
            {   if( isProduct && dEN >= 1.70 && ce->eneg > 0.1 && le->eneg > 0.1 )
                {   int donor = (ce->eneg < le->eneg) ? cAtom : li;
                    int accep = (ce->eneg < le->eneg) ? li : cAtom;
                    int xfer  = RAtoms[donor].valenceCount;
                    int space = ReactElems[RAtoms[accep].elemIdx].maxValence - RAtoms[accep].valenceCount;
                    if( xfer > space ) xfer = space;
                    if( xfer <= 0 ) xfer = 1;
                    RAtoms[donor].charge += xfer;
                    RAtoms[accep].charge -= xfer;
                    RAtoms[donor].valenceCount -= xfer;
                    RAtoms[accep].valenceCount += xfer;
                    bondArr[*numBonds].a = cAtom;
                    bondArr[*numBonds].b = li;
                    bondArr[*numBonds].order = xfer;
                    bondArr[*numBonds].ionic = 1;
                    (*numBonds)++;
                    HasIonicBond = 1;
                } else
                {   int order = 1;
                    if( numLigs == 1 )
                    {   order = (remCenterNeed < lNeed) ? remCenterNeed : lNeed;
                        if( order < 1 ) order = 1;
                        if( order > 3 ) order = 3;
                    } else if( remCenterNeed > numLigs && lNeed >= 2 )
                    {   order = 2;
                        remCenterNeed -= 1;
                    }
                    bondArr[*numBonds].a = cAtom;
                    bondArr[*numBonds].b = li;
                    bondArr[*numBonds].order = order;
                    bondArr[*numBonds].ionic = (dEN >= 1.70) ? 1 : 0;
                    (*numBonds)++;
                }
            }
        }

        {   double lx[MAX_REACT_ATOMS] = {0}, ly[MAX_REACT_ATOMS] = {0}, lz[MAX_REACT_ATOMS] = {0};
            if( numLigs == 1 )
            {   lx[0] = bondLen * 0.55;
                if( isProduct ) RAtoms[cAtom].ex = ox - bondLen * 0.45;
                else            RAtoms[cAtom].sx = ox - bondLen * 0.45;
            } else if( numLigs == 2 )
            {   double deg = (lonePairs > 0) ? 52.25 : 90.0;
                double halfAng = deg * 0.01745329;
                lx[0] = -sin(halfAng) * bondLen; ly[0] = cos(halfAng) * bondLen;
                lx[1] =  sin(halfAng) * bondLen; ly[1] = cos(halfAng) * bondLen;
            } else if( numLigs == 3 )
            {   double dropY = (lonePairs > 0) ? (bondLen * 0.36) : 0.0;
                double rXZ = sqrt( bondLen * bondLen - dropY * dropY );
                for( k = 0; k < 3; k++ )
                {   double a = (6.2831853 * k) / 3.0;
                    lx[k] = cos(a) * rXZ; ly[k] = dropY; lz[k] = sin(a) * rXZ;
                }
            } else
            {   double d = bondLen / 1.7320508;
                double coords[4][3] = { {d,d,d}, {-d,-d,d}, {-d,d,-d}, {d,-d,-d} };
                for( k = 0; k < numLigs && k < 4; k++ )
                {   lx[k] = coords[k][0]; ly[k] = coords[k][1]; lz[k] = coords[k][2];
                }
                for( k = 4; k < numLigs; k++ )
                {   double a = (6.2831853 * k) / (double)numLigs;
                    lx[k] = cos(a) * bondLen; lz[k] = sin(a) * bondLen;
                }
            }

            for( k = 0; k < numLigs; k++ )
            {   int li = ligs[k];
                if( isProduct )
                {   RAtoms[li].ex = ox + lx[k];
                    RAtoms[li].ey = oy + ly[k];
                    RAtoms[li].ez = oz + lz[k];
                } else
                {   RAtoms[li].sx = ox + lx[k];
                    RAtoms[li].sy = oy + ly[k];
                    RAtoms[li].sz = oz + lz[k];
                }
            }
        }
    }
}

static int ParseAndLayoutSide( const char *sideStr, int isProduct, int mapFromExisting )
{
    char buf[256];
    char *tok;
    int molElems[12][MAX_REACT_ATOMS];
    int molSizes[12];
    int nMols = 0;
    int totalAtoms = 0;
    int m, k;

    strncpy( buf, sideStr, sizeof(buf) - 1 );
    buf[sizeof(buf) - 1] = '\0';

    tok = strtok( buf, "+" );
    while( tok && nMols < 12 )
    {   const char *p = tok;
        int coeff = 1;
        int baseElems[MAX_REACT_ATOMS];
        int baseN = 0;

        while( *p && isspace((unsigned char)*p) ) p++;
        if( !*p ) { tok = strtok( NULL, "+" ); continue; }

        if( isdigit((unsigned char)*p) )
        {   coeff = 0;
            while( isdigit((unsigned char)*p) )
                coeff = coeff * 10 + (*p++ - '0');
            if( coeff <= 0 ) coeff = 1;
        }

        while( *p )
        {   char sym[4] = {0};
            int sub = 1, eIdx, j;
            while( *p && isspace((unsigned char)*p) ) p++;
            if( !*p ) break;
            if( !isupper((unsigned char)*p) ) return -1;
            sym[0] = *p++;
            if( islower((unsigned char)*p) ) sym[1] = *p++;
            if( isdigit((unsigned char)*p) )
            {   sub = 0;
                while( isdigit((unsigned char)*p) )
                    sub = sub * 10 + (*p++ - '0');
                if( sub <= 0 ) sub = 1;
            }
            eIdx = LookupReactElem( sym );
            if( eIdx < 0 ) return -1;
            for( j = 0; j < sub && baseN < MAX_REACT_ATOMS; j++ )
                baseElems[baseN++] = eIdx;
        }

        for( m = 0; m < coeff && nMols < 12 && totalAtoms + baseN <= MAX_REACT_ATOMS; m++ )
        {   for( k = 0; k < baseN; k++ )
                molElems[nMols][k] = baseElems[k];
            molSizes[nMols] = baseN;
            totalAtoms += baseN;
            nMols++;
        }
        tok = strtok( NULL, "+" );
    }

    if( nMols == 0 ) return 0;

    if( !isProduct )
    {   NumRAtoms = 0;
        NumReactantBonds = 0;
        for( m = 0; m < nMols; m++ )
        {   int idx[MAX_REACT_ATOMS];
            double ang = (6.2831853 * m) / (double)nMols + 3.14159265;
            double spread = (nMols == 1) ? 0.0 : 175.0;
            double ox = cos(ang) * spread;
            double oy = sin(ang) * spread * 0.65;
            double oz = ((m % 2 == 0) ? -1.0 : 1.0) * 35.0;

            for( k = 0; k < molSizes[m]; k++ )
            {   int a = NumRAtoms++;
                RAtoms[a].elemIdx = molElems[m][k];
                RAtoms[a].charge = 0;
                RAtoms[a].valenceCount = ReactElems[molElems[m][k]].valence;
                idx[k] = a;
            }
            LayoutSingleMolecule( idx, molSizes[m], ox, oy, oz, 78.0, 0,
                                  ReactantBonds, &NumReactantBonds );
        }
        return NumRAtoms;
    } else if( mapFromExisting )
    {   int used[MAX_REACT_ATOMS] = {0};
        NumRBonds = 0;
        HasIonicBond = 0;
        for( m = 0; m < nMols; m++ )
        {   int idx[MAX_REACT_ATOMS];
            double spread = (nMols == 1) ? 0.0 : 145.0;
            double ox = (nMols == 1) ? 0.0 : (-spread + (2.0 * spread * m) / (double)(nMols - 1));
            double oy = (nMols > 2 && (m % 2 == 1)) ? -45.0 : ((nMols > 2) ? 35.0 : 0.0);
            double oz = ((m % 2 == 0) ? 1.0 : -1.0) * 25.0;
            int ok = 1;

            for( k = 0; k < molSizes[m]; k++ )
            {   int found = -1, a;
                for( a = 0; a < NumRAtoms; a++ )
                {   if( !used[a] && RAtoms[a].elemIdx == molElems[m][k] )
                    {   found = a;
                        used[a] = 1;
                        break;
                    }
                }
                if( found < 0 ) { ok = 0; break; }
                idx[k] = found;
            }
            if( !ok ) return 0;
            LayoutSingleMolecule( idx, molSizes[m], ox, oy, oz, 92.0, 1,
                                  (MolBond*)RBonds, &NumRBonds );
        }
        return 1;
    }
    return 0;
}

static int CountSideMolecules( const char *sideStr )
{
    char tmp[160];
    char *tok;
    int total = 0;
    strncpy( tmp, sideStr, sizeof(tmp) - 1 );
    tmp[sizeof(tmp) - 1] = '\0';
    tok = strtok( tmp, "+" );
    while( tok )
    {   const char *p = tok;
        int c = 1;
        while( *p && isspace((unsigned char)*p) ) p++;
        if( *p )
        {   if( isdigit((unsigned char)*p) )
            {   c = 0;
                while( isdigit((unsigned char)*p) )
                    c = c * 10 + (*p++ - '0');
                if( c <= 0 ) c = 1;
            }
            total += c;
        }
        tok = strtok( NULL, "+" );
    }
    return (total > 0) ? total : 1;
}

int StartReactionFromEquation( const char *eq )
{
    char buf[256];
    char *arrow;
    char leftSide[128] = "", rightSide[128] = "";

    if( !eq || !*eq ) return 0;
    strncpy( buf, eq, sizeof(buf) - 1 );
    buf[sizeof(buf) - 1] = '\0';

    ReactEquilibriumMode = 0;
    ReactPressureAtm = 1.0;
    arrow = strstr( buf, "<->" );
    if( !arrow ) arrow = strstr( buf, "<=>" );
    if( arrow )
    {   ReactEquilibriumMode = 1;
        *arrow = '\0';
        strncpy( leftSide, buf, sizeof(leftSide) - 1 );
        strncpy( rightSide, arrow + 3, sizeof(rightSide) - 1 );
        LeftGasMols = CountSideMolecules( leftSide );
        RightGasMols = CountSideMolecules( rightSide );
    } else
    {   arrow = strstr( buf, "->" );
        if( arrow )
        {   *arrow = '\0';
            strncpy( leftSide, buf, sizeof(leftSide) - 1 );
            strncpy( rightSide, arrow + 2, sizeof(rightSide) - 1 );
        } else
        {   strncpy( leftSide, buf, sizeof(leftSide) - 1 );
        }
        LeftGasMols = CountSideMolecules( leftSide );
        RightGasMols = CountSideMolecules( rightSide );
    }

    if( ParseAndLayoutSide( leftSide, 0, 0 ) <= 0 )
    {   /* Fallback: fjern tall/enheter som '8g ' foran atomene og prov igjen */
        char cleanLeft[128] = "";
        const char *cp = leftSide;
        int cj = 0;
        while( *cp && cj < 120 )
        {   if( isdigit((unsigned char)*cp) )
            {   while( isdigit((unsigned char)*cp) || *cp == '.' || *cp == ',' ) cp++;
                if( (*cp == 'g' || *cp == 'G') && !isalpha((unsigned char)cp[1]) ) cp++;
                else if( !strncasecmp(cp, "mol", 3) && !isalpha((unsigned char)cp[3]) ) cp += 3;
                else if( (*cp == 'l' || *cp == 'L') && !isalpha((unsigned char)cp[1]) ) cp++;
                while( *cp == ' ' ) cp++;
            }
            if( *cp ) cleanLeft[cj++] = *cp++;
        }
        cleanLeft[cj] = '\0';
        if( ParseAndLayoutSide( cleanLeft, 0, 0 ) <= 0 )
        {   snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(115), eq );
            return 0;
        }
    }

    if( !rightSide[0] || !ParseAndLayoutSide( rightSide, 1, 1 ) )
    {   int idx[MAX_REACT_ATOMS], i;
        NumRBonds = 0;
        HasIonicBond = 0;
        for( i = 0; i < NumRAtoms; i++ ) idx[i] = i;
        if( PredictBannerActive && !PredictWillReact )
        {   for( i = 0; i < NumRAtoms; i++ )
            {   RAtoms[i].ex = RAtoms[i].sx * 1.15;
                RAtoms[i].ey = RAtoms[i].sy * 1.15;
                RAtoms[i].ez = RAtoms[i].sz * 1.15;
            }
        } else
        {   LayoutSingleMolecule( idx, NumRAtoms, 0.0, 0.0, 0.0, 108.0, 1,
                                  (MolBond*)RBonds, &NumRBonds );
        }
    }

    strncpy( ReactionTitle, eq, sizeof(ReactionTitle) - 1 );
    ReactionTitle[sizeof(ReactionTitle) - 1] = '\0';
    ReactPhase = 0.0;
    ReactZoom = 1.0;
    ReactRotX = 0.25;
    ReactRotY = 0.0;
    ReactPaused = 0;
    ResetAll3DViews();
    ReactionViewActive = 1;
    ActiveMenu = -1;

    snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(111), ReactionTitle );
    return 1;
}

void OpenReactionDialog(void)
{
    FILE *fp = NULL;
    char scriptPath[600];
    char eqLine[256] = "";
    char cmd[800];
    const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";

    GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
    snprintf( cmd, sizeof(cmd), "python \"%s\" --reaction-builder --lang \"%s\"", scriptPath, lf );
#else
    snprintf( cmd, sizeof(cmd), "python3 \"%s\" --reaction-builder --lang \"%s\"", scriptPath, lf );
#endif

    fp = popen( cmd, "r" );
    if( fp )
    {   if( fgets(eqLine, sizeof(eqLine), fp) )
        {   size_t l = strlen(eqLine);
            while( l > 0 && (eqLine[l-1] == '\n' || eqLine[l-1] == '\r') )
                eqLine[--l] = '\0';
        }
        pclose( fp );
    }

    if( GuiWindow )
        SDL_RaiseWindow( GuiWindow );

    if( eqLine[0] != '\0' )
    {   StartReactionFromEquation( eqLine );
        TransferImage();
    }
}

static void ProjectReact3D( double x, double y, double z, int cx, int cy, double scale,
                            int *sx, int *sy, double *depth )
{
    double cy_rot = cos(ReactRotY), sy_rot = sin(ReactRotY);
    double cx_rot = cos(ReactRotX), sx_rot = sin(ReactRotX);
    double x1 = x * cy_rot + z * sy_rot;
    double z1 = -x * sy_rot + z * cy_rot;
    double y2 = y * cx_rot - z1 * sx_rot;
    double z2 = y * sx_rot + z1 * cx_rot;
    double persp = 650.0 / (650.0 + z2);

    *sx = cx + (int)(x1 * scale * persp);
    *sy = cy + (int)(y2 * scale * persp);
    *depth = z2;
}

static void DrawShadedBall( int cx, int cy, int rad, Pixel baseCol )
{
    int dy, dx;
    int br = (baseCol >> 16) & 0xFF;
    int bg = (baseCol >> 8)  & 0xFF;
    int bb =  baseCol        & 0xFF;
    int topY = MENU_H;
    double eqYield = 0.50;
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
            diff = fmax( 0.18, -0.45 * nx - 0.55 * ny + 0.70 * nz );
            spec = pow( fmax(0.0, -0.40 * nx - 0.50 * ny + 0.77 * nz), 18.0 );
            r = (int)fmin( 255.0, br * diff + 210.0 * spec );
            g = (int)fmin( 255.0, bg * diff + 210.0 * spec );
            b = (int)fmin( 255.0, bb * diff + 210.0 * spec );
            row[px] = ((Pixel)r << 16) | ((Pixel)g << 8) | (Pixel)b;
        }
    }
}

void DrawReactionSimulator(void)
{
    int topY = MENU_H;
    double eqYield = 0.50;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int cx = XRange / 2;
    int cy = (topY + botY) / 2 + 8;
    double scale = (fmin(XRange, botY - topY) / 480.0) * ReactZoom;
    double t, moveT, bondT;
    int phaseIdx;
    int i, j;
    double curX[MAX_REACT_ATOMS], curY[MAX_REACT_ATOMS], curZ[MAX_REACT_ATOMS];

    FillRectBuffer( 0, topY, XRange, botY - topY, 0x00070D19 );

    t = ReactPhase / 18.0;
    if( t > 1.0 ) t = 1.0;

    if( t < 0.38 )
    {   phaseIdx = 1;
        moveT = (t / 0.38) * 0.62;
        bondT = 0.0;
    } else if( t < 0.78 )
    {   double u = (t - 0.38) / 0.40;
        phaseIdx = 2;
        moveT = 0.62 + u * 0.38;
        bondT = u;
    } else
    {   phaseIdx = 3;
        moveT = 1.0;
        bondT = 1.0;
    }

    {   double effEa = ReactCatalyst ? (ReactBaseEa * 0.45) : ReactBaseEa;
        double availEnergy = 18.0 + (ReactTempC + 273.15) * 0.14;
        int barrierBlocked = (PredictBannerActive && PredictNeverReacts) || (PredictBannerActive && !PredictWillReact && availEnergy < effEa) || (availEnergy < effEa);
        if( barrierBlocked )
        {   /* Molekylene naermer seg energibarrieren og spretter tilbake uten a reagere */
            double bounce = sin( fmin(1.0, ReactPhase / 12.0) * 3.14159265 ) * 0.46;
            moveT = bounce;
            bondT = 0.0;
        } else
        {   moveT = moveT * moveT * (3.0 - 2.0 * moveT);
        }
    }

    for( i = 0; i < NumRAtoms; i++ )
    {   curX[i] = RAtoms[i].sx + (RAtoms[i].ex - RAtoms[i].sx) * moveT;
        curY[i] = RAtoms[i].sy + (RAtoms[i].ey - RAtoms[i].sy) * moveT;
        curZ[i] = RAtoms[i].sz + (RAtoms[i].ez - RAtoms[i].sz) * moveT;
    }

    if( bondT < 0.65 && NumReactantBonds > 0 )
    {   for( i = 0; i < NumReactantBonds; i++ )
        {   int a = ReactantBonds[i].a;
            int b = ReactantBonds[i].b;
            int x1, y1, x2, y2, s, ord;
            double d1, d2;
            Pixel rcol = ReactantBonds[i].ionic ? 0x00F59E0B : 0x0094A3B8;
            ProjectReact3D( curX[a], curY[a], curZ[a], cx, cy, scale, &x1, &y1, &d1 );
            ProjectReact3D( curX[b], curY[b], curZ[b], cx, cy, scale, &x2, &y2, &d2 );

            for( s = 0; s <= 32; s++ )
            {   double f = (double)s / 32.0;
                int px = x1 + (int)((x2 - x1) * f);
                int py = y1 + (int)((y2 - y1) * f);
                for( ord = 0; ord < ReactantBonds[i].order; ord++ )
                {   int off = (ord - (ReactantBonds[i].order - 1) / 2) * 5;
                    FillRectBuffer( px - 1, py + off - 1, 3, 3, rcol );
                }
            }
        }
    }

    if( bondT > 0.05 )
    {   for( i = 0; i < NumRBonds; i++ )
        {   int a = RBonds[i].a;
            int b = RBonds[i].b;
            int x1, y1, x2, y2, s, ord;
            double d1, d2;
            Pixel bcol = RBonds[i].ionic ? 0x00F59E0B : 0x0038BDF8;
            ProjectReact3D( curX[a], curY[a], curZ[a], cx, cy, scale, &x1, &y1, &d1 );
            ProjectReact3D( curX[b], curY[b], curZ[b], cx, cy, scale, &x2, &y2, &d2 );

            for( s = 0; s <= 40; s++ )
            {   double f = (double)s / 40.0;
                int px, py;
                if( RBonds[i].ionic && (s % 4) >= 2 ) continue;
                px = x1 + (int)((x2 - x1) * f);
                py = y1 + (int)((y2 - y1) * f);
                for( ord = 0; ord < RBonds[i].order; ord++ )
                {   int off = (ord - (RBonds[i].order - 1) / 2) * 5;
                    FillRectBuffer( px - 1, py + off - 1, 3, 3, bcol );
                }
            }
        }
    }

    for( i = 0; i < NumRAtoms; i++ )
    {   const ReactElemInfo *ei = &ReactElems[RAtoms[i].elemIdx];
        int sx, sy, a, totNuc, vCount;
        double depth;
        int nucR = (int)((10.0 + sqrt((double)ei->z) * 4.2) * scale);
        int shellR = (int)((36.0 + (ei->z > 2 ? 18.0 : 0.0)) * scale);
        char tag[24];

        ProjectReact3D( curX[i], curY[i], curZ[i], cx, cy, scale, &sx, &sy, &depth );

        for( a = 0; a < 72; a++ )
        {   double ang = (6.2831853 * a) / 72.0;
            int ex = sx + (int)(cos(ang) * shellR);
            int ey = sy + (int)(sin(ang) * shellR * 0.85);
            FillRectBuffer( ex, ey, 1, 1, 0x001E3A5F );
        }

        totNuc = ei->z + ei->neutrons;
        if( totNuc > 24 ) totNuc = 24;
        for( j = 0; j < totNuc; j++ )
        {   double phi = j * 2.39996 + ReactPhase * 0.6;
            double rr = (totNuc == 1) ? 0.0 : (nucR * 0.45 * sqrt((double)j / (double)totNuc));
            int nx = sx + (int)(cos(phi) * rr);
            int ny = sy + (int)(sin(phi) * rr);
            Pixel ncol = (j % 2 == 0) ? 0x00EF4444 : 0x003B82F6;
            DrawShadedBall( nx, ny, (int)fmax(3.0, nucR * 0.42), ncol );
        }

        vCount = ei->valence;
        for( j = 0; j < vCount; j++ )
        {   double orbAng = ReactPhase * 2.4 + (6.2831853 * j) / (double)vCount;
            double ex = curX[i] + cos(orbAng) * 48.0;
            double ey = curY[i] + sin(orbAng) * 42.0;
            double ez = curZ[i] + sin(orbAng * 1.3) * 28.0;
            int esx, esy;
            double edepth;

            if( RAtoms[i].charge > 0 && j < RAtoms[i].charge && bondT > 0.0 )
            {   int b;
                for( b = 0; b < NumRBonds; b++ )
                {   if( RBonds[b].ionic && (RBonds[b].a == i || RBonds[b].b == i) )
                    {   int partner = (RBonds[b].a == i) ? RBonds[b].b : RBonds[b].a;
                        double px = curX[partner] + cos(orbAng + 1.0) * 52.0;
                        double py = curY[partner] + sin(orbAng + 1.0) * 46.0;
                        double pz = curZ[partner] + sin(orbAng) * 25.0;
                        ex = ex + (px - ex) * bondT;
                        ey = ey + (py - ey) * bondT;
                        ez = ez + (pz - ez) * bondT;
                        break;
                    }
                }
            }

            ProjectReact3D( ex, ey, ez, cx, cy, scale, &esx, &esy, &edepth );
            DrawShadedBall( esx, esy, (int)fmax(3.0, 4.5 * scale), 0x0038BDF8 );
        }

        if( bondT > 0.7 && RAtoms[i].charge != 0 )
        {   if( RAtoms[i].charge == 1 ) snprintf( tag, sizeof(tag), "%s+", ei->sym );
            else if( RAtoms[i].charge == -1 ) snprintf( tag, sizeof(tag), "%s-", ei->sym );
            else if( RAtoms[i].charge > 1 ) snprintf( tag, sizeof(tag), "%s%d+", ei->sym, RAtoms[i].charge );
            else snprintf( tag, sizeof(tag), "%s%d-", ei->sym, -RAtoms[i].charge );
        } else
        {   snprintf( tag, sizeof(tag), "%s", ei->sym );
        }
        SetFontSize( 12 );
        DrawBoldText( sx - 10, sy - nucR - 18, tag, 4 );
    }

    if( bondT > 0.05 )
    {   for( i = 0; i < NumRBonds; i++ )
        {   int a, b, ord, pair;
            double mx, my, mz, dx, dy, dz;
            if( RBonds[i].ionic ) continue;
            a = RBonds[i].a;
            b = RBonds[i].b;
            mx = (curX[a] + curX[b]) * 0.5;
            my = (curY[a] + curY[b]) * 0.5;
            mz = (curZ[a] + curZ[b]) * 0.5;
            dx = curX[b] - curX[a];
            dy = curY[b] - curY[a];
            dz = curZ[b] - curZ[a];

            for( ord = 0; ord < RBonds[i].order; ord++ )
            {   for( pair = 0; pair < 2; pair++ )
                {   double ph = ReactPhase * 3.2 + ord * 1.1 + pair * 3.14159265;
                    double along = sin(ph) * 0.45 * bondT;
                    double perp  = sin(2.0 * ph) * 22.0 * bondT;
                    double ex = mx + dx * along - (dy * 0.01) * perp;
                    double ey = my + dy * along + perp;
                    double ez = mz + dz * along + cos(ph) * 18.0 * bondT;
                    int esx, esy;
                    double edepth;
                    ProjectReact3D( ex, ey, ez, cx, cy, scale, &esx, &esy, &edepth );
                    DrawShadedBall( esx, esy, (int)fmax(3.5, 5.0 * scale), 0x00FACC15 );
                }
            }
        }
    }

    SetFontSize( 14 );
    DrawBoldText( 16, topY + 12, ReactionTitle, 4 );

    SetFontSize( 12 );
    {   const char *phaseStr = ReactEquilibriumMode ? TR(205) : (phaseIdx == 1) ? TR(108) :
                               (phaseIdx == 2) ? (HasIonicBond ? TR(110) : TR(109)) :
                                                 TR(111);
        DrawBoldText( 16, topY + 34, phaseStr, 4 );
    }

    /* Vis prediksjonskort oppe til hoyre nar PredictAndSimulateReaction() ble brukt */
    if( PredictBannerActive )
    {   int boxW = 475;
        int boxH = (PredictHasLimiting || PredictAlternative[0]) ? 136 : 114;
        int bx = XRange - boxW - 14;
        int by = topY + 12;
        Pixel hdrCol = PredictWillReact ? 0x0010B981 : (PredictNeverReacts ? 0x00EF4444 : 0x00F59E0B);
        char l1[64], l2[64], l3[64], l4[64];

        if( bx > 180 )
        {   FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 3, hdrCol );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

            SetFontSize( 10 );
            DrawBoldText( bx + 10, by + 18, PredictWillReact ? TR(187) : (PredictNeverReacts ? TR(212) : TR(211)), 4 );
            snprintf( l1, sizeof(l1), "%s %s", TR(189), PredictEquation );
            snprintf( l2, sizeof(l2), "%s %s", TR(190), PredictConditions );
            snprintf( l3, sizeof(l3), "%s %s", TR(191), PredictTimeEst );
            snprintf( l4, sizeof(l4), "%s %s", TR(192), PredictMechanism );

            DrawBoldText( bx + 10, by + 38, l1, 4 );
            DrawBoldText( bx + 10, by + 58, l2, 4 );
            DrawBoldText( bx + 10, by + 78, l3, 4 );
            DrawBoldText( bx + 10, by + 98, l4, 4 );
            if( PredictHasLimiting )
                DrawBoldText( bx + 10, by + 118, PredictLimitingInfo, 4 );
            else if( PredictAlternative[0] )
                DrawBoldText( bx + 10, by + 118, PredictAlternative, 4 );
        }
    /* Eget kort for reell mengdeberegning (gram, mol, teoretisk utbytte og overskudd) oppe til venstre */
    if( PredictBannerActive && PredictReactantMassLine[0] != '\0' )
    {   int mx = 16;
        int my = topY + 54;
        int mw = 475;
        int mh = 76;
        FillRectBuffer( mx, my, mw, mh, 0x000F172A );
        FillRectBuffer( mx, my, mw, 3, 0x0038BDF8 );
        FillRectBuffer( mx, my + mh - 1, mw, 1, 0x00334155 );
        FillRectBuffer( mx, my, 1, mh, 0x00334155 );
        FillRectBuffer( mx + mw - 1, my, 1, mh, 0x00334155 );

        SetFontSize( 10 );
        DrawBoldText( mx + 10, my + 20, PredictReactantMassLine, 4 );
        DrawBoldText( mx + 10, my + 42, PredictYieldLine, 4 );
        DrawBoldText( mx + 10, my + 64, PredictExcessLine, 4 );
    }
    }

    /* Tegn Energidiagram (Ea og dH) + Temperatur- og Katalysatorstatus nederst til hoyre */
    {   int boxW = 290;
        int boxH = 132;
        int bx = XRange - boxW - 14;
        int by = botY - boxH - 12;
        double effEa = ReactCatalyst ? (ReactBaseEa * 0.45) : ReactBaseEa;
        double availEnergy = 18.0 + (ReactTempC + 273.15) * 0.14;
        int canPass = (!PredictBannerActive || PredictWillReact) && (availEnergy >= effEa);
        char tBuf[96], eaBuf[96];

        if( bx > 240 )
        {   int gx0 = bx + 20, gx1 = bx + boxW - 20;
            int gyBase = by + 92;
            int yReact = gyBase - 22;
            int yProd  = (ReactDeltaH < 0) ? (gyBase - 6) : (gyBase - 38);
            int yPeakUncat = by + 26;
            int yPeakCat   = by + 26 + (int)((yReact - (by + 26)) * 0.52);
            int yPeakAct   = ReactCatalyst ? yPeakCat : yPeakUncat;
            int s;

            FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

            SetFontSize( 10 );
            if( ReactEquilibriumMode )
                snprintf( tBuf, sizeof(tBuf), "T=%.0fC | P=%.0f atm | Yield: %.0f%%", ReactTempC, ReactPressureAtm, eqYield * 100.0 );
            else
                snprintf( tBuf, sizeof(tBuf), "T = %.0f C | %s", ReactTempC, ReactCatalyst ? TR(194) : TR(195) );
            DrawBoldText( bx + 10, by + 16, tBuf, 4 );

            /* Tegn energikurve fra Reaktant -> Overgangstilstand -> Produkt */
            for( s = 0; s <= 60; s++ )
            {   double u = (double)s / 60.0;
                int px = gx0 + (int)((gx1 - gx0) * u);
                double yCurve;
                if( u < 0.5 )
                {   double w = u / 0.5;
                    double smooth = w * w * (3.0 - 2.0 * w);
                    yCurve = yReact + (yPeakAct - yReact) * smooth;
                } else
                {   double w = (u - 0.5) / 0.5;
                    double smooth = w * w * (3.0 - 2.0 * w);
                    yCurve = yPeakAct + (yProd - yPeakAct) * smooth;
                }
                FillRectBuffer( px, (int)yCurve, 2, 2, ReactCatalyst ? 0x0010B981 : 0x0038BDF8 );

                /* Hvis katalysator er pa, vis den opprinnelige ukatalyserte Ea-toppen som stiplet linje */
                if( ReactCatalyst && (s % 3 == 0) )
                {   double yOrig = (u < 0.5)
                        ? (yReact + (yPeakUncat - yReact) * pow(u / 0.5, 2.0))
                        : (yPeakUncat + (yProd - yPeakUncat) * pow((u - 0.5) / 0.5, 2.0));
                    FillRectBuffer( px, (int)yOrig, 2, 1, 0x0064748B );
                }
            }

            /* Lysende energiprikk som folger reaksjonsforlopet */
            {   double prog = canPass ? fmin(1.0, ReactPhase / 18.0)
                                      : (sin(fmin(1.0, ReactPhase / 12.0) * 3.14159265) * 0.42);
                int dotX = gx0 + (int)((gx1 - gx0) * prog);
                double dotY = (prog < 0.5)
                    ? (yReact + (yPeakAct - yReact) * pow(prog / 0.5, 2.0))
                    : (yPeakAct + (yProd - yPeakAct) * pow((prog - 0.5) / 0.5, 2.0));
                FillRectBuffer( dotX - 4, (int)dotY - 4, 8, 8, canPass ? 0x00FACC15 : 0x00EF4444 );
            }

            snprintf( eaBuf, sizeof(eaBuf), "Ea: %.0f kJ/mol | dH: %+.0f kJ/mol", effEa, ReactDeltaH );
            if( ReactEquilibriumMode )
                DrawBoldText( bx + 10, by + boxH - 10, (eqYield > 0.56) ? TR(206) : ((eqYield < 0.44) ? TR(207) : TR(208)), 4 );
            else
                DrawBoldText( bx + 10, by + boxH - 10, canPass ? eaBuf : TR(196), 4 );
        }
    }

    SetFontSize( 10 );
    DrawBoldText( 16, botY - 22, ReactEquilibriumMode ? TR(209) : TR(197), 4 );
}
