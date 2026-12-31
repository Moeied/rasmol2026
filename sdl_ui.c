#include <png.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "sdl_gui.h"
extern int GL33Active;
extern int GL33AtomShaderMode;
extern int NativeDialogActive;
extern int LabQuizActive;
void ToggleLabQuiz(void);
void DrawLabQuizOverlay(void);
void ExportLabReportFiles(void);

extern int DecayViewActive;
extern double DecayTime;
extern double DecayZoom;
extern double DecayRotX;
extern double DecayRotY;
extern int DecayPaused;
extern double DecayHalfLivesElapsed;
int StartDecaySimulation( const char *arg );
void OpenDecayDialog(void);
void DrawDecaySimulator(void);

extern int PhaseViewActive;
extern double PhaseTime;
extern double PhaseZoom;
extern double PhaseRotX;
extern double PhaseRotY;
extern int PhasePaused;
extern double PhaseTempC;
extern double PhasePressAtm;
int StartPhaseSimulation( const char *arg );
void OpenPhaseDialog(void);
void DrawPhaseSimulator(void);
void JumpPhaseSpecialPoint(void);

extern int ConformViewActive;
extern double ConformAngleDeg;
extern double ConformZoom;
extern double ConformRotX;
extern double ConformRotY;
extern int ConformPaused;
int StartConformSimulation( const char *arg );
void OpenConformDialog(void);
void DrawConformSimulator(void);

extern int MSViewActive;
extern double MSPhase;
extern double MSZoom;
extern double MSRotX;
extern double MSRotY;
extern int MSPaused;
extern int MSSelectedPeak;
int StartMSSimulation( const char *arg );
void OpenMSDialog(void);
void DrawMSSimulator(void);

extern int NMRViewActive;
extern double NMRPhase;
extern double NMRZoom;
extern double NMRRotX;
extern double NMRRotY;
extern int NMRPaused;
extern int NMRSelectedPeak;
extern int NMRCarbonMode;
int StartNMRSimulation( const char *arg );
void OpenNMRDialog(void);
void DrawNMRSimulator(void);

extern int IRSpecViewActive;
extern double IRSpecPhase;
extern double IRSpecZoom;
extern double IRSpecRotX;
extern double IRSpecRotY;
extern int IRSpecPaused;
extern int IRSpecSelectedPeak;
int StartIRSpecSimulation( const char *arg );
void OpenIRSpecDialog(void);
void DrawIRSpecSimulator(void);

extern int TitrationViewActive;
extern double TitrationPhase;
extern double TitrationZoom;
extern double TitrationRotX;
extern double TitrationRotY;
extern int TitrationPaused;
extern double TitrationVolAdded;
extern int TitrationIndicator;
int StartTitrationSimulation( const char *arg );
void OpenTitrationDialog(void);
void DrawTitrationSimulator(void);

int PredictAndSimulateReaction( const char *input );
extern int PredictBannerActive;

/* Funksjoner i sdl_crystal.c */
extern int CrystalViewActive;
extern double CrystalPhase;
extern double CrystalZoom;
extern double CrystalRotX;
extern double CrystalRotY;
extern int CrystalPaused;
int StartCrystalSimulation( const char *arg );
void OpenCrystalDialog(void);
void DrawCrystalSimulator(void);


/* Funksjoner i sdl_electrochem.c */
extern int ElectroViewActive;
extern double ElectroPhase;
extern double ElectroZoom;
extern double ElectroRotX;
extern double ElectroRotY;
extern int ElectroPaused;
int StartElectroSimulation( const char *arg );
void OpenElectroDialog(void);
void DrawElectroSimulator(void);


/* Funksjoner i sdl_funcgroups.c */
extern int ShowFuncGroupsOverlay;
void ToggleFuncGroupsMode( int chiralOnly );
void DrawFuncGroupsOverlay(void);


/* Funksjoner i sdl_orbitals.c */
extern int OrbitalViewActive;
extern double OrbitalPhase;
extern double OrbitalZoom;
extern double OrbitalRotX;
extern double OrbitalRotY;
extern int OrbitalPaused;
int StartOrbitalSimulation( const char *arg );
void OpenOrbitalDialog(void);
void DrawOrbitalSimulator(void);


/* Funksjoner i sdl_hbonds.c */
extern int ShowHBondsOverlay;
void ToggleHBondsMode( int ligandOnly );
void DrawHBondsOverlay(void);
void ToggleBindingPocket( double radiusAng );
void RunSmartMoleculeDetective(void);
void OpenExport3DDialog(void);
int ExportMolecule3DPrint( const char *format, const char *customPath );
int TryNaturalLanguageCommand( const char *raw );
void ResetPocketState(void);
enum {
    FILTER_DISPLAY    = (1 << 0),
    FILTER_HBONDS     = (1 << 1),
    FILTER_POCKET     = (1 << 2),
    FILTER_FUNCGROUPS = (1 << 3),
    FILTER_COLOR      = (1 << 4),
    FILTER_OPT3D      = (1 << 5)
};
static unsigned int AppliedDisplayFilters = 0;




/* Funksjoner i sdl_enzyme.c */
extern int EnzymeViewActive;
extern double EnzymePhase;
extern double EnzymeZoom;
extern double EnzymeRotX;
extern double EnzymeRotY;
extern int EnzymePaused;
int StartEnzymeSimulation( const char *arg );
void OpenEnzymeDialog(void);
void DrawEnzymeSimulator(void);


/* Funksjoner i sdl_reaction.c */
extern int ReactionViewActive;
extern double ReactPhase;
extern double ReactZoom;
extern double ReactRotX;
extern double ReactRotY;
extern int ReactPaused;
int StartReactionFromEquation( const char *eq );
void OpenReactionDialog(void);
void DrawReactionSimulator(void);



extern char DataFileName[];

int ActiveMenu = -1;
int ShowConsole = 1;
int ShowMolInfo = 1;
int ShowCommandHelpOverlay = 0;
int AutoRotate = 1;
int AutoDir = 1;
char CmdInput[256] = "";
char CmdStatus[256] = "Skriv kommando + Enter";
char CmdHistory[HIST_MAX][256];
int HistCount = 0;
int HistPos = 0;

#define IsClose(u,v) (((u)>=(v)-1) && ((u)<=(v)+1))

