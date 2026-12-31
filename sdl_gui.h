#include <stdint.h>
#ifndef SDL_GUI_H
#define SDL_GUI_H

#include <SDL.h>
#ifdef _WIN32
#ifndef strcasecmp
#define strcasecmp _stricmp
#endif
#ifndef strncasecmp
#define strncasecmp _strnicmp
#endif
#ifndef popen
#define popen _popen
#endif
#ifndef pclose
#define pclose _pclose
#endif
#endif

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


#include "rasmol.h"
#include "graphics.h"
#include "command.h"
#include "pixutils.h"
#include "molecule.h"
#include "abstree.h"

#define MENU_H           28
#define CMD_H            36
#define HIST_MAX         32
#define MAX_LANG_STRINGS 512
#define MAX_LANG_FILES   16
#define NUM_MENUS        8
#define ELEM_TABLE_LEN   119

typedef struct {
    const char *label;
    const char *cmd;
} MenuItem;

typedef struct {
    const char *title;
    int x, w;
    int count;
    MenuItem items[24];
} MenuCategory;

/* Delt tilstand mellom SDL-modulene */
extern SDL_Window *GuiWindow;
extern MenuCategory Menus[NUM_MENUS];

extern int ActiveMenu;
extern int ShowConsole;
extern int ShowMolInfo;
extern int AutoRotate;
extern int AutoDir;
extern int WindowMinimized;

extern char CmdInput[256];
extern char CmdStatus[256];
extern char CmdHistory[HIST_MAX][256];
extern int HistCount;
extern int HistPos;

extern int NumLangFiles;
extern int CurrentLangIdx;
extern char LangFileNames[MAX_LANG_FILES][64];

extern int AtomViewActive;
extern int AtomViewElem;
extern int64_t AtomViewSerNo;
extern char AtomViewName[16];
extern char AtomViewRes[16];
extern int64_t AtomViewResNo;
extern char AtomViewChain;
extern double AtomViewX, AtomViewY, AtomViewZ;
extern double AtomPhase;
extern double AtomZoom;
extern double AtomRotX;
extern double AtomRotY;

extern int NucleusViewActive;
extern double NucZoom;
extern double NucRotX;
extern double NucRotY;
extern int LastNucCX, LastNucCY, LastNucHitR;

/* Funksjoner i sdlwin.c */
void TransferImage(void);

/* Funksjoner i sdl_lang.c */
const char *TR( int idx );
void ScanLanguages(void);
void LoadLanguageFile( const char *filename );
void RebuildMenuLabels(void);

/* Funksjoner i sdl_ui.c */
void GetHelpScriptPath( char *out, size_t outSize );
void FillRectBuffer( int x, int y, int w, int h, Pixel col );
void DrawBoldText( int x, int y, const char *text, int col );
void DrawUI(void);
int HandleUIClick( int mx, int my );
void RunRasMolCmd( const char *cmd );

/* Funksjoner i sdl_atom3d.c */
void DrawAtomInspector(void);
void DrawNucleusInspector(void);
void OpenPeriodicTableDialog(void);
Atom __far *FindClickedAtom( int mx, int my );


/* Funksjoner i sdl_anaglyph.c */
extern int AnaglyphMode;
void ToggleAnaglyphMode(void);
void RenderInspectorAnaglyph( void (*drawFn)(void) );
void RenderMoleculeAnaglyph(void);


/* Funksjoner i sdl_cif.c */
int LoadCIFFile( const char *filename );


/* Funksjoner i sdl_fetch.c */
void FetchAndLoadPDB(void);

/* Funksjoner i sdl_measure.c */
void ClearMeasurement(void);
void HandleMeasureClick( Atom __far *aptr );
void DrawMeasurementsOverlay(void);


int RunNativeChoiceDialog( const char *title, const char *subtitle,
                           const char **optLabels, const char **optValues, int numOpts,
                           const char *inputPrompt, const char *okLabel,
                           char *outBuf, size_t outSize );
void OpenNativeHelpDialog(void);
int RunNativeFileDialog( int isSave, const char *title, char *outPath, size_t outSize );


extern int VseprViewActive;
extern double VseprZoom, VseprRotX, VseprRotY;
extern int VseprAutoRot;
void OpenVseprDialog(void);
void DrawVseprSimulator(void);
int HandleVseprKey( SDL_Keycode sym );


void OpenPubChemDialog(void);
int FetchPubChemByName( const char *rawName );
void ToggleBindingPocket( double radiusAng );
void ResetPocketState(void);
void GetInteractionCounts( int *hb, int *salt, int *metal );
void RunSmartMoleculeDetective(void);
int TryNaturalLanguageCommand( const char *raw );
void OpenExport3DDialog(void);
int ExportMolecule3DPrint( const char *format, const char *customPath );

void ResetAll3DViews(void);

#endif
