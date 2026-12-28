#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "rasmol.h"
#include "sdl_gui.h"

extern int ReactionViewActive;
extern int EnzymeViewActive;
extern int OrbitalViewActive;
extern int ElectroViewActive;
extern int CrystalViewActive;
extern int TitrationViewActive;
extern int IRSpecViewActive;
extern int NMRViewActive;
extern int MSViewActive;
extern int ConformViewActive;
extern int PhaseViewActive;
extern int DecayViewActive;

extern int PredictBannerActive;
extern char PredictEquation[160];
extern char PredictConditions[128];
extern char PredictMechanism[128];
extern char PredictReactantMassLine[128];
extern char PredictYieldLine[128];
extern char PredictExcessLine[128];

extern double TitrationVolAdded;
extern double PhaseTempC;
extern double PhasePressAtm;
extern double ConformAngleDeg;
extern double DecayHalfLivesElapsed;

int LabQuizActive = 0;
static int QuizIndex = 0;
static int QuizScore = 0;
static int QuizAnswered = 0;
static int QuizChosenIdx = -1;

typedef struct {
    const char *topic;
    const char *question;
    const char *opts[4];
    int correctIdx;
    const char *explanation;
} LabQuizItem;

static const LabQuizItem QuizBank[] = {
    {
        "IR Spectroscopy",
        "Which absorption peak uniquely identifies a C=O carbonyl group in IR?",
        { "1) Broad peak at 3350 cm-1", "2) Sharp intense peak at ~1715 cm-1", "3) Weak peak at 2950 cm-1", "4) Peak at 650 cm-1" },
        1,
        "Carbonyl (C=O) double bonds have a large dipole change and absorb strongly near 1710-1740 cm-1."
    },
    {
        "1H-NMR Splitting (n+1 Rule)",
        "In ethanol (CH3-CH2-OH), what splitting pattern does the -CH2- group show?",
        { "1) Singlet (1 line)", "2) Doublet (2 lines)", "3) Triplet (3 lines)", "4) Quartet (4 lines, 1:3:3:1)" },
        3,
        "The -CH2- protons have 3 neighboring protons on -CH3. By the n+1 rule (3+1=4), they split into a quartet."
    },
    {
        "Mass Spectrometry (EI-MS)",
        "What is the base peak (m/z = 91, 100%) formed when toluene (C7H8) fragments?",
        { "1) Methyl cation [CH3]+ (m/z 15)", "2) Tropylium cation [C7H7]+ (m/z 91)", "3) Phenyl cation [C6H5]+ (m/z 77)", "4) Ethyl cation [C2H5]+ (m/z 29)" },
        1,
        "Loss of H. from toluene forms the resonance-stabilized 7-membered aromatic tropylium ring at m/z = 91."
    },
    {
        "Conformational Analysis",
        "Why is equatorial methylcyclohexane 7.6 kJ/mol more stable than axial?",
        { "1) Axial CH3 suffers 1,3-diaxial steric clash", "2) Equatorial bonds are shorter", "3) Axial CH3 breaks the ring", "4) Equatorial CH3 forms H-bonds" },
        0,
        "An axial substituent at C1 clashes sterically with the axial hydrogens at C3 and C5 (1,3-diaxial strain)."
    },
    {
        "Phase Diagrams & Triple Point",
        "Why does dry ice (solid CO2) sublime directly to gas at 1 atm pressure?",
        { "1) CO2 has no liquid phase at any pressure", "2) Its triple point is at 5.11 atm (> 1 atm)", "3) Its critical temperature is -100 C", "4) CO2 is a noble gas" },
        1,
        "Because CO2's triple point lies at 5.11 atm, liquid CO2 cannot exist at normal atmospheric pressure (1 atm)."
    },
    {
        "Radioactive Decay & Half-Life",
        "After 3 half-lives (3 T1/2), what percentage of the original parent nuclei remains?",
        { "1) 50.0 %", "2) 25.0 %", "3) 12.5 %", "4) 6.25 %" },
        2,
        "N(t) = N0 * (1/2)^3 = 1/8 = 12.5% remaining parent nuclei (87.5% has decayed into daughter nuclei)."
    },
    {
        "Organic Mechanisms (SN2)",
        "What stereochemical change occurs during a 1-step SN2 backside attack?",
        { "1) Complete retention of configuration", "2) Walden inversion (umbrella flip)", "3) 50:50 racemization", "4) Formation of a planar carbocation" },
        1,
        "The nucleophile attacks 180 degrees opposite the leaving group, inverting the tetrahedral stereocenter."
    },
    {
        "Ideal Gas Law (PV = nRT)",
        "In N2 + 3H2 -> 2NH3 at constant T and P, how many liters of NH3 form from 2 L N2 + 6 L H2?",
        { "1) 2.0 L NH3", "2) 4.0 L NH3", "3) 6.0 L NH3", "4) 8.0 L NH3" },
        1,
        "By Avogadro's law (V proportional to n), 2 L N2 + 6 L H2 react in a 1:3 ratio to yield 4.0 L NH3."
    }
};