static void AddHistory( const char *cmd )
{
    int i;
    if( !cmd || !*cmd ) return;
    if( HistCount > 0 && !strcmp(CmdHistory[HistCount - 1], cmd) )
    {   HistPos = HistCount;
        return;
    }
    if( HistCount < HIST_MAX )
    {   strncpy( CmdHistory[HistCount], cmd, 255 );
        CmdHistory[HistCount][255] = '\0';
        HistCount++;
    } else
    {   for( i = 1; i < HIST_MAX; i++ )
            strcpy( CmdHistory[i - 1], CmdHistory[i] );
        strncpy( CmdHistory[HIST_MAX - 1], cmd, 255 );
        CmdHistory[HIST_MAX - 1][255] = '\0';
    }
    HistPos = HistCount;
}

void GetHelpScriptPath( char *out, size_t outSize )
{
    char *base = SDL_GetBasePath();
    if( base )
    {   snprintf( out, outSize, "%srasmol_help.py", base );
        SDL_free( base );
    } else
    {   snprintf( out, outSize, "rasmol_help.py" );
    }
}

int RunNativeFileDialog( int isSave, const char *title, char *outPath, size_t outSize );

void ResetAll3DViews(void);

static void OpenPDBDialog(void)
{
    char path[512];
    char loadCmd[560];
    path[0] = 0;
    if( !FBuffer ) CreateImage();
    if( RunNativeFileDialog( 0, TR(1), path, sizeof(path) ) && path[0] != 0 )
    {   ResetAll3DViews();
        strncpy( CurLine, "zap", MAXLINELEN - 1 );
        CurLine[MAXLINELEN - 1] = 0;
        ExecuteCommand();
        snprintf( loadCmd, sizeof(loadCmd), "load \"%s\"", path );
        RunRasMolCmd( loadCmd );
        ReDrawFlag |= RFInitial | RFRefresh | RFColour;
        RefreshScreen();
        TransferImage();
    }
    if( GuiWindow )
        SDL_RaiseWindow( GuiWindow );
}

static void ShowAboutDialog(void)
{
    SDL_ShowSimpleMessageBox(
        SDL_MESSAGEBOX_INFORMATION,
        "Om RasMol 2.6",
        "RasMol Molecular Renderer v2.6b2\n"
        "Opprinnelig utviklet av Roger Sayle (August 1995)\n\n"
        "Kryssplattform SDL2-utgave med innebygd toppmeny,\n"
        "kommandolinje, historikk, periodesystem og 3D-atomvisning.",
        GuiWindow
    );
}

#include <time.h>

int RunNativeFileDialog( int isSave, const char *title, char *outPath, size_t outSize );
void OpenNativeHelpDialog(void);
void DrawUI(void);
static void SavePNGSnapshot(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int w = XRange;
    int h = botY - topY;
    char outName[512] = "";
    char dirCopy[512];
    char *slash;
    Pixel *snapCopy;
    FILE *fp;
    png_structp png_ptr;
    png_infop info_ptr;
    png_bytep row_buf;
    int x, y;

    if( !FBuffer || w <= 0 || h <= 0 ) return;

    /* 1. Ta en ren kopi av 3D-visningen/simulatoren FOR dialogboksen tegnes */
    snapCopy = (Pixel *)malloc( (size_t)w * (size_t)h * sizeof(Pixel) );
    if( !snapCopy ) return;
    memcpy( snapCopy, FBuffer + (Long)topY * XRange, (size_t)w * (size_t)h * sizeof(Pixel) );

    /* 2. Apne dialogboks for a velge mappe og filnavn */
    if( !RunNativeFileDialog( 1, TR(4), outName, sizeof(outName) ) || outName[0] == '\0' )
    {   free( snapCopy );
        return;
    }

    /* Opprett eventuell undermappe hvis den ikke finnes */
    strncpy( dirCopy, outName, sizeof(dirCopy) - 1 );
    dirCopy[sizeof(dirCopy) - 1] = '\0';
    slash = strrchr( dirCopy, '/' );
    if( !slash ) slash = strrchr( dirCopy, '\\' );
    if( slash )
    {   char mkCmd[600];
        *slash = '\0';
        if( dirCopy[0] != '\0' )
        {
#ifdef _WIN32
            snprintf( mkCmd, sizeof(mkCmd), "mkdir \"%s\" >nul 2>&1", dirCopy );
#else
            snprintf( mkCmd, sizeof(mkCmd), "mkdir -p \"%s\"", dirCopy );
#endif
            system( mkCmd );
        }
    }

    fp = fopen( outName, "wb" );
    if( !fp )
    {   free( snapCopy );
        snprintf( CmdStatus, sizeof(CmdStatus), "Error writing PNG: %s", outName );
        return;
    }

    png_ptr = png_create_write_struct( PNG_LIBPNG_VER_STRING, NULL, NULL, NULL );
    if( !png_ptr ) { free(snapCopy); fclose(fp); return; }

    info_ptr = png_create_info_struct( png_ptr );
    if( !info_ptr ) { png_destroy_write_struct(&png_ptr, NULL); free(snapCopy); fclose(fp); return; }

    if( setjmp(png_jmpbuf(png_ptr)) )
    {   png_destroy_write_struct( &png_ptr, &info_ptr );
        free( snapCopy );
        fclose( fp );
        return;
    }

    png_init_io( png_ptr, fp );
    png_set_IHDR( png_ptr, info_ptr, w, h, 8, PNG_COLOR_TYPE_RGB,
                  PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT );
    png_write_info( png_ptr, info_ptr );

    row_buf = (png_bytep)malloc( 3 * w );
    if( row_buf )
    {   for( y = 0; y < h; y++ )
        {   Pixel *row = snapCopy + (Long)y * w;
            for( x = 0; x < w; x++ )
            {   Pixel p = row[x];
                row_buf[x * 3 + 0] = (p >> 16) & 0xFF;
                row_buf[x * 3 + 1] = (p >> 8)  & 0xFF;
                row_buf[x * 3 + 2] =  p        & 0xFF;
            }
            png_write_row( png_ptr, row_buf );
        }
        free( row_buf );
    }

    png_write_end( png_ptr, NULL );
    png_destroy_write_struct( &png_ptr, &info_ptr );
    fclose( fp );
    free( snapCopy );

    snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(90), outName );
}

static void ExecSingleCmd( const char *c )
{
    strncpy( CurLine, c, MAXLINELEN - 1 );
    CurLine[MAXLINELEN - 1] = '\0';
    ExecuteCommand();
}

