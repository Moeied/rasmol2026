#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "sdl_gui.h"
extern int LookupElementInfo( const char *sym, const char **outSym, double *outEneg );
extern const char *GetElementSymbolByZ( int z );
extern double GetElementEnegByZ( int z );


extern int ReactionViewActive;
extern int StartReactionFromEquation( const char *eq );

/* Global status som DrawReactionSimulator() leser for a vise prediksjonskortet */
int PredictBannerActive = 0;
int PredictWillReact = 1;
char PredictEquation[160] = "";
char PredictConditions[160] = "";
char PredictTimeEst[128] = "";
char PredictMechanism[160] = "";

int PredictHasLimiting = 0;
char PredictLimitingInfo[160] = "";


double ReactTempC = 25.0;
int ReactCatalyst = 0;
double ReactBaseEa = 20.0;
double ReactDeltaH = -120.0;


typedef struct {
    char raw[48];
    int coeff;
    int elemZ[12];
    int elemCnt[12];
    int numElems;
} ChemSpecies;

static int GcdInt( int a, int b )
{
    a = abs(a); b = abs(b);
    while( b != 0 ) { int t = b; b = a % b; a = t; }
    return (a > 0) ? a : 1;
}

/* Slår opp atomnummer Z fra grunnstoffsymbol (strengt case-sensitivt: Na, Cl, H, O...) */
static int LookupElemZ( const char *sym )
{
    return LookupElementInfo( sym, NULL, NULL );
}

/* Utleder valenselektroner (1..8) algoritmisk fra atomnummer Z */
static int GetValenceElectrons( int z )
{
    if( z <= 0 ) return 0;
    if( z == 1 ) return 1;
    if( z == 2 ) return 2; /* He: fullt 1s-skall */
    if( z <= 10 ) return z - 2;
    if( z <= 18 ) return z - 10;
    if( z <= 20 ) return z - 18;
    if( z <= 30 ) return 2; /* Overgangsmetaller: typisk +2/+3 */
    if( z <= 36 ) return z - 28;
    if( z <= 38 ) return z - 36;
    if( z <= 48 ) return 2;
    if( z <= 54 ) return z - 46;
    if( z <= 56 ) return z - 54;
    if( z <= 80 ) return 2;
    if( z <= 86 ) return z - 78;
    return 2;
}

static int IsNobleGasZ( int z )
{
    return (z == 2 || z == 10 || z == 18 || z == 36 || z == 54 || z == 86 || z == 118);
}

static int IsNonMetalZ( int z )
{
    return (z == 1 || z == 2 || (z >= 6 && z <= 10) ||
            (z >= 15 && z <= 18) || (z >= 34 && z <= 36) ||
            z == 53 || z == 54 || z == 85 || z == 86);
}

/* Parser en kjemisk formel (f.eks. "2HCl", "CH4", "Fe2O3", "NaOH") uten hardkoding */
static int ParseChemSpecies( const char *tok, ChemSpecies *sp )
{
    const char *p = tok;
    memset( sp, 0, sizeof(*sp) );
    while( *p && isspace((unsigned char)*p) ) p++;
    if( !*p ) return 0;

    strncpy( sp->raw, p, sizeof(sp->raw) - 1 );
    {   size_t rl = strlen(sp->raw);
        while( rl > 0 && isspace((unsigned char)sp->raw[rl - 1]) )
            sp->raw[--rl] = '\0';
    }
    sp->coeff = 1;
    if( isdigit((unsigned char)*p) )
    {   sp->coeff = 0;
        while( isdigit((unsigned char)*p) )
            sp->coeff = sp->coeff * 10 + (*p++ - '0');
        if( sp->coeff <= 0 ) sp->coeff = 1;
    }

    while( *p )
    {   char sym[4] = {0};
        while( *p && isspace((unsigned char)*p) ) p++;
        if( !*p ) break;
        int cnt = 0, z, idx = -1, k;
        if( !isupper((unsigned char)*p) )
            return 0; /* Ugyldig eller feil casing (f.eks. 'na' eller 'h') */
        sym[0] = *p++;
        if( islower((unsigned char)*p) )
            sym[1] = *p++;

        while( isdigit((unsigned char)*p) )
            cnt = cnt * 10 + (*p++ - '0');
        if( cnt <= 0 ) cnt = 1;

        z = LookupElemZ( sym );
        if( z <= 0 ) return 0;

        for( k = 0; k < sp->numElems; k++ )
            if( sp->elemZ[k] == z ) { idx = k; break; }
        if( idx < 0 )
        {   if( sp->numElems >= 12 ) return 0;
            idx = sp->numElems++;
            sp->elemZ[idx] = z;
        }
        sp->elemCnt[idx] += cnt;
    }
    return (sp->numElems > 0);
}