#define NUM_QUIZ_ITEMS ((int)(sizeof(QuizBank) / sizeof(QuizBank[0])))

void ToggleLabQuiz(void)
{
    LabQuizActive = !LabQuizActive;
    if( LabQuizActive )
    {   QuizAnswered = 0;
        QuizChosenIdx = -1;
        snprintf( CmdStatus, sizeof(CmdStatus), "%s", TR(312) );
    }
}

void AnswerLabQuiz( int optIdx )
{
    const LabQuizItem *q = &QuizBank[QuizIndex % NUM_QUIZ_ITEMS];
    if( !LabQuizActive || optIdx < 0 || optIdx > 3 ) return;
    if( !QuizAnswered )
    {   QuizAnswered = 1;
        QuizChosenIdx = optIdx;
        if( optIdx == q->correctIdx )
            QuizScore++;
    }
}

void NextLabQuizQuestion(void)
{
    if( !LabQuizActive ) return;
    QuizIndex = (QuizIndex + 1) % NUM_QUIZ_ITEMS;
    QuizAnswered = 0;
    QuizChosenIdx = -1;
}

int HandleLabQuizClick( int mx, int my )
{
    int boxW = (XRange - 32 < 780) ? (XRange - 32) : 780;
    int boxH = 250;
    int bx = (XRange - boxW) / 2;
    int by = MENU_H + 14;
    int k;

    if( !LabQuizActive ) return 0;
    if( mx < bx || mx > bx + boxW || my < by || my > by + boxH )
        return 0;

    /* Lukk-knapp oppe til hoyre */
    if( mx >= bx + boxW - 115 && my <= by + 32 )
    {   LabQuizActive = 0;
        return 1;
    }

    /* Neste oppgave-knapp nede til hoyre */
    if( mx >= bx + boxW - 165 && my >= by + boxH - 36 )
    {   NextLabQuizQuestion();
        return 1;
    }

    /* Svaralternativer 1..4 */
    for( k = 0; k < 4; k++ )
    {   int oy = by + 66 + k * 30;
        if( my >= oy - 12 && my <= oy + 14 )
        {   AnswerLabQuiz( k );
            return 1;
        }
    }
    return 1;
}

void DrawLabQuizOverlay(void)
{
    const LabQuizItem *q = &QuizBank[QuizIndex % NUM_QUIZ_ITEMS];
    int boxW = (XRange - 32 < 780) ? (XRange - 32) : 780;
    int boxH = 250;
    int bx = (XRange - boxW) / 2;
    int by = MENU_H + 14;
    char hdr[160];
    int k;

    if( !LabQuizActive ) return;
    if( bx < 12 ) bx = 12;

    FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
    FillRectBuffer( bx, by, boxW, 3, 0x0010B981 );
    FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
    FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
    FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

    snprintf( hdr, sizeof(hdr), "[%d/%d] %s   |   %s %d",
              (QuizIndex % NUM_QUIZ_ITEMS) + 1, NUM_QUIZ_ITEMS, q->topic, TR(313), QuizScore );
    SetFontSize( 11 );
    DrawBoldText( bx + 16, by + 20, hdr, 4 );

    /* Lukk-knapp */
    FillRectBuffer( bx + boxW - 110, by + 8, 98, 22, 0x00334155 );
    SetFontSize( 9 );
    DrawBoldText( bx + boxW - 100, by + 22, TR(319), 4 );

    /* Sporsmal */
    SetFontSize( 11 );
    DrawBoldText( bx + 16, by + 44, q->question, 4 );

    /* 4 Svaralternativer */
    SetFontSize( 10 );
    for( k = 0; k < 4; k++ )
    {   int oy = by + 68 + k * 30;
        Pixel rowBg = 0x001E293B;
        if( QuizAnswered )
        {   if( k == q->correctIdx ) rowBg = 0x00065F46;
            else if( k == QuizChosenIdx ) rowBg = 0x007F1D1D;
        }
        FillRectBuffer( bx + 16, oy - 12, boxW - 32, 24, rowBg );
        DrawBoldText( bx + 24, oy + 4, q->opts[k], 4 );
    }

    /* Forklaring eller instruksjonslinje nederst */
    SetFontSize( 9 );
    if( QuizAnswered )
    {   char resBuf[180];
        snprintf( resBuf, sizeof(resBuf), "%s %s",
                  (QuizChosenIdx == q->correctIdx) ? TR(314) : TR(315), q->explanation );
        DrawBoldText( bx + 16, by + boxH - 34, resBuf, 4 );
    }
    DrawBoldText( bx + 16, by + boxH - 14, TR(316), 4 );

    /* Neste-knapp */
    FillRectBuffer( bx + boxW - 160, by + boxH - 32, 148, 24, 0x000284C7 );
    DrawBoldText( bx + boxW - 150, by + boxH - 16, TR(318), 4 );
}