static void ResetDisplayLayers(void)
{
    ExecSingleCmd( "select all" );
    ExecSingleCmd( "wireframe off" );
    ExecSingleCmd( "spacefill off" );
    ExecSingleCmd( "backbone off" );
    ExecSingleCmd( "ribbons off" );
    ExecSingleCmd( "cartoons off" );
}


void ResetAll3DViews(void)
{
    AtomViewActive = 0;
    NucleusViewActive = 0;
    ReactionViewActive = 0;
    EnzymeViewActive = 0;
    OrbitalViewActive = 0;
    ElectroViewActive = 0;
    CrystalViewActive = 0;
    TitrationViewActive = 0;
    IRSpecViewActive = 0;
    NMRViewActive = 0;
    MSViewActive = 0;
    ConformViewActive = 0;
    PhaseViewActive = 0;
    DecayViewActive = 0;
    VseprViewActive = 0;
}

void RunRasMolCmd( const char *cmd )
{
    if( !cmd || !*cmd ) return;

    if( TryNaturalLanguageCommand(cmd) ) { AddHistory(cmd); return; }
    if( !strncasecmp(cmd, "pubchem ", 8) ) { AddHistory(cmd); FetchPubChemByName(cmd + 8); return; }
    if( !strncasecmp(cmd, "fetch name ", 11) ) { AddHistory(cmd); FetchPubChemByName(cmd + 11); return; }
    if( !strncasecmp(cmd, "load ", 5) )
    {   const char *p = cmd + 5;
        char path[512];
        int k = 0;
        while( *p == ' ' || *p == '"' ) p++;
        while( *p && *p != '"' && k < 511 ) path[k++] = *p++;
        path[k] = '\0';
        size_t plen = strlen( path );
        if( plen > 4 && !strcasecmp(path + plen - 4, ".cif") )
        {   AddHistory( cmd );
            AtomViewActive = 0; NucleusViewActive = 0; ReactionViewActive = 0; EnzymeViewActive = 0; OrbitalViewActive = 0; ElectroViewActive = 0; TitrationViewActive = 0; CrystalViewActive = 0;
            if( LoadCIFFile(path) )
            {   snprintf( CmdStatus, sizeof(CmdStatus), "CIF: %s", path );
                ReDrawFlag |= RFInitial | RFRefresh | RFColour;
                RefreshScreen();
            }
            else
                snprintf( CmdStatus, sizeof(CmdStatus), "Feil ved lesing av CIF: %s", path );
            TransferImage();
            return;
        }
    }
    if( !strcmp(cmd, "__RESET_DISPLAY__") )
    {   ResetAll3DViews();
        ResetPocketState();
        ShowFuncGroupsOverlay = 0;
        AnaglyphMode = 0;
        GL33AtomShaderMode = 0;
        ExecSingleCmd( "slab off" );
        ExecSingleCmd( "stereo off" );
        ExecSingleCmd( "reset" );
        ResetDisplayLayers();
        ExecSingleCmd( "select all" );
        ExecSingleCmd( "wireframe on" );
        ExecSingleCmd( "color cpk" );
        AppliedDisplayFilters = 0;
        snprintf( CmdStatus, sizeof(CmdStatus), "Alle filtre fjernet - standard startvisning gjenopprettet" );
        ReDrawFlag |= RFInitial | RFRefresh | RFColour;
        RefreshScreen();
        TransferImage();
        return;
    }
    if( !strncmp(cmd, "__DISP_", 7) )
    {   AppliedDisplayFilters |= FILTER_DISPLAY;   ResetDisplayLayers();
        if( !strcmp(cmd, "__DISP_WIRE__") )          ExecSingleCmd( "wireframe on" );
        else if( !strcmp(cmd, "__DISP_ATOMS__") )    ExecSingleCmd( "spacefill 65" );
        else if( !strcmp(cmd, "__DISP_BACKBONE__") ) ExecSingleCmd( "backbone 100" );
        else if( !strcmp(cmd, "__DISP_STICKS__") )   ExecSingleCmd( "wireframe 40" );
        else if( !strcmp(cmd, "__DISP_SPACE__") )    ExecSingleCmd( "spacefill" );
        else if( !strcmp(cmd, "__DISP_RIBBONS__") )  ExecSingleCmd( "ribbons" );
        else if( !strcmp(cmd, "__DISP_CARTOONS__") ) ExecSingleCmd( "cartoons" );
        ReDrawFlag |= RFRefresh;
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__TOGGLE_FUNCGROUPS__") || !strcasecmp(cmd, "groups") )
    {   if( cmd[0] != '_' ) AddHistory( cmd );
        AppliedDisplayFilters |= FILTER_FUNCGROUPS;
        ToggleFuncGroupsMode( 0 );
        TransferImage();
        return;
    }
    if( !strcasecmp(cmd, "groups chiral") || !strcasecmp(cmd, "chiral") )
    {   AddHistory( cmd );
        ToggleFuncGroupsMode( 1 );
        TransferImage();
        return;
    }
    if( !strcasecmp(cmd, "groups off") )
    {   AddHistory( cmd );
        ShowFuncGroupsOverlay = 1;
        ToggleFuncGroupsMode( 0 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__TOGGLE_POCKET__") || !strcasecmp(cmd, "pocket") )
    {   if( cmd[0] != '_' ) AddHistory( cmd );
        AppliedDisplayFilters |= FILTER_POCKET;
        ToggleBindingPocket( 0.0 );
        TransferImage();
        return;
    }
    if( !strncasecmp(cmd, "pocket ", 7) )
    {   AddHistory( cmd );
        if( !strcasecmp(cmd + 7, "off") ) ToggleBindingPocket( 0.0 );
        else ToggleBindingPocket( atof(cmd + 7) );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__TOGGLE_HBONDS__") || !strcasecmp(cmd, "hbonds") )
    {   if( cmd[0] != '_' ) AddHistory( cmd );
        AppliedDisplayFilters |= FILTER_HBONDS;
        ToggleHBondsMode( 0 );
        TransferImage();
        return;
    }
    if( !strcasecmp(cmd, "hbonds on") )
    {   AddHistory( cmd );
        ShowHBondsOverlay = 0;
        ToggleHBondsMode( 0 );
        TransferImage();
        return;
    }
    if( !strcasecmp(cmd, "hbonds off") )
    {   AddHistory( cmd );
        ShowHBondsOverlay = 1;
        ToggleHBondsMode( 0 );
        TransferImage();
        return;
    }
    if( !strcasecmp(cmd, "hbonds ligand") )
    {   AddHistory( cmd );
        ToggleHBondsMode( 1 );
        TransferImage();
        return;
    }
    if( !strcasecmp(cmd, "help") || !strcasecmp(cmd, "commands") || !strcmp(cmd, "?") )
    {   AddHistory( cmd );
        ShowCommandHelpOverlay = !ShowCommandHelpOverlay;
        snprintf( CmdStatus, sizeof(CmdStatus), "%s", TR(239) );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__TOGGLE_GL33__") || !strcasecmp(cmd, "gl") || !strcasecmp(cmd, "opengl") )
    {   AddHistory( cmd );
        GL33AtomShaderMode = !GL33AtomShaderMode;
        snprintf( CmdStatus, sizeof(CmdStatus), "OpenGL 3.3 Core GPU Shader: %s (Context: %s)",
                  GL33AtomShaderMode ? "ON (Ray-Traced 3D Spheres)" : "OFF (Hybrid 2D/3D)",
                  GL33Active ? "Active" : "Software Fallback" );
        TransferImage();
        return;
    }
    if( !strcasecmp(cmd, "gl on") )
    {   AddHistory( cmd );
        GL33AtomShaderMode = 1;
        snprintf( CmdStatus, sizeof(CmdStatus), "OpenGL 3.3 Core Ray-Traced GPU Spheres: ON" );
        TransferImage();
        return;
    }
    if( !strcasecmp(cmd, "gl off") )
    {   AddHistory( cmd );
        GL33AtomShaderMode = 0;
        snprintf( CmdStatus, sizeof(CmdStatus), "OpenGL 3.3 Core Ray-Traced GPU Spheres: OFF" );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__LAB_QUIZ__") || !strcasecmp(cmd, "quiz") || !strcasecmp(cmd, "challenge") )
    {   AddHistory( cmd );
        ToggleLabQuiz();
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__EXPORT_REPORT__") || !strcasecmp(cmd, "report") || !strcasecmp(cmd, "export") )
    {   AddHistory( cmd );
        ExportLabReportFiles();
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__DECAY_3D__") )
    {   ResetAll3DViews();
        OpenDecayDialog();
        return;
    }
    if( !strcasecmp(cmd, "decay") || !strcasecmp(cmd, "halflife") )
    {   AddHistory( cmd );
        StartDecaySimulation( "u238" );
        TransferImage();
        return;
    }
    if( !strncasecmp(cmd, "decay ", 6) )
    {   AddHistory( cmd );
        StartDecaySimulation( cmd + 6 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__PHASE_3D__") )
    {   ResetAll3DViews();
        OpenPhaseDialog();
        return;
    }
    if( !strcasecmp(cmd, "phase") )
    {   AddHistory( cmd );
        StartPhaseSimulation( "h2o" );
        TransferImage();
        return;
    }
    if( !strncasecmp(cmd, "phase ", 6) )
    {   AddHistory( cmd );
        StartPhaseSimulation( cmd + 6 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__CONFORM_3D__") )
    {   ResetAll3DViews();
        OpenConformDialog();
        return;
    }
    if( !strcasecmp(cmd, "conform") || !strcasecmp(cmd, "newman") || !strcasecmp(cmd, "chair") )
    {   AddHistory( cmd );
        StartConformSimulation( !strcasecmp(cmd, "chair") ? "cyclohexane" : "butane" );
        TransferImage();
        return;
    }
    if( !strncasecmp(cmd, "conform ", 8) )
    {   AddHistory( cmd );
        StartConformSimulation( cmd + 8 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__MS_3D__") )
    {   ResetAll3DViews();
        OpenMSDialog();
        return;
    }
    if( !strcasecmp(cmd, "ms") || !strcasecmp(cmd, "mass") )
    {   AddHistory( cmd );
        StartMSSimulation( "ethanol" );
        TransferImage();
        return;
    }
    if( !strncasecmp(cmd, "ms ", 3) )
    {   AddHistory( cmd );
        StartMSSimulation( cmd + 3 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__NMR_3D__") )
    {   ResetAll3DViews();
        OpenNMRDialog();
        return;
    }
    if( !strcasecmp(cmd, "nmr") )
    {   AddHistory( cmd );
        StartNMRSimulation( "ethanol" );
        TransferImage();
        return;
    }
    if( !strncasecmp(cmd, "nmr ", 4) )
    {   AddHistory( cmd );
        StartNMRSimulation( cmd + 4 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__IRSPEC_3D__") )
    {   ResetAll3DViews();
        OpenIRSpecDialog();
        return;
    }
    if( !strcasecmp(cmd, "ir") || !strcasecmp(cmd, "irspec") )
    {   AddHistory( cmd );
        StartIRSpecSimulation( "h2o" );
        TransferImage();
        return;
    }
    if( !strncasecmp(cmd, "ir ", 3) )
    {   AddHistory( cmd );
        StartIRSpecSimulation( cmd + 3 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__TITRATION_3D__") )
    {   ResetAll3DViews();   OpenTitrationDialog();
        return;
    }
    if( !strcasecmp(cmd, "titrate") || !strcasecmp(cmd, "titration") )
    {   AddHistory( cmd );
        StartTitrationSimulation( "hcl" );
        TransferImage();
        return;
    }
    if( !strncasecmp(cmd, "titrate ", 8) )
    {   AddHistory( cmd );
        StartTitrationSimulation( cmd + 8 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__CRYSTAL_3D__") )
    {   ResetAll3DViews();   OpenCrystalDialog();
        return;
    }
    if( !strcasecmp(cmd, "crystal") || !strcasecmp(cmd, "lattice") )
    {   AddHistory( cmd );
        StartCrystalSimulation( "nacl" );
        TransferImage();
        return;
    }
    if( !strncasecmp(cmd, "crystal ", 8) )
    {   AddHistory( cmd );
        StartCrystalSimulation( cmd + 8 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__ELECTRO_3D__") )
    {   ResetAll3DViews();   OpenElectroDialog();
        return;
    }
    if( !strcasecmp(cmd, "electrochem") || !strcasecmp(cmd, "redox") )
    {   AddHistory( cmd );
        StartElectroSimulation( "daniell" );
        TransferImage();
        return;
    }
    if( !strncasecmp(cmd, "electrochem ", 12) )
    {   AddHistory( cmd );
        StartElectroSimulation( cmd + 12 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__SMART_DETECT__") ) { RunSmartMoleculeDetective(); return; }
    if( !strcmp(cmd, "__VSEPR_3D__") ) { OpenVseprDialog(); return; }
    if( !strcasecmp(cmd, "vsepr") ) { AddHistory(cmd); OpenVseprDialog(); return; }
    if( !strcmp(cmd, "__ORBITALS_3D__") )
    {   ResetAll3DViews();   OpenOrbitalDialog();
        return;
    }
    if( !strcasecmp(cmd, "orbital") || !strcasecmp(cmd, "orbitals") )
    {   AddHistory( cmd );
        StartOrbitalSimulation( "sp3" );
        TransferImage();
        return;
    }
    if( !strncasecmp(cmd, "orbital ", 8) )
    {   AddHistory( cmd );
        StartOrbitalSimulation( cmd + 8 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__ENZYME_3D__") )
    {   ResetAll3DViews();   OpenEnzymeDialog();
        return;
    }
    if( !strcasecmp(cmd, "enzyme") )
    {   AddHistory( cmd );
        StartEnzymeSimulation( "current" );
        TransferImage();
        return;
    }
    if( !strncasecmp(cmd, "enzyme ", 7) )
    {   AddHistory( cmd );
        StartEnzymeSimulation( cmd + 7 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__PREDICT_3D__") )
    {   ResetAll3DViews();   FILE *fp = NULL;
        char scriptPath[600], choice[160] = "", pyCmd[800];
        const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";
        GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
        snprintf( pyCmd, sizeof(pyCmd), "python \"%s\" --predict-builder --lang \"%s\"", scriptPath, lf );
#else
        snprintf( pyCmd, sizeof(pyCmd), "python3 \"%s\" --predict-builder --lang \"%s\"", scriptPath, lf );
#endif
        fp = popen( pyCmd, "r" );
        if( fp )
        {   if( fgets(choice, sizeof(choice), fp) )
            {   size_t l = strlen(choice);
                while( l > 0 && (choice[l-1] == '\n' || choice[l-1] == '\r') ) choice[--l] = '\0';
            }
            pclose( fp );
        }
        if( GuiWindow ) SDL_RaiseWindow( GuiWindow );
        if( choice[0] != '\0' )
        {   TitrationViewActive = 0; CrystalViewActive = 0; ElectroViewActive = 0; OrbitalViewActive = 0; EnzymeViewActive = 0;
            PredictAndSimulateReaction( choice );
            TransferImage();
        }
        return;
    }
    if( !strncasecmp(cmd, "predict ", 8) )
    {   AddHistory( cmd );
        TitrationViewActive = 0; CrystalViewActive = 0; ElectroViewActive = 0; OrbitalViewActive = 0; EnzymeViewActive = 0;
        PredictAndSimulateReaction( cmd + 8 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__REACTION_3D__") )
    {   ResetAll3DViews();   OpenReactionDialog();
        return;
    }
    if( !strncasecmp(cmd, "react ", 6) )
    {   AddHistory( cmd );
        TitrationViewActive = 0; CrystalViewActive = 0; ElectroViewActive = 0; OrbitalViewActive = 0; EnzymeViewActive = 0; PredictAndSimulateReaction( cmd + 6 );
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__FETCH_PUBCHEM__") ) { OpenPubChemDialog(); return; }
    if( !strcmp(cmd, "__FETCH_PDB__") )
    {   FetchAndLoadPDB();
        return;
    }
    if( !strcmp(cmd, "__EXPORT_3D__") ) { OpenExport3DDialog(); return; }
    if( !strcasecmp(cmd, "export stl") ) { AddHistory(cmd); ExportMolecule3DPrint("stl", NULL); TransferImage(); return; }
    if( !strcasecmp(cmd, "export obj") ) { AddHistory(cmd); ExportMolecule3DPrint("obj", NULL); TransferImage(); return; }
    if( !strcmp(cmd, "__SAVE_PNG__") )
    {   TransferImage();
        SavePNGSnapshot();
        ReDrawFlag |= RFTransX;
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__TOGGLE_ANAGLYPH__") )
    {   ToggleAnaglyphMode();
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__TOGGLE_MOLINFO__") )
    {   ShowMolInfo = !ShowMolInfo;
        ReDrawFlag |= RFTransX;
        TransferImage();
        return;
    }
    if( !strncmp(cmd, "__LANG_", 7) )
    {   int li = atoi( cmd + 7 );
        if( li >= 0 && li < NumLangFiles )
        {   CurrentLangIdx = li;
            LoadLanguageFile( LangFileNames[li] );
            ReDrawFlag |= RFTransX;
            TransferImage();
        }
        return;
    }
    if( !strcmp(cmd, "__PERIODIC_TABLE__") )
    {   OpenPeriodicTableDialog();
        return;
    }
    if( !strcmp(cmd, "__SHOW_HELP__") )
    {   OpenNativeHelpDialog();
        ReDrawFlag |= RFTransX;
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__SHOW_ABOUT__") )
    {   ShowAboutDialog();
        ReDrawFlag |= RFTransX;
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__OPEN_PDB__") )
    {   OpenPDBDialog();
        ReDrawFlag |= RFTransX;
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__TOGGLE_ROT__") || !strcmp(cmd, "spin") )
    {   AutoRotate = !AutoRotate;
        snprintf( CmdStatus, sizeof(CmdStatus), "%s (%s)",
                  AutoRotate ? TR(50) : TR(51), AutoDir > 0 ? TR(52) : TR(53) );
        ReDrawFlag |= RFTransX;
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__ROT_RIGHT__") || !strcmp(cmd, "spin right") )
    {   AutoDir = 1; AutoRotate = 1;
        snprintf( CmdStatus, sizeof(CmdStatus), "%s (%s)", TR(50), TR(52) );
        ReDrawFlag |= RFTransX;
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__ROT_LEFT__") || !strcmp(cmd, "spin left") )
    {   AutoDir = -1; AutoRotate = 1;
        snprintf( CmdStatus, sizeof(CmdStatus), "%s (%s)", TR(50), TR(53) );
        ReDrawFlag |= RFTransX;
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__TOGGLE_CMD__") )
    {   ShowConsole = !ShowConsole;
        if( ShowConsole ) SDL_StartTextInput();
        else SDL_StopTextInput();
        ReDrawFlag |= RFTransX;
        TransferImage();
        return;
    }
    if( !strcmp(cmd, "__CLEAR_CMD__") )
    {   CmdInput[0] = '\0';
        CmdStatus[0] = '\0';
        ReDrawFlag |= RFTransX;
        TransferImage();
        return;
    }

    AddHistory( cmd );
    strncpy( CurLine, cmd, MAXLINELEN - 1 );
    CurLine[MAXLINELEN - 1] = '\0';
    if( ExecuteCommand() )
        RasMolExit();
    snprintf( CmdStatus, sizeof(CmdStatus), "OK: %s", cmd );
}


void FillRectBuffer( int x, int y, int w, int h, Pixel col )
{
    int ix, iy;
    int x2 = x + w;
    int y2 = y + h;

    if( !FBuffer ) return;
    if( x < 0 ) x = 0;
    if( y < 0 ) y = 0;
    if( x2 > XRange ) x2 = XRange;
    if( y2 > YRange ) y2 = YRange;

    for( iy = y; iy < y2; iy++ )
    {   Pixel *row = FBuffer + (Long)iy * XRange;
        for( ix = x; ix < x2; ix++ )
            row[ix] = col;
    }
}

void DrawBoldText( int x, int y, const char *text, int col )
{
    static short *UITextZBuf = NULL;
    static Long UITextZCap = 0;
    Long needed = (Long)XRange * YRange * sizeof(short);
    short *origDbuf = View.dbuf;
    Pixel *origFbuf = View.fbuf;
    int origXmax = View.xmax, origYmax = View.ymax, origYskip = View.yskip;

    if( !FBuffer || !text || !*text || XRange <= 0 || YRange <= 0 ) return;
    if( needed < (Long)3840 * 2160 * sizeof(short) )
        needed = (Long)3840 * 2160 * sizeof(short);

    if( !UITextZBuf || needed > UITextZCap )
    {   short *nb = (short*)realloc( UITextZBuf, needed + 4096 );
        if( !nb ) return;
        UITextZBuf = nb;
        UITextZCap = needed;
        memset( UITextZBuf, 0, needed );
    }

    memset( UITextZBuf, 0, (Long)XRange * YRange * sizeof(short) );
    View.fbuf = FBuffer;
    View.dbuf = UITextZBuf;
    View.xmax = XRange;
    View.ymax = YRange;
    View.yskip = XRange;

    DisplayString( x, y, 32000, (char*)text, col );
    DisplayString( x + 1, y, 32000, (char*)text, col );

    View.dbuf = origDbuf;
    View.fbuf = origFbuf;
    View.xmax = origXmax;
    View.ymax = origYmax;
    View.yskip = origYskip;
}

static void DrawMoleculeInfoPanel(void)
{
    int areaTop = MENU_H;
    int areaBot = ShowConsole ? (YRange - CMD_H) : YRange;
    int boxW = 258;
    int boxH = 224;
    int boxX = XRange - boxW - 16;
    int topY = areaTop + (areaBot - areaTop - boxH) / 2;
    int botY = areaBot - 10;
    int oldFont = FontSize;
    int nChains = 0, nGroups = 0;
    Long nAtoms = 0, nBonds = 0;
    Chain __far *chain;
    Group __far *group;
    Atom __far *aptr;
    Bond __far *bptr;
    char buf[128], shortName[36];

    if( !ShowMolInfo || !Database || (botY - topY) < boxH + 10 || XRange < 460 )
        return;

    for( chain = Database->clist; chain; chain = chain->cnext )
    {   nChains++;
        for( group = chain->glist; group; group = group->gnext )
        {   nGroups++;
            for( aptr = group->alist; aptr; aptr = aptr->anext )
                nAtoms++;
        }
    }
    for( bptr = Database->blist; bptr; bptr = bptr->bnext )
        nBonds++;

    FillRectBuffer( boxX, topY, boxW, boxH, 0x001B222E );
    FillRectBuffer( boxX, topY, boxW, 1, 0x005E81AC );
    FillRectBuffer( boxX, topY + boxH - 1, boxW, 1, 0x005E81AC );
    FillRectBuffer( boxX, topY, 1, boxH, 0x005E81AC );
    FillRectBuffer( boxX + boxW - 1, topY, 1, boxH, 0x005E81AC );

    SetFontSize( 11 );
    DrawBoldText( boxX + 10, topY + 22, TR(39), 4 );

    SetFontSize( 9 );
    strncpy( shortName, DataFileName[0] ? DataFileName : "-", 24 );
    shortName[24] = '\0';
    snprintf( buf, sizeof(buf), "%s: %s", TR(40), shortName );
    DrawBoldText( boxX + 10, topY + 48, buf, 4 );

    snprintf( buf, sizeof(buf), "%s: %d", TR(43), nChains );
    DrawBoldText( boxX + 10, topY + 76, buf, 4 );

    snprintf( buf, sizeof(buf), "%s: %d", TR(44), nGroups );
    DrawBoldText( boxX + 10, topY + 98, buf, 4 );

    snprintf( buf, sizeof(buf), "%s: %ld", TR(45), (long)nAtoms );
    DrawBoldText( boxX + 10, topY + 120, buf, 4 );

    snprintf( buf, sizeof(buf), "%s: %ld", TR(46), (long)nBonds );
    DrawBoldText( boxX + 10, topY + 142, buf, 4 );

    DrawBoldText( boxX + 10, topY + 188, TR(47), 4 );

    SetFontSize( oldFont );
}

static int IsMenuItemEnabled( int menuIdx, int itemIdx )
{
    int inSpecialView = (AtomViewActive || NucleusViewActive || ReactionViewActive ||
                         EnzymeViewActive || OrbitalViewActive || ElectroViewActive ||
                         CrystalViewActive || TitrationViewActive || IRSpecViewActive || NMRViewActive || MSViewActive || ConformViewActive || PhaseViewActive || DecayViewActive || VseprViewActive);
    const char *cmd = Menus[menuIdx].items[itemIdx].cmd;

    /* Display (1) og Colours (2) gjelder kun 3D-molekylvisning med innlastet molekyl */
    if( menuIdx == 1 || menuIdx == 2 )
        return (!inSpecialView && Database != NULL);

    /* File (0): Close Molecule og Save PNG krever innlastet molekyl (eller aktiv visning for PNG) */
    if( menuIdx == 0 )
    {   if( !strcmp(cmd, "zap") )
            return (Database != NULL && !inSpecialView);
        if( !strcmp(cmd, "__SAVE_PNG__") )
            return (Database != NULL || inSpecialView);
        if( !strcmp(cmd, "__EXPORT_3D__") )
            return (Database != NULL && !inSpecialView);
        return 1;
    }

    /* Options (3): Periodesystemet er alltid tilgjengelig; ovrige valg gjelder 3D-molekylvisning */
    if( menuIdx == 3 )
    {   if( !strcmp(cmd, "__PERIODIC_TABLE__") )
            return 1;
        return (!inSpecialView && Database != NULL);
    }

    /* 3D Simulation (4), Console (5), Language (6), Help (7): alltid tilgjengelig */
    return 1;
}

void DrawUI()
{
    int i, j;
    int oldFont = FontSize;
    Pixel bgBar    = 0x002B303A;
    Pixel bgDrop   = 0x00383E4A;
    Pixel bgActive = 0x004C566A;
    Pixel border   = 0x006C7A96;

    if( !FBuffer || XRange < 120 || YRange < 80 ) return;
    {   static Long DBufferCap = 0;
        Long reqDSize = (Long)XRange * YRange * sizeof(short);
        Long minDSize = (Long)3840 * 2160 * sizeof(short);
        if( reqDSize < minDSize ) reqDSize = minDSize;

        if( !DBuffer )
        {   DBuffer = (short*)malloc( reqDSize + 4096 );
            if( !DBuffer ) return;
            DBufferCap = reqDSize;
            memset( DBuffer, 0, reqDSize );
        } else if( reqDSize > DBufferCap )
        {   short *nd = (short*)realloc( DBuffer, reqDSize + 4096 );
            if( !nd ) return;
            DBuffer = nd;
            DBufferCap = reqDSize;
            memset( DBuffer, 0, reqDSize );
        }
    }
    View.fbuf = FBuffer;
    View.dbuf = DBuffer;
    View.xmax = XRange;
    View.ymax = YRange;
    View.yskip = XRange;
    static int pixInitDone = 0;
    if( !pixInitDone ) { InitialisePixUtils(); SetFontSize(11); pixInitDone = 1; }
    Lut[0] = 0x00000000; Lut[1] = 0x00404040;
    Lut[2] = 0x00808080; Lut[3] = 0x00C4C4C4; Lut[4] = 0x00FFFFFF;

    if( NativeDialogActive )
    {   /* Dialogboks tegnes i forgrunnen */
    } else if( VseprViewActive )
    {   DrawVseprSimulator();
    } else if( DecayViewActive )
    {   DrawDecaySimulator();
    } else if( PhaseViewActive )
    {   DrawPhaseSimulator();
    } else if( ConformViewActive )
    {   DrawConformSimulator();
    } else if( MSViewActive )
    {   DrawMSSimulator();
    } else if( NMRViewActive )
    {   DrawNMRSimulator();
    } else if( IRSpecViewActive )
    {   DrawIRSpecSimulator();
    } else if( TitrationViewActive )
    {   DrawTitrationSimulator();
    } else if( CrystalViewActive )
    {   DrawCrystalSimulator();
    } else if( ElectroViewActive )
    {   DrawElectroSimulator();
    } else if( OrbitalViewActive )
    {   DrawOrbitalSimulator();
    } else if( EnzymeViewActive )
    {   DrawEnzymeSimulator();
    } else if( ReactionViewActive )
    {   DrawReactionSimulator();
    } else if( NucleusViewActive )
    {   if( AnaglyphMode ) RenderInspectorAnaglyph( DrawNucleusInspector );
        else DrawNucleusInspector();
    } else if( AtomViewActive )
    {   if( AnaglyphMode ) RenderInspectorAnaglyph( DrawAtomInspector );
        else DrawAtomInspector();
    }
    else
    {   DrawHBondsOverlay();
        DrawFuncGroupsOverlay();
        DrawMeasurementsOverlay();
        DrawMoleculeInfoPanel();
    }

    if( LabQuizActive ) DrawLabQuizOverlay();

    /* Hurtigreferansekort for alle nye kjemikommandoer ('help' / 'commands') med dynamisk bredde og hoyde */
    if( ShowCommandHelpOverlay )
    {   int charW = 11;
        int maxCmdLen = 0, maxDescLen = 0;
        int k;

        /* 1. Mal faktisk bredde pa venstre kommando-kolonne og hoyre forklarings-kolonne */
        for( k = 0; k < 8; k++ )
        {   const char *txt = TR(240 + k);
            const char *sep = strstr( txt, "  " );
            int cLen = sep ? (int)(sep - txt) : 24;
            const char *desc = sep ? sep : ((strlen(txt) > 26) ? (txt + 26) : "");
            while( *desc == ' ' ) desc++;
            if( cLen > maxCmdLen ) maxCmdLen = cLen;
            if( (int)strlen(desc) > maxDescLen ) maxDescLen = (int)strlen(desc);
        }

        int col2Off = 18 + (maxCmdLen + 2) * charW;
        if( col2Off > (XRange - 24) / 2 ) col2Off = (XRange - 24) / 2;

        int desiredW = col2Off + maxDescLen * charW + 28;
        int titleW   = (int)strlen( TR(239) ) * 12 + 40;
        int footW    = (int)strlen( TR(248) ) * charW + 40;
        if( titleW > desiredW ) desiredW = titleW;
        if( footW  > desiredW ) desiredW = footW;

        int boxW = (desiredW < XRange - 24) ? desiredW : (XRange - 24);
        int maxDescChars = (boxW - col2Off - 24) / charW;
        int bx = (XRange - boxW) / 2;
        int by = MENU_H + 16;
        int curY = by + 48;

        if( maxDescChars < 16 ) maxDescChars = 16;
        if( bx < 12 ) bx = 12;

        /* 2. Beregn dynamisk hoyde basert pa eventuelle linjeskift */
        for( k = 0; k < 8; k++ )
        {   const char *txt = TR(240 + k);
            const char *sep = strstr( txt, "  " );
            const char *desc = sep ? sep : ((strlen(txt) > 26) ? (txt + 26) : "");
            int rem;
            while( *desc == ' ' ) desc++;
            rem = (int)strlen( desc );
            while( rem > maxDescChars )
            {   int sp = maxDescChars;
                while( sp > 8 && desc[sp] != ' ' ) sp--;
                if( sp <= 8 ) sp = maxDescChars;
                curY += 16;
                desc += sp;
                while( *desc == ' ' ) desc++;
                rem = (int)strlen( desc );
            }
            curY += 22;
        }
        int boxH = (curY - by) + 38;

        /* 3. Tegn dynamisk ramme */
        FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
        FillRectBuffer( bx, by, boxW, 3, 0x0038BDF8 );
        FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
        FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
        FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

        SetFontSize( 12 );
        DrawBoldText( bx + 18, by + 22, TR(239), 4 );

        /* 4. Tegn kommandoer og dynamisk ombrutte forklaringer i kolonne 2 */
        SetFontSize( 10 );
        curY = by + 48;
        for( k = 0; k < 8; k++ )
        {   const char *txt = TR(240 + k);
            const char *sep = strstr( txt, "  " );
            int cLen = sep ? (int)(sep - txt) : 24;
            char cmdCol[64];
            const char *desc = sep ? sep : ((strlen(txt) > 26) ? (txt + 26) : "");
            int rem;

            if( cLen > 60 ) cLen = 60;
            strncpy( cmdCol, txt, cLen );
            cmdCol[cLen] = '\0';
            DrawBoldText( bx + 18, curY, cmdCol, 4 );

            while( *desc == ' ' ) desc++;
            rem = (int)strlen( desc );
            while( rem > maxDescChars )
            {   int sp = maxDescChars;
                char chunk[128];
                while( sp > 8 && desc[sp] != ' ' ) sp--;
                if( sp <= 8 ) sp = maxDescChars;
                if( sp > 120 ) sp = 120;
                strncpy( chunk, desc, sp );
                chunk[sp] = '\0';
                DrawBoldText( bx + col2Off, curY, chunk, 4 );
                curY += 16;
                desc += sp;
                while( *desc == ' ' ) desc++;
                rem = (int)strlen( desc );
            }
            DrawBoldText( bx + col2Off, curY, desc, 4 );
            curY += 22;
        }

        DrawBoldText( bx + 18, by + boxH - 14, TR(248), 4 );
    }

    /* 1. Top Menu Bar */
    SetFontSize( 11 );
    FillRectBuffer( 0, 0, XRange, MENU_H, bgBar );
    FillRectBuffer( 0, MENU_H - 1, XRange, 1, border );

    for( i = 0; i < NUM_MENUS; i++ )
    {   if( ActiveMenu == i )
            FillRectBuffer( Menus[i].x - 2, 1, Menus[i].w, MENU_H - 2, bgActive );
        DrawBoldText( Menus[i].x + 6, 20, Menus[i].title, 4 );
    }

    /* 2. Active Dropdown */
    if( ActiveMenu >= 0 && ActiveMenu < NUM_MENUS )
    {   MenuCategory *m = &Menus[ActiveMenu];
        int dropW = 180;
        int itemH = 24;
        int dropH, dropX;

        for( j = 0; j < m->count; j++ )
        {   int lw = (int)strlen( m->items[j].label ) * 12 + 34;
            if( lw > dropW ) dropW = lw;
        }
        dropH = m->count * itemH + 6;
        dropX = m->x - 2;
        if( dropX + dropW > XRange - 4 ) dropX = XRange - dropW - 4;
        if( dropX < 2 ) dropX = 2;

        FillRectBuffer( dropX, MENU_H, dropW, dropH, bgDrop );
        FillRectBuffer( dropX, MENU_H, dropW, 1, border );
        FillRectBuffer( dropX, MENU_H + dropH - 1, dropW, 1, border );
        FillRectBuffer( dropX, MENU_H, 1, dropH, border );
        FillRectBuffer( dropX + dropW - 1, MENU_H, 1, dropH, border );

        for( j = 0; j < m->count; j++ )
        {   int iy = MENU_H + 3 + j * itemH;
            int textCol = IsMenuItemEnabled( ActiveMenu, j ) ? 4 : 2;
            DrawBoldText( dropX + 10, iy + 18, m->items[j].label, textCol );
        }
    }

    /* 3. Bottom Command Console */
    if( ShowConsole )
    {   char line[300];
        int topY = YRange - CMD_H;
        SetFontSize( 13 );
        FillRectBuffer( 0, topY, XRange, CMD_H, bgBar );
        FillRectBuffer( 0, topY, XRange, 1, border );

        if( CmdInput[0] != '\0' )
            snprintf( line, sizeof(line), "RasMol> %s_", CmdInput );
        else
            snprintf( line, sizeof(line), "RasMol> _   (%s)", CmdStatus );

        DrawBoldText( 10, YRange - 10, line, 4 );
    }

    SetFontSize( oldFont );
}

int HandleUIClick( int mx, int my )
{
    int i;

    if( ActiveMenu >= 0 && ActiveMenu < NUM_MENUS )
    {   MenuCategory *m = &Menus[ActiveMenu];
        int j, dropW = 180;
        int itemH = 24;
        int dropH, dropX;

        for( j = 0; j < m->count; j++ )
        {   int lw = (int)strlen( m->items[j].label ) * 12 + 34;
            if( lw > dropW ) dropW = lw;
        }
        dropH = m->count * itemH + 6;
        dropX = m->x - 2;
        if( dropX + dropW > XRange - 4 ) dropX = XRange - dropW - 4;
        if( dropX < 2 ) dropX = 2;

        if( mx >= dropX && mx < dropX + dropW &&
            my >= MENU_H && my < MENU_H + dropH )
        {   int idx = (my - (MENU_H + 3)) / itemH;
            if( idx >= 0 && idx < m->count && !IsMenuItemEnabled( ActiveMenu, idx ) )
            {   TransferImage();
                return 1;
            }
            ActiveMenu = -1;
            if( idx >= 0 && idx < m->count )
                RunRasMolCmd( m->items[idx].cmd );
            ReDrawFlag |= RFTransX;
            TransferImage();
            return 1;
        }
    }

    if( my < MENU_H )
    {   for( i = 0; i < NUM_MENUS; i++ )
        {   if( mx >= Menus[i].x - 2 && mx < Menus[i].x - 2 + Menus[i].w )
            {   ActiveMenu = (ActiveMenu == i) ? -1 : i;
                ReDrawFlag |= RFTransX;
                TransferImage();
                return 1;
            }
        }
        ActiveMenu = -1;
        ReDrawFlag |= RFTransX;
        TransferImage();
        return 1;
    }

    if( ShowConsole && my >= YRange - CMD_H )
    {   ActiveMenu = -1;
        ReDrawFlag |= RFTransX;
        SDL_StartTextInput();
        TransferImage();
        return 1;
    }

    if( ActiveMenu != -1 )
    {   ActiveMenu = -1;
        ReDrawFlag |= RFTransX;
        TransferImage();
        return 1;
    }

    return 0;
}

