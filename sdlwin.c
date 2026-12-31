/* sdlwin.c - RasMol2 SDL2 Core Display & Event Backend */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#define GRAPHICS
#include "sdl_gui.h"
extern int GL33Active;
extern int GL33AtomShaderMode;
int InitOpenGL33Backend( SDL_Window *win );
void PresentOpenGL33Frame( SDL_Window *win, int copyW, int copyH );
void ShutdownOpenGL33Backend(void);

extern int LabQuizActive;
int HandleLabQuizClick( int mx, int my );
void AnswerLabQuiz( int optIdx );
void NextLabQuizQuestion(void);

int HandleIRGraphClick( int mx, int my );
int HandleNMRGraphClick( int mx, int my );
int HandleMSGraphClick( int mx, int my );
int HandleTitrationGraphClick( int mx, int my );
int HandleConformGraphClick( int mx, int my );
int HandlePhaseGraphClick( int mx, int my );
int HandleDecayGraphClick( int mx, int my );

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
extern int PhaseAutoSweep;
int StartPhaseSimulation( const char *arg );
void OpenPhaseDialog(void);
void DrawPhaseSimulator(void);
void JumpPhaseSpecialPoint(void);

void StepPhaseParticles( double dt );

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

extern int ShowCommandHelpOverlay;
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
extern double ReactTempC;
extern int ReactEquilibriumMode;
extern double ReactPressureAtm;
extern int ReactCatalyst;

extern double ReactPhase;
extern double ReactZoom;
extern double ReactRotX;
extern double ReactRotY;
extern int ReactPaused;
int StartReactionFromEquation( const char *eq );
void OpenReactionDialog(void);
void DrawReactionSimulator(void);



SDL_Window *GuiWindow;
static SDL_Renderer *Renderer;
static SDL_Texture *Texture;

static SDL_Cursor *ArrowCursor;
static SDL_Cursor *CrossCursor;
static SDL_Cursor *WaitCursorPtr;

static int InitX, InitY;
int WindowMinimized = 0;

#define IsClose(u,v) (((u)>=(v)-1) && ((u)<=(v)+1))

static void __attribute__((unused)) FatalGraphicsError( char * ptr )
{
    char buffer[80];
    sprintf(buffer,"Graphics Error: %s!",ptr);
    RasMolFatalExit(buffer);
}

void AllocateColourMap(void)
{
}

static void ClampDial( int dial, Real value )
{
    register Real temp;
    temp = DialValue[dial] + value;
    if( temp > 1.0 ) DialValue[dial] = 1.0;
    else if( temp < -1.0 ) DialValue[dial] = -1.0;
    else DialValue[dial] = temp;
}

static void WrapDial( int dial, Real value )
{
    register Real temp;
    temp = DialValue[dial] + value;
    while( temp < -1.0 )  temp += 2.0;
    while( temp > 1.0 )   temp -= 2.0;
    DialValue[dial] = temp;
}

static void MouseMove( Uint32 buttons, Uint16 mods, int dx, int dy )
{
    if( mods & KMOD_SHIFT )
    {   if( buttons & SDL_BUTTON(SDL_BUTTON_LEFT) )
        {   if( dy )
            {   ClampDial( 3, (Real)dy/HRange );
                ReDrawFlag |= RFZoom;
            }
        } else if( buttons & (SDL_BUTTON(SDL_BUTTON_MIDDLE)|SDL_BUTTON(SDL_BUTTON_RIGHT)) )
            if( dx )
            {   WrapDial( 2, (Real)dx/WRange );
                ReDrawFlag |= RFRotateZ;
            }
    } else if( mods & KMOD_CTRL )
    {   if( buttons & SDL_BUTTON(SDL_BUTTON_LEFT) )
            if( dy )
            {   ClampDial( 7, (Real)dy/YRange );
                ReDrawFlag |= RFSlab;
            }
    } else
    {   if( buttons & SDL_BUTTON(SDL_BUTTON_LEFT) )
        {   if( dx )
            {   WrapDial( 1, (Real)dx/WRange );
                ReDrawFlag |= RFRotateY;
            }
            if( dy )
            {   WrapDial( 0, (Real)dy/HRange );
                ReDrawFlag |= RFRotateX;
            }
        } else if( buttons & (SDL_BUTTON(SDL_BUTTON_MIDDLE)|SDL_BUTTON(SDL_BUTTON_RIGHT)) )
        {   if( dx )
            {   ClampDial( 4, (Real)dx/XRange );
                ReDrawFlag |= RFTransX;
            }
            if( dy )
            {   ClampDial( 5, (Real)dy/YRange );
                ReDrawFlag |= RFTransY;
            }
        }
    }
}

static Long FBufferCap = 0;
static int NeedResizeTexture = 0;

void ResizeGuiWindow( int x, int y )
{
    Long needed;
    if( x < 120 ) x = 120;
    if( y < 80 )  y = 80;
    XRange = x;  WRange = XRange >> 1;
    YRange = y;  HRange = YRange >> 1;
    Range = MinFun( XRange, YRange );

    View.fbuf = FBuffer;
    View.xmax = XRange;
    View.ymax = YRange;
    View.yskip = XRange;

    needed = (Long)XRange * YRange * sizeof(Pixel);
    if( FBuffer && needed > FBufferCap )
    {   Pixel *nb = (Pixel*)realloc( FBuffer, needed + 4096 );
        if( nb )
        {   FBuffer = nb;
            FBufferCap = needed;
            memset( FBuffer, 0, needed );
        }
    }

    NeedResizeTexture = 1;
    ReDrawFlag |= RFReSize;
}

static int HeldButton;
static void ExitSpecial3DView(void)
{
    DecayViewActive = 0;
    VseprViewActive = 0;
    PhaseViewActive = 0;
    ConformViewActive = 0;
    MSViewActive = 0;
    NMRViewActive = 0;
    IRSpecViewActive = 0;
    TitrationViewActive = 0;
    CrystalViewActive = 0;
    ElectroViewActive = 0;
    OrbitalViewActive = 0;
    EnzymeViewActive = 0;
    ReactionViewActive = 0;
    NucleusViewActive = 0;
    AtomViewActive = 0;
    HeldButton = 0;
    if( !Database && FBuffer )
        memset( FBuffer, 0, (Long)XRange * YRange * sizeof(Pixel) );
    ReDrawFlag |= RFRefresh | RFTransX;
    TransferImage();
}