void ExportLabReportFiles(void)
{
    char dirPath[600], mdPath[700], csvPath[700], stamp[32];
    const char *base = SDL_GetBasePath();
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    FILE *fmd, *fcsv;

    strftime( stamp, sizeof(stamp), "%Y%m%d_%H%M%S", tm_info );
    if( base && *base )
        snprintf( dirPath, sizeof(dirPath), "%sReports", base );
    else
        snprintf( dirPath, sizeof(dirPath), "Reports" );

#ifdef _WIN32
    mkdir( dirPath );
#else
    mkdir( dirPath, 0755 );
#endif

    snprintf( mdPath, sizeof(mdPath), "%s/rasmol_lab_report_%s.md", dirPath, stamp );
    snprintf( csvPath, sizeof(csvPath), "%s/rasmol_lab_data_%s.csv", dirPath, stamp );

    fmd = fopen( mdPath, "w" );
    fcsv = fopen( csvPath, "w" );

    if( fmd )
    {   fprintf( fmd, "# RasMol 2026 — Interactive Chemistry Lab Report\n\n" );
        fprintf( fmd, "* **Generated:** %s\n", stamp );
        fprintf( fmd, "* **Quiz Score:** %d / %d\n\n", QuizScore, NUM_QUIZ_ITEMS );

        if( PredictBannerActive || ReactionViewActive )
        {   fprintf( fmd, "## Chemical Reaction & Stoichiometry Analysis\n" );
            fprintf( fmd, "* **Equation:** `%s`\n", PredictEquation[0] ? PredictEquation : "3D Reaction Simulation" );
            if( PredictConditions[0] ) fprintf( fmd, "* **Conditions:** %s\n", PredictConditions );
            if( PredictMechanism[0] )  fprintf( fmd, "* **Mechanism:** %s\n", PredictMechanism );
            if( PredictReactantMassLine[0] ) fprintf( fmd, "* **Reactants:** %s\n", PredictReactantMassLine );
            if( PredictYieldLine[0] )        fprintf( fmd, "* **Theoretical Yield:** %s\n", PredictYieldLine );
            if( PredictExcessLine[0] )       fprintf( fmd, "* **Excess / Limiting:** %s\n", PredictExcessLine );
        } else if( TitrationViewActive )
{   fprintf( fmd, "## Acid-Base Titration Lab\n" );
fprintf( fmd, "* Titrant Volume Added: %.2f mL\n", TitrationVolAdded );
} else if( PhaseViewActive )
{   fprintf( fmd, "## Thermodynamic Phase Diagram (P/T)\n" );
fprintf( fmd, "* Temperature: %.2f C (%.2f K)\n", PhaseTempC, PhaseTempC + 273.15 );
fprintf( fmd, "* Pressure: %.4g atm\n", PhasePressAtm );
} else if( ConformViewActive )
{   fprintf( fmd, "## Conformational & Stereochemical Analysis\n" );
fprintf( fmd, "* Dihedral / Ring-Flip Angle: %.1f deg\n", ConformAngleDeg );
} else if( DecayViewActive )
{   fprintf( fmd, "## Radioactive Decay & Half-Life Analysis\n" );
fprintf( fmd, "* Elapsed Half-Lives: %.2f T1/2 (Remaining: %.2f %%)\n",
DecayHalfLivesElapsed, 100.0 * pow(0.5, DecayHalfLivesElapsed) );
} else if( Database )
{   fprintf( fmd, "## Loaded 3D Molecular Structure\n" );
fprintf( fmd, "* Molecule: %s\n", "Loaded PDB/mmCIF" );
fprintf( fmd, "* Total Atoms: %ld\n", (long)MainAtomCount );
} else
{   fprintf( fmd, "## Summary\n* Exported from RasMol 2026 Interactive 3D Chemistry Suite.\n" );
}
fclose( fmd );
}
if( fcsv )
{   fprintf( fcsv, "Parameter,Value,Unit\n" );
fprintf( fcsv, "Quiz_Score,%d,points\n", QuizScore );
if( PredictBannerActive || ReactionViewActive )
{   fprintf( fcsv, "Equation,\"%s\",-\n", PredictEquation );
fprintf( fcsv, "Yield,\"%s\",-\n", PredictYieldLine );
}
if( TitrationViewActive )
fprintf( fcsv, "Titration_Volume,%.2f,mL\n", TitrationVolAdded );
if( PhaseViewActive )
{   fprintf( fcsv, "Temperature,%.2f,C\n", PhaseTempC );
fprintf( fcsv, "Pressure,%.4g,atm\n", PhasePressAtm );
}
if( ConformViewActive )
fprintf( fcsv, "Dihedral_Angle,%.1f,deg\n", ConformAngleDeg );
if( DecayViewActive )
fprintf( fcsv, "Remaining_Nuclei,%.2f,percent\n", 100.0 * pow(0.5, DecayHalfLivesElapsed) );
fclose( fcsv );
}
snprintf( CmdStatus, sizeof(CmdStatus), "%s rasmol_lab_report_%s.md (.csv)", TR(317), stamp );
}