static int FindElemCountInSpecies( const ChemSpecies *sp, int z )
{
    int k;
    for( k = 0; k < sp->numElems; k++ )
        if( sp->elemZ[k] == z ) return sp->elemCnt[k];
    return 0;
}

static void FormatFormula( int z1, int n1, int z2, int n2, char *out, size_t outSz )
{
    char p1[16] = "", p2[16] = "";
    if( z1 > 0 )
    {   if( n1 > 1 ) snprintf( p1, sizeof(p1), "%s%d", GetElementSymbolByZ(z1), n1 );
        else         snprintf( p1, sizeof(p1), "%s",   GetElementSymbolByZ(z1) );
    }
    if( z2 > 0 )
    {   if( n2 > 1 ) snprintf( p2, sizeof(p2), "%s%d", GetElementSymbolByZ(z2), n2 );
        else         snprintf( p2, sizeof(p2), "%s",   GetElementSymbolByZ(z2) );
    }
    snprintf( out, outSz, "%s%s", p1, p2 );
}

static void BuildLimitingReactionEquation(
    int c1User, const char *sym1, int s1Stoich,
    int c2User, const char *sym2, int s2Stoich,
    int p1Stoich, const char *p1Sym,
    int p2Stoich, const char *p2Sym,
    char *outSimEq, size_t simSz,
    char *outDispEq, size_t dispSz )
{
    int batches1 = c1User / s1Stoich;
    int batches2 = c2User / s2Stoich;
    int batches  = (batches1 < batches2) ? batches1 : batches2;
    int rem1, rem2;
    char lhs[96] = "", rhs[96] = "";

    if( batches < 1 ) batches = 1;
    rem1 = c1User - batches * s1Stoich;
    rem2 = c2User - batches * s2Stoich;
    if( rem1 < 0 ) rem1 = 0;
    if( rem2 < 0 ) rem2 = 0;

    if( c1User > 1 ) snprintf( lhs, sizeof(lhs), "%d%s + ", c1User, sym1 );
    else             snprintf( lhs, sizeof(lhs), "%s + ", sym1 );
    if( c2User > 1 ) snprintf( lhs + strlen(lhs), sizeof(lhs) - strlen(lhs), "%d%s", c2User, sym2 );
    else             snprintf( lhs + strlen(lhs), sizeof(lhs) - strlen(lhs), "%s", sym2 );

    if( batches * p1Stoich > 1 ) snprintf( rhs, sizeof(rhs), "%d%s", batches * p1Stoich, p1Sym );
    else                         snprintf( rhs, sizeof(rhs), "%s", p1Sym );

    if( p2Sym && p2Sym[0] && p2Stoich > 0 )
    {   if( batches * p2Stoich > 1 ) snprintf( rhs + strlen(rhs), sizeof(rhs) - strlen(rhs), " + %d%s", batches * p2Stoich, p2Sym );
        else                         snprintf( rhs + strlen(rhs), sizeof(rhs) - strlen(rhs), " + %s", p2Sym );
    }

    if( rem1 > 0 )
    {   if( rem1 > 1 ) snprintf( rhs + strlen(rhs), sizeof(rhs) - strlen(rhs), " + %d%s", rem1, sym1 );
        else           snprintf( rhs + strlen(rhs), sizeof(rhs) - strlen(rhs), " + %s", sym1 );
    }
    if( rem2 > 0 )
    {   if( rem2 > 1 ) snprintf( rhs + strlen(rhs), sizeof(rhs) - strlen(rhs), " + %d%s", rem2, sym2 );
        else           snprintf( rhs + strlen(rhs), sizeof(rhs) - strlen(rhs), " + %s", sym2 );
    }

    snprintf( outSimEq, simSz, "%s -> %s", lhs, rhs );
    snprintf( outDispEq, dispSz, "%s", outSimEq );

    if( rem1 > 0 || rem2 > 0 )
    {   PredictHasLimiting = 1;
        if( rem1 > 0 )
            snprintf( PredictLimitingInfo, sizeof(PredictLimitingInfo), "%s %s | %s %d %s",
                      TR(201), sym2, TR(202), rem1, sym1 );
        else
            snprintf( PredictLimitingInfo, sizeof(PredictLimitingInfo), "%s %s | %s %d %s",
                      TR(201), sym1, TR(202), rem2, sym2 );
    } else if( c1User > 1 || c2User > 1 )
    {   PredictHasLimiting = 1;
        snprintf( PredictLimitingInfo, sizeof(PredictLimitingInfo), "%s", TR(203) );
    }
}