static void ProcessEvent( SDL_Event * event )
{
    switch( event->type )
    {   case(SDL_QUIT):
            RasMolExit();
            break;

        case(SDL_WINDOWEVENT):
            switch( event->window.event )
            {   case(SDL_WINDOWEVENT_MINIMIZED):
                case(SDL_WINDOWEVENT_HIDDEN):
                    WindowMinimized = 1;
                    break;

                case(SDL_WINDOWEVENT_RESTORED):
                case(SDL_WINDOWEVENT_SHOWN):
                    WindowMinimized = 0;
                    ReDrawFlag |= RFReSize;
                    break;

                case(SDL_WINDOWEVENT_SIZE_CHANGED):
                case(SDL_WINDOWEVENT_RESIZED):
                    if( !WindowMinimized && event->window.data1 > 0 && event->window.data2 > 0 )
                        ResizeGuiWindow( event->window.data1, event->window.data2 );
                    break;

                case(SDL_WINDOWEVENT_EXPOSED):
                    if( !WindowMinimized && Texture ) TransferImage();
                    break;
            }
            break;

        case(SDL_TEXTINPUT):
            if( !NucleusViewActive && !AtomViewActive && ShowConsole && !(SDL_GetModState() & KMOD_CTRL) )
            {   size_t len = strlen(CmdInput);
                if( len == 0 && event->text.text[0] == ' ' )
                    break;
                if( ReactionViewActive && (!ShowConsole || CmdInput[0] == '\0') && (event->text.text[0] == '+' || event->text.text[0] == '-') )
                    break;
                if( len + strlen(event->text.text) < sizeof(CmdInput) - 1 )
                {   strcat( CmdInput, event->text.text );
                    TransferImage();
                }
            }
            break;

        case(SDL_KEYDOWN):
            if( LabQuizActive )
            {   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   LabQuizActive = 0;
                    TransferImage();
                    break;
                }
                if( event->key.keysym.sym == SDLK_RETURN || event->key.keysym.sym == SDLK_KP_ENTER )
                {   NextLabQuizQuestion();
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && event->key.keysym.sym >= SDLK_1 && event->key.keysym.sym <= SDLK_4 )
                {   AnswerLabQuiz( event->key.keysym.sym - SDLK_1 );
                    TransferImage();
                    break;
                }
            }
            if( ShowCommandHelpOverlay &&
                (event->key.keysym.sym == SDLK_ESCAPE || event->key.keysym.sym == SDLK_RETURN || event->key.keysym.sym == SDLK_KP_ENTER) )
            {   ShowCommandHelpOverlay = 0;
                TransferImage();
                break;
            }
            if( event->key.keysym.sym == SDLK_HOME || event->key.keysym.sym == SDLK_F2 )
            {   if( VseprViewActive )
                {   VseprZoom = 1.0; VseprRotX = 0.32; VseprRotY = 0.45;
                } else if( DecayViewActive )
                {   DecayZoom = 1.0; DecayRotX = 0.25; DecayRotY = 0.35;
                } else if( PhaseViewActive )
                {   PhaseZoom = 1.0; PhaseRotX = 0.25; PhaseRotY = 0.35;
                } else if( ConformViewActive )
                {   ConformZoom = 1.0; ConformRotX = 0.25; ConformRotY = 0.35;
                } else if( MSViewActive )
                {   MSZoom = 1.0; MSRotX = 0.22; MSRotY = 0.0;
                } else if( NMRViewActive )
                {   NMRZoom = 1.0; NMRRotX = 0.22; NMRRotY = 0.0;
                } else if( IRSpecViewActive )
                {   IRSpecZoom = 1.0; IRSpecRotX = 0.22; IRSpecRotY = 0.0;
                } else if( TitrationViewActive )
                {   TitrationZoom = 1.0; TitrationRotX = 0.18; TitrationRotY = 0.0;
                } else if( CrystalViewActive )
                {   CrystalZoom = 1.0; CrystalRotX = 0.35; CrystalRotY = 0.45;
                } else if( ElectroViewActive )
                {   ElectroZoom = 1.0; ElectroRotX = 0.20; ElectroRotY = 0.0;
                } else if( OrbitalViewActive )
                {   OrbitalZoom = 1.0; OrbitalRotX = 0.25; OrbitalRotY = 0.0;
                } else if( EnzymeViewActive )
                {   EnzymeZoom = 1.0; EnzymeRotX = 0.20; EnzymeRotY = 0.0;
                } else if( ReactionViewActive )
                {   ReactZoom = 1.0; ReactRotX = 0.25; ReactRotY = 0.0;
                } else if( Database )
                {   RunRasMolCmd( "reset" );
                }
                snprintf( CmdStatus, sizeof(CmdStatus), "%s", TR(249) );
                TransferImage();
                break;
            }
            if( VseprViewActive )
            {   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   ExitSpecial3DView();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && HandleVseprKey(event->key.keysym.sym) )
                {   TransferImage();
                    break;
                }
            }
            if( DecayViewActive )
            {   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   ExitSpecial3DView();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0' || *CmdInput == ' ') && event->key.keysym.sym == SDLK_SPACE )
                {   *CmdInput = '\0';
                    DecayPaused = !DecayPaused;
                    TransferImage();
                    break;
                }
                if( event->key.keysym.sym == SDLK_TAB )
                {   DecayHalfLivesElapsed = floor(DecayHalfLivesElapsed) + 1.0;
                    if( DecayHalfLivesElapsed > 4.0 ) DecayHalfLivesElapsed = 0.0;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && event->key.keysym.sym == SDLK_RIGHT )
                {   DecayHalfLivesElapsed += 0.25;
                    if( DecayHalfLivesElapsed > 5.0 ) DecayHalfLivesElapsed = 5.0;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && event->key.keysym.sym == SDLK_LEFT )
                {   DecayHalfLivesElapsed -= 0.25;
                    if( DecayHalfLivesElapsed < 0.0 ) DecayHalfLivesElapsed = 0.0;
                    TransferImage();
                    break;
                }
            }
            if( PhaseViewActive )
            {   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   ExitSpecial3DView();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0' || *CmdInput == ' ') && event->key.keysym.sym == SDLK_SPACE )
                {   *CmdInput = '\0';
                    PhasePaused = !PhasePaused;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && event->key.keysym.sym == SDLK_a )
                {   PhaseAutoSweep = !PhaseAutoSweep;
                    TransferImage();
                    break;
                }
                if( event->key.keysym.sym == SDLK_TAB )
                {   PhaseAutoSweep = 0;
                    JumpPhaseSpecialPoint();
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') &&
                    (event->key.keysym.sym == SDLK_PLUS || event->key.keysym.sym == SDLK_EQUALS || event->key.keysym.sym == SDLK_KP_PLUS || event->key.keysym.sym == SDLK_UP) )
                {   PhaseTempC += 12.0;
                    if( PhaseTempC > 450.0 ) PhaseTempC = 450.0;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') &&
                    (event->key.keysym.sym == SDLK_MINUS || event->key.keysym.sym == SDLK_KP_MINUS || event->key.keysym.sym == SDLK_DOWN) )
                {   PhaseTempC -= 12.0;
                    if( PhaseTempC < -240.0 ) PhaseTempC = -240.0;
                    TransferImage();
                    break;
                }
                if( event->key.keysym.sym == SDLK_PAGEUP )
                {   PhasePressAtm *= 1.45;
                    if( PhasePressAtm > 320.0 ) PhasePressAtm = 320.0;
                    TransferImage();
                    break;
                }
                if( event->key.keysym.sym == SDLK_PAGEDOWN )
                {   PhasePressAtm *= 0.68;
                    if( PhasePressAtm < 0.0001 ) PhasePressAtm = 0.0001;
                    TransferImage();
                    break;
                }
            }
            if( ConformViewActive )
            {   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   ExitSpecial3DView();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0' || *CmdInput == ' ') && event->key.keysym.sym == SDLK_SPACE )
                {   *CmdInput = '\0';
                    ConformPaused = !ConformPaused;
                    TransferImage();
                    break;
                }
                if( event->key.keysym.sym == SDLK_TAB )
                {   ConformPaused = 1;
                    if( ConformAngleDeg < 50.0 ) ConformAngleDeg = 60.0;
                    else if( ConformAngleDeg < 110.0 ) ConformAngleDeg = 120.0;
                    else if( ConformAngleDeg < 170.0 ) ConformAngleDeg = 180.0;
                    else ConformAngleDeg = 0.0;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && event->key.keysym.sym == SDLK_RIGHT )
                {   ConformPaused = 1;
                    ConformAngleDeg += 15.0;
                    if( ConformAngleDeg >= 360.0 ) ConformAngleDeg -= 360.0;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && event->key.keysym.sym == SDLK_LEFT )
                {   ConformPaused = 1;
                    ConformAngleDeg -= 15.0;
                    if( ConformAngleDeg < 0.0 ) ConformAngleDeg += 360.0;
                    TransferImage();
                    break;
                }
            }
            if( MSViewActive )
            {   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   ExitSpecial3DView();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0' || *CmdInput == ' ') && event->key.keysym.sym == SDLK_SPACE )
                {   *CmdInput = '\0';
                    MSPaused = !MSPaused;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && event->key.keysym.sym == SDLK_RIGHT )
                {   MSSelectedPeak++;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && event->key.keysym.sym == SDLK_LEFT )
                {   MSSelectedPeak = (MSSelectedPeak > 0) ? (MSSelectedPeak - 1) : 7;
                    TransferImage();
                    break;
                }
            }
            if( NMRViewActive )
            {   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   ExitSpecial3DView();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0' || *CmdInput == ' ') && event->key.keysym.sym == SDLK_SPACE )
                {   *CmdInput = '\0';
                    NMRPaused = !NMRPaused;
                    TransferImage();
                    break;
                }
                if( event->key.keysym.sym == SDLK_TAB )
                {   NMRCarbonMode = !NMRCarbonMode;
                    NMRSelectedPeak = 0;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && event->key.keysym.sym == SDLK_RIGHT )
                {   NMRSelectedPeak++;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && event->key.keysym.sym == SDLK_LEFT )
                {   NMRSelectedPeak = (NMRSelectedPeak > 0) ? (NMRSelectedPeak - 1) : 7;
                    TransferImage();
                    break;
                }
            }
            if( IRSpecViewActive )
            {   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   ExitSpecial3DView();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0' || *CmdInput == ' ') && event->key.keysym.sym == SDLK_SPACE )
                {   *CmdInput = '\0';
                    IRSpecPaused = !IRSpecPaused;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && event->key.keysym.sym == SDLK_RIGHT )
                {   IRSpecSelectedPeak++;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && event->key.keysym.sym == SDLK_LEFT )
                {   IRSpecSelectedPeak = (IRSpecSelectedPeak > 0) ? (IRSpecSelectedPeak - 1) : 7;
                    TransferImage();
                    break;
                }
            }
            if( TitrationViewActive )
            {   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   ExitSpecial3DView();
                    break;
                }
                if( event->key.keysym.sym == SDLK_F5 ||
                    ((SDL_GetModState() & KMOD_CTRL) && event->key.keysym.sym == SDLK_r) ||
                    (!ShowConsole && event->key.keysym.sym == SDLK_r) )
                {   TitrationVolAdded = 0.0;
                    TitrationPaused = 0;
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0' || *CmdInput == ' ') && event->key.keysym.sym == SDLK_SPACE )
                {   *CmdInput = '\0';
                    TitrationPaused = !TitrationPaused;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && (event->key.keysym.sym == SDLK_PLUS || event->key.keysym.sym == SDLK_KP_PLUS ||
                    event->key.keysym.sym == SDLK_EQUALS || event->key.keysym.sym == SDLK_UP) )
                {   TitrationVolAdded = fmin( 55.0, TitrationVolAdded + 1.0 );
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || *CmdInput == '\0') && (event->key.keysym.sym == SDLK_MINUS || event->key.keysym.sym == SDLK_KP_MINUS ||
                    event->key.keysym.sym == SDLK_DOWN) )
                {   TitrationVolAdded = fmax( 0.0, TitrationVolAdded - 1.0 );
                    TransferImage();
                    break;
                }
                if( ((SDL_GetModState() & KMOD_CTRL) && event->key.keysym.sym == SDLK_i) ||
                    (!ShowConsole && event->key.keysym.sym == SDLK_i) )
                {   TitrationIndicator = !TitrationIndicator;
                    TransferImage();
                    break;
                }
            }
            if( CrystalViewActive )
            {   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   ExitSpecial3DView();
                    break;
                }
                if( event->key.keysym.sym == SDLK_F5 ||
                    ((SDL_GetModState() & KMOD_CTRL) && event->key.keysym.sym == SDLK_r) ||
                    (!ShowConsole && event->key.keysym.sym == SDLK_r) )
                {   CrystalPhase = 0.0;
                    CrystalPaused = 0;
                    break;
                }
                if( (!ShowConsole || CmdInput[0] == '\0' || CmdInput[0] == ' ') && event->key.keysym.sym == SDLK_SPACE )
                {   CmdInput[0] = '\0';
                    CrystalPaused = !CrystalPaused;
                    TransferImage();
                    break;
                }
            }
            if( ElectroViewActive )
            {   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   ExitSpecial3DView();
                    break;
                }
                if( event->key.keysym.sym == SDLK_F5 ||
                    ((SDL_GetModState() & KMOD_CTRL) && event->key.keysym.sym == SDLK_r) ||
                    (!ShowConsole && event->key.keysym.sym == SDLK_r) )
                {   ElectroPhase = 0.0;
                    ElectroPaused = 0;
                    break;
                }
                if( (!ShowConsole || CmdInput[0] == '\0' || CmdInput[0] == ' ') && event->key.keysym.sym == SDLK_SPACE )
                {   CmdInput[0] = '\0';
                    ElectroPaused = !ElectroPaused;
                    TransferImage();
                    break;
                }
            }
            if( OrbitalViewActive )
            {   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   ExitSpecial3DView();
                    break;
                }
                if( event->key.keysym.sym == SDLK_F5 ||
                    ((SDL_GetModState() & KMOD_CTRL) && event->key.keysym.sym == SDLK_r) ||
                    (!ShowConsole && event->key.keysym.sym == SDLK_r) )
                {   OrbitalPhase = 0.0;
                    OrbitalPaused = 0;
                    break;
                }
                if( (!ShowConsole || CmdInput[0] == '\0' || CmdInput[0] == ' ') && event->key.keysym.sym == SDLK_SPACE )
                {   CmdInput[0] = '\0';
                    OrbitalPaused = !OrbitalPaused;
                    TransferImage();
                    break;
                }
            }
            if( EnzymeViewActive )
            {   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   ExitSpecial3DView();
                    break;
                }
                if( event->key.keysym.sym == SDLK_F5 ||
                    ((SDL_GetModState() & KMOD_CTRL) && event->key.keysym.sym == SDLK_r) ||
                    (!ShowConsole && event->key.keysym.sym == SDLK_r) )
                {   EnzymePhase = 0.0;
                    EnzymePaused = 0;
                    break;
                }
                if( (!ShowConsole || CmdInput[0] == '\0' || CmdInput[0] == ' ') && event->key.keysym.sym == SDLK_SPACE )
                {   CmdInput[0] = '\0';
                    EnzymePaused = !EnzymePaused;
                    TransferImage();
                    break;
                }
            }
            if( ReactionViewActive )
            {
                if( (!ShowConsole || CmdInput[0] == '\0') && (event->key.keysym.sym == SDLK_PLUS || event->key.keysym.sym == SDLK_KP_PLUS ||
                    event->key.keysym.sym == SDLK_EQUALS || event->key.keysym.sym == SDLK_UP) )
                {   ReactTempC += 50.0;
                    if( ReactTempC > 2500.0 ) ReactTempC = 2500.0;
                    ReactPhase = 0.0;
                    TransferImage();
                    break;
                }
                if( (!ShowConsole || CmdInput[0] == '\0') && (event->key.keysym.sym == SDLK_MINUS || event->key.keysym.sym == SDLK_KP_MINUS ||
                    event->key.keysym.sym == SDLK_DOWN) )
                {   ReactTempC -= 50.0;
                    if( ReactTempC < -200.0 ) ReactTempC = -200.0;
                    ReactPhase = 0.0;
                    TransferImage();
                    break;
                }
                if( ReactEquilibriumMode && (((SDL_GetModState() & KMOD_CTRL) && event->key.keysym.sym == SDLK_p) ||
                    (!ShowConsole && event->key.keysym.sym == SDLK_p)) )
                {   if( ReactPressureAtm < 10.0 ) ReactPressureAtm = 50.0;
                    else if( ReactPressureAtm < 100.0 ) ReactPressureAtm = 200.0;
                    else ReactPressureAtm = 1.0;
                    TransferImage();
                    break;
                }
                if( ((SDL_GetModState() & KMOD_CTRL) && event->key.keysym.sym == SDLK_k) ||
                    (!ShowConsole && event->key.keysym.sym == SDLK_k) )
                {   ReactCatalyst = !ReactCatalyst;
                    ReactPhase = 0.0;
                    TransferImage();
                    break;
                }
   if( event->key.keysym.sym == SDLK_ESCAPE )
                {   ExitSpecial3DView();
                    break;
                }
                if( event->key.keysym.sym == SDLK_F5 ||
                    ((SDL_GetModState() & KMOD_CTRL) && event->key.keysym.sym == SDLK_r) ||
                    (!ShowConsole && event->key.keysym.sym == SDLK_r) )
                {   ReactPhase = 0.0;
                    ReactPaused = 0;
                    break;
                }
                if( (!ShowConsole || CmdInput[0] == '\0' || CmdInput[0] == ' ') && event->key.keysym.sym == SDLK_SPACE )
                {   CmdInput[0] = '\0';
                    ReactPaused = !ReactPaused;
                    TransferImage();
                    break;
                }
            }
            if( event->key.keysym.sym == SDLK_ESCAPE && NucleusViewActive )
            {   NucleusViewActive = 0;
                snprintf( CmdStatus, sizeof(CmdStatus), "%s", TR(72) );
                TransferImage();
                break;
            }
            if( event->key.keysym.sym == SDLK_ESCAPE && AtomViewActive )
            {   snprintf( CmdStatus, sizeof(CmdStatus), "%s", TR(49) );
                ExitSpecial3DView();
                break;
            }
            if( NucleusViewActive || AtomViewActive )
                break;

            if( (SDL_GetModState() & KMOD_CTRL) && event->key.keysym.sym == SDLK_o )
            {   ActiveMenu = -1;
                RunRasMolCmd( "__OPEN_PDB__" );
            } else if( event->key.keysym.sym == SDLK_TAB )
            {   RunRasMolCmd( "__TOGGLE_CMD__" );
            } else if( event->key.keysym.sym == SDLK_ESCAPE )
            {   if( ActiveMenu != -1 )
                {   ActiveMenu = -1;
                    ReDrawFlag |= RFTransX;
                    TransferImage();
                } else if( CmdInput[0] != '\0' )
                {   CmdInput[0] = '\0';
                    HistPos = HistCount;
                    TransferImage();
                }
            } else if( ShowConsole && event->key.keysym.sym == SDLK_UP )
            {   if( HistCount > 0 && HistPos > 0 )
                {   HistPos--;
                    strcpy( CmdInput, CmdHistory[HistPos] );
                    TransferImage();
                }
            } else if( ShowConsole && event->key.keysym.sym == SDLK_DOWN )
            {   if( HistPos < HistCount - 1 )
                {   HistPos++;
                    strcpy( CmdInput, CmdHistory[HistPos] );
                    TransferImage();
                } else if( HistPos == HistCount - 1 )
                {   HistPos = HistCount;
                    CmdInput[0] = '\0';
                    TransferImage();
                }
            } else if( ShowConsole && event->key.keysym.sym == SDLK_BACKSPACE )
            {   size_t len = strlen(CmdInput);
                if( len > 0 )
                {   CmdInput[len - 1] = '\0';
                    TransferImage();
                }
            } else if( ShowConsole &&
                       (event->key.keysym.sym == SDLK_RETURN ||
                        event->key.keysym.sym == SDLK_KP_ENTER) )
            {   if( CmdInput[0] != '\0' )
                {   char toRun[256];
                    strcpy( toRun, CmdInput );
                    CmdInput[0] = '\0';
                    RunRasMolCmd( toRun );
                    TransferImage();
                }
            }
            break;

        case(SDL_MOUSEWHEEL):
            if( NucleusViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                NucZoom *= (wy > 0) ? 1.12 : 0.89;
                if( NucZoom < 0.35 ) NucZoom = 0.35;
                if( NucZoom > 4.00 ) NucZoom = 4.00;
                TransferImage();
                break;
            }
            if( VseprViewActive && event->wheel.y != 0 )
            {   VseprZoom *= (event->wheel.y > 0) ? 1.1 : 0.9;
                if( VseprZoom < 0.4 ) VseprZoom = 0.4;
                if( VseprZoom > 2.5 ) VseprZoom = 2.5;
                TransferImage(); return;
            }
            if( DecayViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                DecayZoom *= (wy > 0) ? 1.12 : 0.89;
                if( DecayZoom < 0.35 ) DecayZoom = 0.35;
                if( DecayZoom > 4.00 ) DecayZoom = 4.00;
                TransferImage();
                break;
            }
            if( PhaseViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                PhaseZoom *= (wy > 0) ? 1.12 : 0.89;
                if( PhaseZoom < 0.35 ) PhaseZoom = 0.35;
                if( PhaseZoom > 4.00 ) PhaseZoom = 4.00;
                TransferImage();
                break;
            }
            if( ConformViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                ConformZoom *= (wy > 0) ? 1.12 : 0.89;
                if( ConformZoom < 0.35 ) ConformZoom = 0.35;
                if( ConformZoom > 4.00 ) ConformZoom = 4.00;
                TransferImage();
                break;
            }
            if( MSViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                MSZoom *= (wy > 0) ? 1.12 : 0.89;
                if( MSZoom < 0.35 ) MSZoom = 0.35;
                if( MSZoom > 4.00 ) MSZoom = 4.00;
                TransferImage();
                break;
            }
            if( NMRViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                NMRZoom *= (wy > 0) ? 1.12 : 0.89;
                if( NMRZoom < 0.35 ) NMRZoom = 0.35;
                if( NMRZoom > 4.00 ) NMRZoom = 4.00;
                TransferImage();
                break;
            }
            if( IRSpecViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                IRSpecZoom *= (wy > 0) ? 1.12 : 0.89;
                if( IRSpecZoom < 0.35 ) IRSpecZoom = 0.35;
                if( IRSpecZoom > 4.00 ) IRSpecZoom = 4.00;
                TransferImage();
                break;
            }
            if( TitrationViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                TitrationZoom *= (wy > 0) ? 1.12 : 0.89;
                if( TitrationZoom < 0.35 ) TitrationZoom = 0.35;
                if( TitrationZoom > 4.00 ) TitrationZoom = 4.00;
                TransferImage();
                break;
            }
            if( CrystalViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                CrystalZoom *= (wy > 0) ? 1.12 : 0.89;
                if( CrystalZoom < 0.35 ) CrystalZoom = 0.35;
                if( CrystalZoom > 4.00 ) CrystalZoom = 4.00;
                TransferImage();
                break;
            }
            if( ElectroViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                ElectroZoom *= (wy > 0) ? 1.12 : 0.89;
                if( ElectroZoom < 0.35 ) ElectroZoom = 0.35;
                if( ElectroZoom > 4.00 ) ElectroZoom = 4.00;
                TransferImage();
                break;
            }
            if( OrbitalViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                OrbitalZoom *= (wy > 0) ? 1.12 : 0.89;
                if( OrbitalZoom < 0.35 ) OrbitalZoom = 0.35;
                if( OrbitalZoom > 4.00 ) OrbitalZoom = 4.00;
                TransferImage();
                break;
            }
            if( EnzymeViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                EnzymeZoom *= (wy > 0) ? 1.12 : 0.89;
                if( EnzymeZoom < 0.35 ) EnzymeZoom = 0.35;
                if( EnzymeZoom > 4.00 ) EnzymeZoom = 4.00;
                TransferImage();
                break;
            }
            if( ReactionViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                ReactZoom *= (wy > 0) ? 1.12 : 0.89;
                if( ReactZoom < 0.35 ) ReactZoom = 0.35;
                if( ReactZoom > 4.00 ) ReactZoom = 4.00;
                TransferImage();
                break;
            }
            if( AtomViewActive && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                AtomZoom *= (wy > 0) ? 1.12 : 0.89;
                if( AtomZoom < 0.35 ) AtomZoom = 0.35;
                if( AtomZoom > 4.00 ) AtomZoom = 4.00;
                TransferImage();
                break;
            }
            if( ActiveMenu == -1 && event->wheel.y != 0 )
            {   int wy = event->wheel.y;
                if( event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ) wy = -wy;
                ClampDial( 3, wy * 0.08 );
                ReDrawFlag |= RFZoom;
            }
            break;

        case(SDL_MOUSEBUTTONDOWN):
            if( LabQuizActive && event->button.button == SDL_BUTTON_LEFT && ActiveMenu == -1 )
            {   if( HandleLabQuizClick(event->button.x, event->button.y) )
                {   InitX = InitY = -100;
                    TransferImage();
                    break;
                }
            }
            if( HandleUIClick(event->button.x, event->button.y) )
            {   InitX = InitY = -100;
                break;
            }
            if( event->button.button == SDL_BUTTON_LEFT && ActiveMenu == -1 )
            {   int mx = event->button.x, my = event->button.y;
                int hitGraph = 0;
                if( IRSpecViewActive )         hitGraph = HandleIRGraphClick( mx, my );
                else if( NMRViewActive )       hitGraph = HandleNMRGraphClick( mx, my );
                else if( MSViewActive )        hitGraph = HandleMSGraphClick( mx, my );
                else if( TitrationViewActive ) hitGraph = HandleTitrationGraphClick( mx, my );
                else if( ConformViewActive )   hitGraph = HandleConformGraphClick( mx, my );
                else if( PhaseViewActive )     hitGraph = HandlePhaseGraphClick( mx, my );
                else if( DecayViewActive )     hitGraph = HandleDecayGraphClick( mx, my );
                if( hitGraph )
                {   InitX = InitY = -100;
                    TransferImage();
                    break;
                }
            }
            InitX = PointX = event->button.x;
            InitY = PointY = event->button.y;
            break;

        case(SDL_MOUSEMOTION):
            if( ArrowCursor ) SDL_SetCursor( ArrowCursor );

            if( NucleusViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   NucRotY += (event->motion.x - PointX) * 0.012;
                NucRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( VseprViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   VseprRotY += event->motion.xrel * 0.01;
                VseprRotX += event->motion.yrel * 0.01;
                TransferImage(); return;
            }
            if( DecayViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   DecayRotY += (event->motion.x - PointX) * 0.012;
                DecayRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( PhaseViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   PhaseRotY += (event->motion.x - PointX) * 0.012;
                PhaseRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( ConformViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   ConformRotY += (event->motion.x - PointX) * 0.012;
                ConformRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( MSViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   MSRotY += (event->motion.x - PointX) * 0.012;
                MSRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( NMRViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   NMRRotY += (event->motion.x - PointX) * 0.012;
                NMRRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( IRSpecViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   IRSpecRotY += (event->motion.x - PointX) * 0.012;
                IRSpecRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( TitrationViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   TitrationRotY += (event->motion.x - PointX) * 0.012;
                TitrationRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( CrystalViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   CrystalRotY += (event->motion.x - PointX) * 0.012;
                CrystalRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( ElectroViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   ElectroRotY += (event->motion.x - PointX) * 0.012;
                ElectroRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( OrbitalViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   OrbitalRotY += (event->motion.x - PointX) * 0.012;
                OrbitalRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( EnzymeViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   EnzymeRotY += (event->motion.x - PointX) * 0.012;
                EnzymeRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( ReactionViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   ReactRotY += (event->motion.x - PointX) * 0.012;
                ReactRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( AtomViewActive && ActiveMenu == -1 && (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) )
            {   AtomRotY += (event->motion.x - PointX) * 0.012;
                AtomRotX += (event->motion.y - PointY) * 0.012;
                PointX = event->motion.x;
                PointY = event->motion.y;
                TransferImage();
                break;
            }
            if( !VseprViewActive && !DecayViewActive && !PhaseViewActive && !ConformViewActive && !MSViewActive && !NMRViewActive && !IRSpecViewActive && !TitrationViewActive && !CrystalViewActive && !ElectroViewActive && !OrbitalViewActive && !EnzymeViewActive && !ReactionViewActive && !AtomViewActive && event->motion.state && ActiveMenu == -1 )
                if( !IsClose(event->motion.x,InitX) || !IsClose(event->motion.y,InitY) )
                {   int dx = event->motion.x - PointX;
                    if( (event->motion.state & SDL_BUTTON(SDL_BUTTON_LEFT)) && dx != 0 )
                        AutoDir = (dx > 0) ? 1 : -1;
                    MouseMove( event->motion.state, SDL_GetModState(),
                               dx, event->motion.y - PointY );
                    PointX = event->motion.x;
                    PointY = event->motion.y;
                }
            break;

        case(SDL_MOUSEBUTTONUP):
            if( VseprViewActive || DecayViewActive || PhaseViewActive || ConformViewActive || MSViewActive || NMRViewActive || IRSpecViewActive || TitrationViewActive || CrystalViewActive || ElectroViewActive || OrbitalViewActive || EnzymeViewActive || ReactionViewActive || NucleusViewActive )
                break;
            if( AtomViewActive )
            {   int dx = event->button.x - LastNucCX;
                int dy = event->button.y - LastNucCY;
                if( IsClose(event->button.x, InitX) && IsClose(event->button.y, InitY) &&
                    (dx*dx + dy*dy <= LastNucHitR * LastNucHitR) )
                {   NucZoom = 1.0;
                    NucRotX = 0.0;
                    NucRotY = 0.0;
                    NucleusViewActive = 1;
                    snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(63), AtomViewName );
                    TransferImage();
                }
                break;
            }
            if( event->button.y < MENU_H || (ShowConsole && event->button.y >= YRange - CMD_H) )
                break;
            PointX = event->button.x;
            PointY = event->button.y;
            if( IsClose(PointX,InitX) && IsClose(PointY,InitY) )
            {   QAtom = FindClickedAtom( PointX, PointY );
                if( SDL_GetModState() & KMOD_SHIFT )
                {   HandleMeasureClick( QAtom );
                    TransferImage();
                } else if( QAtom )
                {   int j = 0;
                    if( QAtom->refno >= 0 && QAtom->refno < MAXELEM )
                    {   char *aname = ElemDesc[QAtom->refno];
                        for( j = 0; j < 4 && aname[j] && aname[j] != ' '; j++ )
                            AtomViewName[j] = aname[j];
                    }
                    AtomViewName[j] = 0;

                    if( QGroup && QGroup->refno >= 0 && QGroup->refno < MAXRES )
                    {   for( j = 0; j < 3; j++ )
                            AtomViewRes[j] = Residue[QGroup->refno][j];
                        AtomViewRes[3] = 0;
                    } else
                    {   strcpy( AtomViewRes, "HET" );
                    }

                    AtomViewElem = QAtom->elemno;
                    if( AtomViewElem < 0 || AtomViewElem >= ELEM_TABLE_LEN )
                        AtomViewElem = 0;
                    AtomViewSerNo = QAtom->serno;
                    AtomViewResNo = QGroup ? QGroup->serno : 0;
                    AtomViewChain = (QChain && QChain->ident) ? QChain->ident[0] : '-';
                    AtomViewX = QAtom->xorg / 250.0;
                    AtomViewY = QAtom->yorg / 250.0;
                    AtomViewZ = QAtom->zorg / 250.0;
                    AtomPhase = 0.0;
                    AtomZoom = 1.0;
                    AtomRotX = 0.0;
                    AtomRotY = 0.0;
                    AtomViewActive = 1;
                    ActiveMenu = -1;
                    snprintf( CmdStatus, sizeof(CmdStatus), "%s (#%lld) - %s",
                              AtomViewName, (long long)AtomViewSerNo, TR(61) );
TransferImage();
} else
{   AutoRotate = !AutoRotate;
snprintf( CmdStatus, sizeof(CmdStatus), "%s (%s)",
AutoRotate ? TR(50) : TR(51), AutoDir > 0 ? TR(52) : TR(53) );
if( SDL_GetModState() & (KMOD_SHIFT|KMOD_CTRL) )
{      ReDrawFlag |= RFPoint1;
} else ReDrawFlag |= RFPoint2;
}
}
break;
}
}

int FetchEvent( int wait )
{
    SDL_Event event;
    int dragging = (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;

    if( WindowMinimized || (GuiWindow && (SDL_GetWindowFlags(GuiWindow) & SDL_WINDOW_MINIMIZED)) )
    {   if( SDL_WaitEventTimeout(&event, 100) )
            ProcessEvent( &event );
        while( SDL_PollEvent(&event) )
            ProcessEvent( &event );
        return( 0 );
    }

    if( VseprViewActive || DecayViewActive || PhaseViewActive || ConformViewActive || MSViewActive || NMRViewActive || IRSpecViewActive || TitrationViewActive || CrystalViewActive || ElectroViewActive || OrbitalViewActive || EnzymeViewActive || ReactionViewActive || NucleusViewActive || AtomViewActive )
    {   if( SDL_WaitEventTimeout(&event, 16) )
            ProcessEvent( &event );
        while( SDL_PollEvent(&event) )
            ProcessEvent( &event );

        if( VseprViewActive || DecayViewActive || PhaseViewActive || ConformViewActive || MSViewActive || NMRViewActive || IRSpecViewActive || TitrationViewActive || CrystalViewActive || ElectroViewActive || OrbitalViewActive || EnzymeViewActive || ReactionViewActive || NucleusViewActive || AtomViewActive )
        {   if( DecayViewActive )
            {   if( !DecayPaused )
                {   DecayTime += 0.06;
                    DecayHalfLivesElapsed += 0.010;
                    if( DecayHalfLivesElapsed > 5.0 ) DecayHalfLivesElapsed = 0.0;
                }
            } else if( PhaseViewActive )
            {   if( !PhasePaused )
                {   PhaseTime += 0.05;
                    StepPhaseParticles( 0.05 );
                }
            } else if( ConformViewActive )
            {   if( !ConformPaused )
                {   ConformAngleDeg += 1.4;
                    if( ConformAngleDeg >= 360.0 ) ConformAngleDeg -= 360.0;
                }
            } else if( MSViewActive )
            {   if( !MSPaused )
                    MSPhase += 0.06;
            } else if( NMRViewActive )
            {   if( !NMRPaused )
                    NMRPhase += 0.08;
            } else if( IRSpecViewActive )
            {   if( !IRSpecPaused )
                    IRSpecPhase += 0.08;
            } else if( TitrationViewActive )
            {   if( !TitrationPaused )
                {   TitrationPhase += 0.04;
                    if( TitrationVolAdded < 50.0 )
                        TitrationVolAdded += 0.045;
                }
            } else if( CrystalViewActive )
            {   if( !CrystalPaused ) CrystalPhase += 0.035;
            } else if( ElectroViewActive )
            {   if( !ElectroPaused ) ElectroPhase += 0.035;
            } else if( OrbitalViewActive )
            {   if( !OrbitalPaused ) OrbitalPhase += 0.035;
            } else if( EnzymeViewActive )
            {   if( !EnzymePaused ) EnzymePhase += 0.035;
            } else if( ReactionViewActive )
            {   if( !ReactPaused ) ReactPhase += 0.035;
            } else
                AtomPhase += 0.04;
            TransferImage();
            return( 0 );
        }
    }

    if( AutoRotate && !dragging && ActiveMenu == -1 )
    {   if( SDL_WaitEventTimeout(&event, 16) )
            ProcessEvent( &event );
        while( SDL_PollEvent(&event) )
            ProcessEvent( &event );

        if( AutoRotate )
        {   WrapDial( 1, AutoDir * 0.0025 );
            ReDrawFlag |= RFRotateY;
            return( 0 );
        }
    }

    if( wait && !ReDrawFlag )
    {   if( SDL_WaitEventTimeout(&event,50) )
            ProcessEvent( &event );
    }

    while( SDL_PollEvent(&event) )
        ProcessEvent( &event );

    return( 0 );
}

int OpenDisplay( int x, int y )
{
    register int i;

    MouseMode = MMRasMol;
    UseHourGlass = False;
    DisableMenu = False;
    InitX = InitY = 0;

    for( i=0; i<8; i++ )
        DialValue[i] = 0.0;

    Lut[0] = 65793*0;
    Lut[1] = 65793*64;
    Lut[2] = 65793*128;
    Lut[3] = 65793*196;
    Lut[4] = 65793*255;

    XRange = x;  WRange = XRange>>1;
    YRange = y;  HRange = YRange>>1;
    Range = MinFun(XRange,YRange);

    if( !Interactive ) return( False );

    if( SDL_Init(SDL_INIT_VIDEO) )
        return( 0 );

    SDL_GL_SetAttribute( SDL_GL_CONTEXT_MAJOR_VERSION, 3 );
    SDL_GL_SetAttribute( SDL_GL_CONTEXT_MINOR_VERSION, 3 );
    SDL_GL_SetAttribute( SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE );
    SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER, 1 );
    SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE, 24 );
    SDL_GL_SetAttribute( SDL_GL_MULTISAMPLEBUFFERS, 1 );
    SDL_GL_SetAttribute( SDL_GL_MULTISAMPLESAMPLES, 4 );

    GuiWindow = SDL_CreateWindow( "RasMol 2026 (SDL2 + OpenGL 3.3 Core)",
                               SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               x, y, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED );
    if( !GuiWindow )
    {   GuiWindow = SDL_CreateWindow( "RasMol 2026 (SDL2 64-bit)",
                                   SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                   x, y, SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED );
    }
    if( !GuiWindow )
    {   SDL_Quit();
        return( 0 );
    }

    if( !InitOpenGL33Backend(GuiWindow) )
    {   Renderer = SDL_CreateRenderer( GuiWindow, -1, SDL_RENDERER_ACCELERATED );
        if( !Renderer )
            Renderer = SDL_CreateRenderer( GuiWindow, -1, SDL_RENDERER_SOFTWARE );
        if( !Renderer )
        {   SDL_DestroyWindow(GuiWindow);
            SDL_Quit();
            return( 0 );
        }
    }

    SDL_SetWindowMinimumSize( GuiWindow, 160, 120 );

    ArrowCursor = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_ARROW );
    CrossCursor = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_CROSSHAIR );
    WaitCursorPtr = SDL_CreateSystemCursor( SDL_SYSTEM_CURSOR_WAIT );
    if( ArrowCursor ) SDL_SetCursor( ArrowCursor );

    SDL_StartTextInput();
    ScanLanguages();
    return( True );
}

int CreateImage(void)
{
    register Long size, cap;

    size = (Long)XRange * YRange * sizeof(Pixel);
    cap  = (Long)3840 * 2160 * sizeof(Pixel);
    if( size < cap ) size = cap;

    if( !FBuffer )
    {   FBuffer = (Pixel*)malloc( size + 4096 );
        if( !FBuffer ) return( False );
        FBufferCap = size;
    } else if( size > FBufferCap )
    {   Pixel *nb = (Pixel*)realloc( FBuffer, size + 4096 );
        if( !nb ) return( False );
        FBuffer = nb;
        FBufferCap = size;
    }
    memset( FBuffer, 0, size );
    NeedResizeTexture = 0;

    if( GL33Active )
        return( True );

    if( !Interactive )
        return( True );

    if( !Texture )
        Texture = SDL_CreateTexture( Renderer, SDL_PIXELFORMAT_RGB888,
                                     SDL_TEXTUREACCESS_STREAMING, 3840, 2160 );
    if( !Texture ) return( False );

    TransferImage();
    return( True );
}

static void Smooth3DCanvas(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int x, y;

    if( !FBuffer || CrystalViewActive || ElectroViewActive || OrbitalViewActive || EnzymeViewActive || ReactionViewActive || NucleusViewActive || AtomViewActive ) return;
    if( XRange < 64 || (botY - topY) < 64 ) return;

    for( y = topY + 1; y < botY - 1; y++ )
    {   Pixel *prev = FBuffer + (Long)(y - 1) * XRange;
        Pixel *curr = FBuffer + (Long)y * XRange;
        Pixel *next = FBuffer + (Long)(y + 1) * XRange;
        for( x = 1; x < XRange - 1; x++ )
        {   Pixel c = curr[x];
            Pixel l = curr[x - 1];
            Pixel r = curr[x + 1];
            Pixel u = prev[x];
            Pixel d = next[x];

            /* Jevn ut kun nar det er en skarp kontrastkant (silhuett / sylinderkant) */
            if( c != l || c != r || c != u || c != d )
            {   int cr = (c >> 16) & 0xFF, cg = (c >> 8) & 0xFF, cb = c & 0xFF;
                int lr = (l >> 16) & 0xFF, lg = (l >> 8) & 0xFF, lb = l & 0xFF;
                int rr = (r >> 16) & 0xFF, rg = (r >> 8) & 0xFF, rb = r & 0xFF;
                int ur = (u >> 16) & 0xFF, ug = (u >> 8) & 0xFF, ub = u & 0xFF;
                int dr = (d >> 16) & 0xFF, dg = (d >> 8) & 0xFF, db = d & 0xFF;

                int diff = abs(cr - lr) + abs(cg - lg) + abs(cb - lb)
                         + abs(cr - rr) + abs(cg - rg) + abs(cb - rb);
                if( diff > 90 )
                {   int nr = (cr * 4 + lr + rr + ur + dr) >> 3;
                    int ng = (cg * 4 + lg + rg + ug + dg) >> 3;
                    int nb = (cb * 4 + lb + rb + ub + db) >> 3;
                    curr[x] = ((Pixel)nr << 16) | ((Pixel)ng << 8) | (Pixel)nb;
                }
            }
        }
    }
}

extern int NativeDialogActive;
void TransferImage(void)
{
    SDL_Rect updRect;
    int copyW = (XRange > 3840) ? 3840 : XRange;
    int copyH = (YRange > 2160) ? 2160 : YRange;

    if( (!GL33Active && !Texture) || !FBuffer || WindowMinimized || copyW < 64 || copyH < 64 ) return;
    if( GuiWindow && (SDL_GetWindowFlags(GuiWindow) & SDL_WINDOW_MINIMIZED) ) return;

    if( NeedResizeTexture )
    {   NeedResizeTexture = 0;
        memset( FBuffer, 0, (Long)copyW * copyH * sizeof(Pixel) );
    }

    if( AnaglyphMode && !ReactionViewActive && !NucleusViewActive && !AtomViewActive )
        RenderMoleculeAnaglyph();
    if( !NativeDialogActive ) Smooth3DCanvas();
    DrawUI();

    if( GL33Active && GuiWindow )
    {   PresentOpenGL33Frame( GuiWindow, copyW, copyH );
        return;
    }

    updRect.x = 0;
    updRect.y = 0;
    updRect.w = copyW;
    updRect.h = copyH;

    SDL_UpdateTexture( Texture, &updRect, FBuffer, XRange * sizeof(Pixel) );
    SDL_RenderClear( Renderer );
    SDL_RenderCopy( Renderer, Texture, &updRect, NULL );
    SDL_RenderPresent( Renderer );
}

void ClearImage(void)
{
    if( !Renderer ) return;

    SDL_SetRenderDrawColor( Renderer, 0, 0, 0, 255 );
    SDL_RenderClear( Renderer );
    SDL_RenderPresent( Renderer );
}

int PrintImage() { return( False ); }
int ClipboardImage() { return( False ); }
void SetMouseMode( mode ) int mode; { MouseMode = mode; }
void EnableMenus( flag ) int flag; { DisableMenu = !flag; }
void UpdateScrollBars() { }


typedef struct {
    char *name;
    Byte r, g, b;
} NamedColour;

static NamedColour ColourTable[] = {
    { "aliceblue",      240,248,255 }, { "antiquewhite",   250,235,215 },
    { "aquamarine",     127,255,212 }, { "azure",          240,255,255 },
    { "beige",          245,245,220 }, { "bisque",         255,228,196 },
    { "blueviolet",     138,43, 226 }, { "brown",          165,42, 42  },
    { "burlywood",      222,184,135 }, { "cadetblue",       95,158,160 },
    { "chartreuse",     127,255,0   }, { "chocolate",      210,105,30  },
    { "coral",          255,127,80  }, { "cornflowerblue", 100,149,237 },
    { "cornsilk",       255,248,220 }, { "crimson",        220,20, 60  },
    { "darkblue",        0,  0,  139}, { "darkcyan",        0,  139,139},
    { "darkgoldenrod",  184,134,11  }, { "darkgray",       169,169,169 },
    { "darkgreen",       0,  100,0  }, { "darkgrey",       169,169,169 },
    { "darkkhaki",      189,183,107 }, { "darkmagenta",    139,0,  139 },
    { "darkolivegreen", 85, 107,47  }, { "darkorange",     255,140,0   },
    { "darkorchid",     153,50, 204 }, { "darkred",        139,0,  0   },
    { "darksalmon",     233,150,122 }, { "darkseagreen",   143,188,143 },
    { "darkslateblue",  72, 61, 139 }, { "darkslategray",  47, 79, 79  },
    { "darkturquoise",   0, 206,209 }, { "darkviolet",     148,0,  211 },
    { "deeppink",       255,20, 147 }, { "deepskyblue",     0, 191,255 },
    { "dimgray",        105,105,105 }, { "dodgerblue",      30,144,255 },
    { "firebrick",      178,34, 34  }, { "forestgreen",     34,139,34  },
    { "gainsboro",      220,220,220 }, { "gold",           255,215,0   },
    { "goldenrod",      218,165,32  }, { "gray",           190,190,190 },
    { "grey",           190,190,190 }, { "greenyellow",    173,255,47  },
    { "honeydew",       240,255,240 }, { "hotpink",        255,105,180 },
    { "indianred",      205,92, 92  }, { "indigo",          75,0,  130 },
    { "ivory",          255,255,240 }, { "khaki",          240,230,140 },
    { "lavender",       230,230,250 }, { "lawngreen",      124,252,0   },
    { "lemonchiffon",   255,250,205 }, { "lightblue",      173,216,230 },
    { "lightcoral",     240,128,128 }, { "lightcyan",      224,255,255 },
    { "lightgray",      211,211,211 }, { "lightgreen",     144,238,144 },
    { "lightgrey",      211,211,211 }, { "lightpink",      255,182,193 },
    { "lightsalmon",    255,160,122 }, { "lightseagreen",   32,178,170 },
    { "lightskyblue",   135,206,250 }, { "lightslategray", 119,136,153 },
    { "lightsteelblue", 176,196,222 }, { "lightyellow",    255,255,224 },
    { "lime",            0, 255,0   }, { "limegreen",       50,205,50  },
    { "linen",          250,240,230 }, { "maroon",         176,48, 96  },
    { "mediumaquamarine",102,205,170}, { "mediumblue",      0,  0,  205},
    { "mediumorchid",   186,85, 211 }, { "mediumpurple",   147,112,219 },
    { "mediumseagreen",  60,179,113 }, { "mediumslateblue",123,104,238 },
    { "mediumspringgreen",0,250,154 }, { "mediumturquoise", 72,209,204 },
    { "mediumvioletred",199,21, 133 }, { "midnightblue",    25,25, 112 },
    { "mintcream",      245,255,250 }, { "mistyrose",      255,228,225 },
    { "moccasin",       255,228,181 }, { "navajowhite",    255,222,173 },
    { "navy",            0,  0,  128}, { "navyblue",        0,  0,  128},
    { "oldlace",        253,245,230 }, { "olive",          128,128,0   },
    { "olivedrab",      107,142,35  }, { "orangered",      255,69, 0   },
    { "orchid",         218,112,214 }, { "palegoldenrod",  238,232,170 },
    { "palegreen",      152,251,152 }, { "paleturquoise",  175,238,238 },
    { "palevioletred",  219,112,147 }, { "papayawhip",     255,239,213 },
    { "peachpuff",      255,218,185 }, { "peru",           205,133,63  },
    { "pink",           255,192,203 }, { "plum",           221,160,221 },
    { "powderblue",     176,224,230 }, { "rosybrown",      188,143,143 },
    { "royalblue",       65,105,225 }, { "saddlebrown",    139,69, 19  },
    { "salmon",         250,128,114 }, { "sandybrown",     244,164,96  },
    { "seagreen",        46,139,87  }, { "seashell",       255,245,238 },
    { "sienna",         160,82, 45  }, { "silver",         192,192,192 },
    { "skyblue",        135,206,235 }, { "slateblue",      106,90, 205 },
    { "slategray",      112,128,144 }, { "snow",           255,250,250 },
    { "springgreen",      0,255,127 }, { "steelblue",       70,130,180 },
    { "tan",            210,180,140 }, { "teal",             0,128,128 },
    { "thistle",        216,191,216 }, { "tomato",         255,99, 71  },
    { "turquoise",       64,224,208 }, { "wheat",          245,222,179 },
    { "whitesmoke",     245,245,245 }, { "yellowgreen",    154,205,50  },
    { NULL, 0,0,0 }
};

int LookUpColour( char * name, int * red, int *grn, int *blu )
{
    register NamedColour *ptr;
    register char *src, *dst;
    char buffer[64];

    dst = buffer;
    for( src=name; *src && (dst-buffer)<63; src++ )
        if( *src != ' ' )
            *dst++ = (char)tolower((unsigned char)*src);
    *dst = '\0';

    for( ptr=ColourTable; ptr->name; ptr++ )
        if( !strcmp(ptr->name,buffer) )
        {   *red = ptr->r;
            *grn = ptr->g;
            *blu = ptr->b;
            return( True );
        }
    return( False );
}

void BeginWait(void)
{
    if( UseHourGlass && WaitCursorPtr )
        SDL_SetCursor( WaitCursorPtr );
}

void EndWait(void)
{
    if( UseHourGlass && ArrowCursor )
        SDL_SetCursor( ArrowCursor );
}

void CloseDisplay(void)
{
    ShutdownOpenGL33Backend();
    if( Texture ) { SDL_DestroyTexture(Texture); Texture = NULL; }
    if( Renderer ) { SDL_DestroyRenderer(Renderer); Renderer = NULL; }
    if( GuiWindow ) { SDL_DestroyWindow(GuiWindow); GuiWindow = NULL; }
    if( ArrowCursor ) SDL_FreeCursor(ArrowCursor);
    if( CrossCursor ) SDL_FreeCursor(CrossCursor);
    if( WaitCursorPtr ) SDL_FreeCursor(WaitCursorPtr);
    SDL_Quit();
}