int PredictAndSimulateReaction( const char *input )
{
    char buf[256];
    char *arrow;
    ChemSpecies r[6];
    int nR = 0;
    char *tok;
    int i;

    if( !input ) return 0;
    strncpy( buf, input, sizeof(buf) - 1 );
    buf[sizeof(buf) - 1] = '\0';

    /* Hvis brukeren allerede skrev '->', send rett til vanlig simulator uten prediksjon */
    arrow = strstr( buf, "->" );
    if( arrow )
    {   PredictBannerActive = 0;
        return StartReactionFromEquation( buf );
    }

    tok = strtok( buf, "+" );
    while( tok && nR < 6 )
    {   if( ParseChemSpecies( tok, &r[nR] ) )
            nR++;
        tok = strtok( NULL, "+" );
    }

    if( nR == 0 )
    {   snprintf( CmdStatus, sizeof(CmdStatus), "Invalid element symbol (case-sensitive: use Na, Cl, H, O)" );
        return 0;
    }

    PredictBannerActive = 1;
    PredictWillReact = 1;
    PredictHasLimiting = 0;
    PredictLimitingInfo[0] = '\0';
    ReactCatalyst = 0;
    ReactTempC = 25.0;
    ReactBaseEa = 25.0;
    ReactDeltaH = -150.0;

    /* Regel 1: Edelgass-sjekk (fullt valensskall -> ingen reaksjon) */
    for( i = 0; i < nR; i++ )
    {   if( r[i].numElems == 1 && IsNobleGasZ( r[i].elemZ[0] ) )
        {   PredictWillReact = 0;
            snprintf( PredictEquation, sizeof(PredictEquation), "%s -> No Reaction (Inert Noble Gas)", input );
            snprintf( PredictConditions, sizeof(PredictConditions), "Any standard T/P (Full valence shell)" );
            snprintf( PredictTimeEst, sizeof(PredictTimeEst), "Infinite (No reaction)" );
            snprintf( PredictMechanism, sizeof(PredictMechanism), "%s has a complete octet/duet", GetElementSymbolByZ(r[i].elemZ[0]) );
            StartReactionFromEquation( input );
            PredictBannerActive = 1;
            snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(188), PredictEquation );
            return 1;
        }
    }

    /* Regel 2: Enkelt molekyl (dekomponering ved oppvarming hvis > 1 grunnstoff, ellers dimerisering) */
    if( nR == 1 )
    {   if( r[0].numElems == 1 && IsNonMetalZ(r[0].elemZ[0]) && r[0].elemCnt[0] == 1 )
        {   int z = r[0].elemZ[0];
            snprintf( PredictEquation, sizeof(PredictEquation), "2%s -> %s2", GetElementSymbolByZ(z), GetElementSymbolByZ(z) );
            snprintf( PredictConditions, sizeof(PredictConditions), "25 C, 1 atm (Spontaneous covalent pairing)" );
            snprintf( PredictTimeEst, sizeof(PredictTimeEst), "< 1 ms (Instantaneous)" );
            snprintf( PredictMechanism, sizeof(PredictMechanism), "Covalent radical recombination" );
            StartReactionFromEquation( PredictEquation );
            PredictBannerActive = 1;
            return 1;
        } else if( r[0].numElems >= 2 )
        {   int z1 = r[0].elemZ[0], c1 = r[0].elemCnt[0];
            int z2 = r[0].elemZ[1], c2 = r[0].elemCnt[1];
            snprintf( PredictEquation, sizeof(PredictEquation), "%s -> %d%s + %d%s",
                      r[0].raw, c1, GetElementSymbolByZ(z1), c2, GetElementSymbolByZ(z2) );
            ReactTempC = 500.0; ReactBaseEa = 140.0; ReactDeltaH = +180.0;
            snprintf( PredictConditions, sizeof(PredictConditions), "Thermal decomposition (> 450 C) or Electrolysis" );
            snprintf( PredictTimeEst, sizeof(PredictTimeEst), "Seconds to minutes at high T" );
            snprintf( PredictMechanism, sizeof(PredictMechanism), "Endothermic bond cleavage" );
            StartReactionFromEquation( PredictEquation );
            PredictBannerActive = 1;
            return 1;
        }
    }

    /* Regel 3: To reaktanter */
    if( nR == 2 )
    {   /* 3A: Forbrenning av hydrokarbon / organisk forbindelse (CxHyOz + O2 -> CO2 + H2O) */
        int idxOrg = -1, idxO2 = -1;
        for( i = 0; i < 2; i++ )
        {   if( r[i].numElems == 1 && r[i].elemZ[0] == 8 ) idxO2 = i;
            else if( FindElemCountInSpecies(&r[i], 6) > 0 && FindElemCountInSpecies(&r[i], 1) > 0 ) idxOrg = i;
        }
        if( idxOrg >= 0 && idxO2 >= 0 )
        {   int x = FindElemCountInSpecies( &r[idxOrg], 6 );
            int y = FindElemCountInSpecies( &r[idxOrg], 1 );
            int z = FindElemCountInSpecies( &r[idxOrg], 8 );
            int twoO2 = 2 * x + y / 2 - z;
            int mult = (twoO2 % 2 != 0 || y % 2 != 0) ? 2 : 1;
            int cOrg = mult;
            int cO2  = (twoO2 * mult) / 2;
            int cCO2 = x * mult;
            int cH2O = (y * mult) / 2;
            char orgStrip[48];
            const char *p = r[idxOrg].raw;
            while( isdigit((unsigned char)*p) ) p++;
            strncpy( orgStrip, p, sizeof(orgStrip) - 1 );
            orgStrip[sizeof(orgStrip) - 1] = '\0';

            char simEq[128];
            int uOrg = r[idxOrg].coeff;
            int uO2  = r[idxO2].coeff;
            if( uOrg == 1 && uO2 == 1 ) { uOrg = cOrg; uO2 = cO2; }
            BuildLimitingReactionEquation( uOrg, orgStrip, cOrg, uO2, "O2", cO2,
                                           cCO2, "CO2", cH2O, "H2O",
                                           simEq, sizeof(simEq), PredictEquation, sizeof(PredictEquation) );

            ReactTempC = 550.0; ReactBaseEa = 95.0; ReactDeltaH = -890.0;
            snprintf( PredictConditions, sizeof(PredictConditions), "Ignition spark / > 500 C, 1 atm O2 (Exothermic)" );
            snprintf( PredictTimeEst, sizeof(PredictTimeEst), "1 - 50 ms after ignition (Rapid combustion)" );
            snprintf( PredictMechanism, sizeof(PredictMechanism), "Free-radical chain oxidation" );
            StartReactionFromEquation( simEq );
            PredictBannerActive = 1;
            return 1;
        }

        /* 3B-Add: Organisk addisjon til umattet alkene/alkyn (CnH2n / CnH2n-2 + H2/X2/HX/H2O) */
        {   int idxUnsat = -1, idxAdd = -1;
            int piBonds = 0;
            for( i = 0; i < 2; i++ )
            {   int nC = FindElemCountInSpecies(&r[i], 6);
                int nH = FindElemCountInSpecies(&r[i], 1);
                if( nC >= 2 && r[i].numElems == 2 && nH > 0 )
                {   int du = (2 * nC + 2 - nH) / 2;
                    if( du >= 1 )
                    {   idxUnsat = i;
                        piBonds = du;
                    }
                }
            }
            if( idxUnsat >= 0 )
            {   int other = 1 - idxUnsat;
                /* Sjekk om den andre reaktanten er et addisjonsreagens (ikke ren O2 forbrenning) */
                if( !(r[other].numElems == 1 && r[other].elemZ[0] == 8) &&
                    (FindElemCountInSpecies(&r[other], 1) > 0 ||
                     FindElemCountInSpecies(&r[other], 9) > 0 ||
                     FindElemCountInSpecies(&r[other], 17) > 0 ||
                     FindElemCountInSpecies(&r[other], 35) > 0 ||
                     FindElemCountInSpecies(&r[other], 53) > 0) )
                {   int nC = FindElemCountInSpecies(&r[idxUnsat], 6);
                    int nH = FindElemCountInSpecies(&r[idxUnsat], 1);
                    int addMolCount = (r[other].coeff > 1 && r[other].coeff <= piBonds) ? r[other].coeff : piBonds;
                    int addH = FindElemCountInSpecies(&r[other], 1) * addMolCount;
                    int addO = FindElemCountInSpecies(&r[other], 8) * addMolCount;
                    int zHal = 0, addHal = 0, k;
                    char prodFormula[64] = "";
                    const char *unsatRaw = r[idxUnsat].raw;
                    const char *addRaw = r[other].raw;

                    while( isdigit((unsigned char)*unsatRaw) ) unsatRaw++;
                    while( isdigit((unsigned char)*addRaw) ) addRaw++;

                    for( k = 0; k < r[other].numElems; k++ )
                    {   int ez = r[other].elemZ[k];
                        if( ez != 1 && ez != 8 )
                        {   zHal = ez;
                            addHal = r[other].elemCnt[k] * addMolCount;
                        }
                    }

                    snprintf( prodFormula, sizeof(prodFormula), "C%dH%d", nC, nH + addH );
                    if( addO > 0 )
                    {   if( addO > 1 ) snprintf( prodFormula + strlen(prodFormula), sizeof(prodFormula) - strlen(prodFormula), "O%d", addO );
                        else           snprintf( prodFormula + strlen(prodFormula), sizeof(prodFormula) - strlen(prodFormula), "O" );
                    }
                    if( zHal > 0 && addHal > 0 )
                    {   if( addHal > 1 ) snprintf( prodFormula + strlen(prodFormula), sizeof(prodFormula) - strlen(prodFormula), "%s%d", GetElementSymbolByZ(zHal), addHal );
                        else             snprintf( prodFormula + strlen(prodFormula), sizeof(prodFormula) - strlen(prodFormula), "%s", GetElementSymbolByZ(zHal) );
                    }

                    if( addMolCount > 1 )
                        snprintf( PredictEquation, sizeof(PredictEquation), "%s + %d%s -> %s",
                                  unsatRaw, addMolCount, addRaw, prodFormula );
                    else
                        snprintf( PredictEquation, sizeof(PredictEquation), "%s + %s -> %s",
                                  unsatRaw, addRaw, prodFormula );

                    if( zHal > 0 && FindElemCountInSpecies(&r[other], 1) == 0 )
                    {   ReactTempC = 25.0; ReactBaseEa = 22.0; ReactDeltaH = -120.0;
                        snprintf( PredictConditions, sizeof(PredictConditions), "20 - 25 C, Dark / CCl4 (Electrophilic addition)" );
                        snprintf( PredictTimeEst, sizeof(PredictTimeEst), "< 1 s (Instantaneous decolorization)" );
                        snprintf( PredictMechanism, sizeof(PredictMechanism), "Pi-bond cleavage + %s addition across C=C", addRaw );
                    } else
                    {   ReactTempC = 150.0; ReactCatalyst = 1; ReactBaseEa = 65.0; ReactDeltaH = -136.0;
                        snprintf( PredictConditions, sizeof(PredictConditions), "100 - 180 C + Ni/Pd or H+ catalyst (1-5 atm)" );
                        snprintf( PredictTimeEst, sizeof(PredictTimeEst), "Seconds with catalyst (Pi -> Sigma)" );
                        snprintf( PredictMechanism, sizeof(PredictMechanism), "Catalytic addition across unsaturated C-C bond" );
                    }

                    StartReactionFromEquation( PredictEquation );
                    PredictBannerActive = 1;
                    return 1;
                }
            }
        }

        /* 3B: Syre (H + X) + Base (M + OH) -> Salt + H2O */
        if( r[0].numElems >= 2 && r[1].numElems >= 2 )
        {   int h0 = FindElemCountInSpecies(&r[0], 1), o0 = FindElemCountInSpecies(&r[0], 8);
            int h1 = FindElemCountInSpecies(&r[1], 1), o1 = FindElemCountInSpecies(&r[1], 8);
            if( (h0 > 0 && o0 == 0 && h1 > 0 && o1 > 0) || (h1 > 0 && o1 == 0 && h0 > 0 && o0 > 0) )
            {   int acidIdx = (o0 == 0) ? 0 : 1;
                int baseIdx = 1 - acidIdx;
                int zAn = r[acidIdx].elemZ[r[acidIdx].numElems - 1];
                int zCat = r[baseIdx].elemZ[0];
                char salt[32];
                FormatFormula( zCat, 1, zAn, 1, salt, sizeof(salt) );
                snprintf( PredictEquation, sizeof(PredictEquation), "%s + %s -> %s + H2O",
                          r[acidIdx].raw, r[baseIdx].raw, salt );
                ReactTempC = 25.0; ReactBaseEa = 12.0; ReactDeltaH = -57.0;
                snprintf( PredictConditions, sizeof(PredictConditions), "20 - 25 C, Aqueous solution (1 atm)" );
                snprintf( PredictTimeEst, sizeof(PredictTimeEst), "~ 1 ns (Diffusion-controlled proton transfer)" );
                snprintf( PredictMechanism, sizeof(PredictMechanism), "Acid-base neutralization (H+ + OH- -> H2O)" );
                StartReactionFromEquation( PredictEquation );
                PredictBannerActive = 1;
                return 1;
            }
        }

        /* 3C: Enkel substitusjon: Metall M1 + Salt/Syre (Cation M2 + Anion X) */
        if( (r[0].numElems == 1 && !IsNonMetalZ(r[0].elemZ[0]) && r[1].numElems == 2) ||
            (r[1].numElems == 1 && !IsNonMetalZ(r[1].elemZ[0]) && r[0].numElems == 2) )
        {   int mIdx = (r[0].numElems == 1) ? 0 : 1;
            int cIdx = 1 - mIdx;
            int zM1 = r[mIdx].elemZ[0];
            int zM2 = r[cIdx].elemZ[0];
            int zX  = r[cIdx].elemZ[1];
            double chi1 = GetElementEnegByZ(zM1);
            double chi2 = GetElementEnegByZ(zM2);

            if( chi1 >= chi2 )
            {   /* M1 er mer edelt / mer elektronegativt enn M2 -> ingen spontan fortrengning */
                PredictWillReact = 0;
                snprintf( PredictEquation, sizeof(PredictEquation), "%s + %s -> No Reaction (chi(%s)=%.2f >= chi(%s)=%.2f)",
                          GetElementSymbolByZ(zM1), r[cIdx].raw,
                          GetElementSymbolByZ(zM1), chi1, GetElementSymbolByZ(zM2), chi2 );
                snprintf( PredictConditions, sizeof(PredictConditions), "25 C, 1 atm (Thermodynamically unfavorable, dG > 0)" );
                snprintf( PredictTimeEst, sizeof(PredictTimeEst), "No spontaneous reaction" );
                snprintf( PredictMechanism, sizeof(PredictMechanism), "%s cannot reduce %s ions",
                          GetElementSymbolByZ(zM1), GetElementSymbolByZ(zM2) );
                StartReactionFromEquation( input );
                PredictBannerActive = 1;
                snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(188), PredictEquation );
                return 1;
            } else
            {   int q1 = GetValenceElectrons(zM1);
                int qX = 8 - GetValenceElectrons(zX);
                int g = GcdInt( q1, qX );
                int nM = qX / g, nX = q1 / g;
                char prodSalt[32];
                FormatFormula( zM1, nM, zX, nX, prodSalt, sizeof(prodSalt) );
                {   const char *pComp = r[cIdx].raw;
                    int uM = r[mIdx].coeff, uC = r[cIdx].coeff;
                    while( isdigit((unsigned char)*pComp) ) pComp++;
                    if( uM == 1 && uC == 1 ) { uM = 1; uC = (zM2 == 1) ? nX : 1; }
                    BuildLimitingReactionEquation( uM, GetElementSymbolByZ(zM1), 1,
                                                   uC, pComp, (zM2 == 1) ? nX : 1,
                                                   1, prodSalt,
                                                   1, (zM2 == 1) ? "H2" : GetElementSymbolByZ(zM2),
                                                   PredictEquation, sizeof(PredictEquation),
                                                   PredictEquation, sizeof(PredictEquation) );
                }

                snprintf( PredictConditions, sizeof(PredictConditions), "20 - 25 C, Aqueous solution (1 atm)" );
                snprintf( PredictTimeEst, sizeof(PredictTimeEst), (chi2 - chi1 > 0.8) ? "Seconds (Rapid)" : "Minutes (Moderate)" );
                snprintf( PredictMechanism, sizeof(PredictMechanism), "Single-displacement redox (%s oxidized)", GetElementSymbolByZ(zM1) );
                StartReactionFromEquation( PredictEquation );
                PredictBannerActive = 1;
                return 1;
            }
        }

        /* 3D: Syntese mellom to grunnstoffer (A + B -> AaBb) utledet fra valenselektroner */
        if( r[0].numElems == 1 && r[1].numElems == 1 )
        {   int zA = r[0].elemZ[0];
            int zB = r[1].elemZ[0];
            int metA = !IsNonMetalZ(zA);
            int metB = !IsNonMetalZ(zB);

            if( metA && metB )
            {   PredictWillReact = 0;
snprintf( PredictEquation, sizeof(PredictEquation), "%s + %s -> No Ionic/Covalent Bond (Metallic Alloy Only)",
GetElementSymbolByZ(zA), GetElementSymbolByZ(zB) );
snprintf( PredictConditions, sizeof(PredictConditions), "Melting point > 600 C for metallic alloy" );
snprintf( PredictTimeEst, sizeof(PredictTimeEst), "No chemical reaction at 25 C" );
snprintf( PredictMechanism, sizeof(PredictMechanism), "Both elements are electron donors" );
snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(188), PredictEquation );
return 1;
}
/* Sorter slik at kation / minst elektronegativt grunnstoff star forst */
if( metB || (!metA && GetElementEnegByZ(zB) < GetElementEnegByZ(zA)) )
{   int tmp = zA; zA = zB; zB = tmp; }
int valA = IsNonMetalZ(zA) ? ((zA == 1) ? 1 : (8 - GetValenceElectrons(zA))) : GetValenceElectrons(zA);
int valB = (zB == 1) ? 1 : (8 - GetValenceElectrons(zB));
if( valA <= 0 ) valA = 1;
if( valB <= 0 ) valB = 1;
int g = GcdInt( valA, valB );
int subA = valB / g;
int subB = valA / g;
char prod[32];
double dChi = fabs( GetElementEnegByZ(zB) - GetElementEnegByZ(zA) );
FormatFormula( zA, subA, zB, subB, prod, sizeof(prod) );
if( subA > 1 && subB > 1 )
snprintf( PredictEquation, sizeof(PredictEquation), "%d%s + %d%s -> %s",
subA, GetElementSymbolByZ(zA), subB, GetElementSymbolByZ(zB), prod );
else if( subA > 1 )
snprintf( PredictEquation, sizeof(PredictEquation), "%d%s + %s -> %s",
subA, GetElementSymbolByZ(zA), GetElementSymbolByZ(zB), prod );
else if( subB > 1 )
snprintf( PredictEquation, sizeof(PredictEquation), "%s + %d%s -> %s",
GetElementSymbolByZ(zA), subB, GetElementSymbolByZ(zB), prod );
else
snprintf( PredictEquation, sizeof(PredictEquation), "%s + %s -> %s",
GetElementSymbolByZ(zA), GetElementSymbolByZ(zB), prod );
if( dChi >= 1.70 )
{   snprintf( PredictConditions, sizeof(PredictConditions), "20 - 25 C, 1 atm (Exothermic ionic synthesis)" );
snprintf( PredictTimeEst, sizeof(PredictTimeEst), "< 1 ms (Instantaneous electron transfer)" );
snprintf( PredictMechanism, sizeof(PredictMechanism), "Ionic electron transfer (dChi = %.2f)", dChi );
} else if( zA == 7 || zB == 7 )
{   snprintf( PredictConditions, sizeof(PredictConditions), "400 - 450 C, 150 - 200 atm + Fe catalyst" );
snprintf( PredictTimeEst, sizeof(PredictTimeEst), "Seconds with catalyst (High N=N barrier)" );
snprintf( PredictMechanism, sizeof(PredictMechanism), "Catalytic covalent synthesis (dChi = %.2f)", dChi );
} else
{   snprintf( PredictConditions, sizeof(PredictConditions), "Activation spark / 25 - 300 C, 1 atm" );
snprintf( PredictTimeEst, sizeof(PredictTimeEst), "1 - 100 ms (Covalent bond formation)" );
snprintf( PredictMechanism, sizeof(PredictMechanism), "Covalent electron-pair sharing (dChi = %.2f)", dChi );
}
StartReactionFromEquation( PredictEquation );
PredictBannerActive = 1;
return 1;
}
}
/* Generell fallback for sammensatte reaktanter */
PredictWillReact = 1;
snprintf( PredictEquation, sizeof(PredictEquation), "%s -> Recombined Product", input );
snprintf( PredictConditions, sizeof(PredictConditions), "25 - 100 C, 1 atm" );
snprintf( PredictTimeEst, sizeof(PredictTimeEst), "Milliseconds to seconds" );
snprintf( PredictMechanism, sizeof(PredictMechanism), "Valence-driven rearrangement" );
StartReactionFromEquation( input );
PredictBannerActive = 1;
return 1;
}
