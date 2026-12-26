[user@mypc rasmol26b2]$ 















































[user@mypc rasmol26b2]$ cd /home/user/Prosjekter/rasmol26b2

python3 - << 'EOF'
with open("sdlwin.c", "r", encoding="utf-8") as f:
    src = f.read()

# 1. Kutt bort eventuelle duplikater etter forste CloseDisplay()
cd_idx = src.index("void CloseDisplay()")
end_brace = src.index("}\n", cd_idx) + 2
src = src[:end_brace]

# 2. Sikre at ResizeWindow() kun oppdaterer dimensjoner og setter RFReSize
rw_start = src.index("static void ResizeWindow(")
pe_start = src.index("static void ProcessEvent(")

clean_rw = """static void ResizeWindow( wide, high )
    int wide, high;
{
    if( WindowMinimized || wide <= 0 || high <= 0 ) return;
    if( Window && (SDL_GetWindowFlags(Window) & SDL_WINDOW_MINIMIZED) ) return;
    wide = (wide + 3) & ~3;
    if( wide < 64 ) wide = 64;
    if( high < 64 ) high = 64;
    if( (wide == XRange) && (high == YRange) ) return;

    XRange = wide;   WRange = XRange >> 1;
    YRange = high;   HRange = YRange >> 1;
    Range = MinFun(XRange,YRange);

    ReDrawFlag |= RFReSize;
}

"""
src = src[:rw_start] + clean_rw + src[pe_start:]

# 3. Sikre at CreateImage() alltid bruker en fast 4K-kapasitet (3840x2160) uten a frigjore FBuffer
ci_start = src.index("int CreateImage()")
ti_start = src.index("void TransferImage()")

safe_ci = """int CreateImage()
{
    register Long size, cap;

    size = (Long)XRange * YRange * sizeof(Pixel);
    cap  = (Long)3840 * 2160 * sizeof(Pixel);
    if( size < cap ) size = cap;

    if( !FBuffer )
    {   FBuffer = (Pixel*)malloc( size + 64 );
        if( !FBuffer ) return( False );
    }
    memset( FBuffer, 0, size );

    if( !Interactive )
        return( True );

    if( Texture ) SDL_DestroyTexture( Texture );
    Texture = SDL_CreateTexture( Renderer, SDL_PIXELFORMAT_RGB888,
                                 SDL_TEXTUREACCESS_STREAMING, XRange, YRange );
    if( !Texture ) return( False );

    TransferImage();
    return( True );
}

"""
src = src[:ci_start] + safe_ci + src[ti_start:]

with open("sdlwin.c", "w", encoding="utf-8") as f:
    f.write(src)
EOF

make && ./rasmol 4HHB.pdb
gcc -c -g -O2 -finline-functions -I/usr/include/SDL2 -D_GNU_SOURCE=1 -D_REENTRANT -Wno-old-style-definition -Wno-implicit-function-declaration -Wno-implicit-int -Wno-return-type -Wno-unused-result sdlwin.c
sdlwin.c:1403:1: error: expected identifier or ‘(’ before ‘{’ token
 1403 | {
      | ^
sdlwin.c:1828:3: error: conflicting types for ‘MenuItem’; have ‘struct <anonymous>’
 1828 | } MenuItem;
      |   ^~~~~~~~
sdlwin.c:43:3: note: previous declaration of ‘MenuItem’ with type ‘MenuItem’
   43 | } MenuItem;
      |   ^~~~~~~~
sdlwin.c:1835:3: error: conflicting types for ‘MenuCategory’; have ‘struct <anonymous>’
 1835 | } MenuCategory;
      |   ^~~~~~~~~~~~
sdlwin.c:50:3: note: previous declaration of ‘MenuCategory’ with type ‘MenuCategory’
   50 | } MenuCategory;
      |   ^~~~~~~~~~~~
sdlwin.c:1846:12: error: redefinition of ‘NumLangFiles’
 1846 | static int NumLangFiles = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:61:12: note: previous definition of ‘NumLangFiles’ with type ‘int’
   61 | static int NumLangFiles = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:1847:12: error: redefinition of ‘CurrentLangIdx’
 1847 | static int CurrentLangIdx = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:62:12: note: previous definition of ‘CurrentLangIdx’ with type ‘int’
   62 | static int CurrentLangIdx = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:1848:12: error: redefinition of ‘ShowMolInfo’
 1848 | static int ShowMolInfo = 1;
      |            ^~~~~~~~~~~
sdlwin.c:63:12: note: previous definition of ‘ShowMolInfo’ with type ‘int’
   63 | static int ShowMolInfo = 1;
      |            ^~~~~~~~~~~
sdlwin.c:1849:12: error: redefinition of ‘WindowMinimized’
 1849 | static int WindowMinimized = 0;
      |            ^~~~~~~~~~~~~~~
sdlwin.c:64:12: note: previous definition of ‘WindowMinimized’ with type ‘int’
   64 | static int WindowMinimized = 0;
      |            ^~~~~~~~~~~~~~~
sdlwin.c:1851:20: error: redefinition of ‘TR’
 1851 | static const char *TR( int idx )
      |                    ^~
sdlwin.c:66:20: note: previous definition of ‘TR’ with type ‘const char *(int)’
   66 | static const char *TR( int idx )
      |                    ^~
sdlwin.c:1858:13: error: redefinition of ‘GetLanguagesDir’
 1858 | static void GetLanguagesDir( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~
sdlwin.c:73:13: note: previous definition of ‘GetLanguagesDir’ with type ‘void(char *, size_t)’ {aka ‘void(char *, long unsigned int)’}
   73 | static void GetLanguagesDir( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~
sdlwin.c:1871:13: error: redefinition of ‘LoadLanguageFile’
 1871 | static void LoadLanguageFile( const char *filename )
      |             ^~~~~~~~~~~~~~~~
sdlwin.c:86:13: note: previous definition of ‘LoadLanguageFile’ with type ‘void(const char *)’
   86 | static void LoadLanguageFile( const char *filename )
      |             ^~~~~~~~~~~~~~~~
sdlwin.c:1905:13: error: redefinition of ‘ScanLanguages’
 1905 | static void ScanLanguages(void)
      |             ^~~~~~~~~~~~~
sdlwin.c:120:13: note: previous definition of ‘ScanLanguages’ with type ‘void(void)’
  120 | static void ScanLanguages(void)
      |             ^~~~~~~~~~~~~
sdlwin.c:1952:21: error: conflicting types for ‘Menus’; have ‘MenuCategory[]’
 1952 | static MenuCategory Menus[] = {
      |                     ^~~~~
sdlwin.c:167:21: note: previous definition of ‘Menus’ with type ‘MenuCategory[7]’
  167 | static MenuCategory Menus[] = {
      |                     ^~~~~
sdlwin.c:2006:12: error: redefinition of ‘ActiveMenu’
 2006 | static int ActiveMenu = -1;
      |            ^~~~~~~~~~
sdlwin.c:221:12: note: previous definition of ‘ActiveMenu’ with type ‘int’
  221 | static int ActiveMenu = -1;
      |            ^~~~~~~~~~
sdlwin.c:2007:12: error: redefinition of ‘ShowConsole’
 2007 | static int ShowConsole = 1;
      |            ^~~~~~~~~~~
sdlwin.c:222:12: note: previous definition of ‘ShowConsole’ with type ‘int’
  222 | static int ShowConsole = 1;
      |            ^~~~~~~~~~~
sdlwin.c:2008:12: error: redefinition of ‘AutoRotate’
 2008 | static int AutoRotate = 1;
      |            ^~~~~~~~~~
sdlwin.c:223:12: note: previous definition of ‘AutoRotate’ with type ‘int’
  223 | static int AutoRotate = 1;
      |            ^~~~~~~~~~
sdlwin.c:2009:12: error: redefinition of ‘AutoDir’
 2009 | static int AutoDir = 1;
      |            ^~~~~~~
sdlwin.c:224:12: note: previous definition of ‘AutoDir’ with type ‘int’
  224 | static int AutoDir = 1;
      |            ^~~~~~~
sdlwin.c:2010:13: error: redefinition of ‘CmdInput’
 2010 | static char CmdInput[256] = "";
      |             ^~~~~~~~
sdlwin.c:225:13: note: previous definition of ‘CmdInput’ with type ‘char[256]’
  225 | static char CmdInput[256] = "";
      |             ^~~~~~~~
sdlwin.c:2011:13: error: redefinition of ‘CmdStatus’
 2011 | static char CmdStatus[256] = "Skriv kommando + Enter (Pil opp/ned: historikk, Tab: skjul)";
      |             ^~~~~~~~~
sdlwin.c:226:13: note: previous definition of ‘CmdStatus’ with type ‘char[256]’
  226 | static char CmdStatus[256] = "Skriv kommando + Enter (Pil opp/ned: historikk, Tab: skjul)";
      |             ^~~~~~~~~
sdlwin.c:2014:12: error: redefinition of ‘HistCount’
 2014 | static int HistCount = 0;
      |            ^~~~~~~~~
sdlwin.c:229:12: note: previous definition of ‘HistCount’ with type ‘int’
  229 | static int HistCount = 0;
      |            ^~~~~~~~~
sdlwin.c:2015:12: error: redefinition of ‘HistPos’
 2015 | static int HistPos = 0;
      |            ^~~~~~~
sdlwin.c:230:12: note: previous definition of ‘HistPos’ with type ‘int’
  230 | static int HistPos = 0;
      |            ^~~~~~~
sdlwin.c:2020:13: error: redefinition of ‘AddHistory’
 2020 | static void AddHistory( const char *cmd )
      |             ^~~~~~~~~~
sdlwin.c:235:13: note: previous definition of ‘AddHistory’ with type ‘void(const char *)’
  235 | static void AddHistory( const char *cmd )
      |             ^~~~~~~~~~
sdlwin.c:2073:13: error: redefinition of ‘GetHelpScriptPath’
 2073 | static void GetHelpScriptPath( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:288:13: note: previous definition of ‘GetHelpScriptPath’ with type ‘void(char *, size_t)’ {aka ‘void(char *, long unsigned int)’}
  288 | static void GetHelpScriptPath( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:2084:13: error: redefinition of ‘OpenPDBDialog’
 2084 | static void OpenPDBDialog()
      |             ^~~~~~~~~~~~~
sdlwin.c:299:13: note: previous definition of ‘OpenPDBDialog’ with type ‘void(void)’
  299 | static void OpenPDBDialog()
      |             ^~~~~~~~~~~~~
sdlwin.c:2128:13: error: redefinition of ‘ShowHelpDialog’
 2128 | static void ShowHelpDialog()
      |             ^~~~~~~~~~~~~~
sdlwin.c:343:13: note: previous definition of ‘ShowHelpDialog’ with type ‘void(void)’
  343 | static void ShowHelpDialog()
      |             ^~~~~~~~~~~~~~
sdlwin.c:2143:13: error: redefinition of ‘ShowAboutDialog’
 2143 | static void ShowAboutDialog()
      |             ^~~~~~~~~~~~~~~
sdlwin.c:358:13: note: previous definition of ‘ShowAboutDialog’ with type ‘void(void)’
  358 | static void ShowAboutDialog()
      |             ^~~~~~~~~~~~~~~
sdlwin.c:2158:20: error: redefinition of ‘LangCmdTokens’
 2158 | static const char *LangCmdTokens[MAX_LANG_FILES] = {
      |                    ^~~~~~~~~~~~~
sdlwin.c:373:20: note: previous definition of ‘LangCmdTokens’ with type ‘const char *[16]’
  373 | static const char *LangCmdTokens[MAX_LANG_FILES] = {
      |                    ^~~~~~~~~~~~~
sdlwin.c:2165:13: error: redefinition of ‘RebuildMenuLabels’
 2165 | static void RebuildMenuLabels(void)
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:380:13: note: previous definition of ‘RebuildMenuLabels’ with type ‘void(void)’
  380 | static void RebuildMenuLabels(void)
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:2234:13: error: redefinition of ‘RunRasMolCmd’
 2234 | static void RunRasMolCmd( const char *cmd )
      |             ^~~~~~~~~~~~
sdlwin.c:449:13: note: previous definition of ‘RunRasMolCmd’ with type ‘void(const char *)’
  449 | static void RunRasMolCmd( const char *cmd )
      |             ^~~~~~~~~~~~
sdlwin.c:2314:12: error: redefinition of ‘AtomViewActive’
 2314 | static int AtomViewActive = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:529:12: note: previous definition of ‘AtomViewActive’ with type ‘int’
  529 | static int AtomViewActive = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:2315:12: error: redefinition of ‘AtomViewElem’
 2315 | static int AtomViewElem = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:530:12: note: previous definition of ‘AtomViewElem’ with type ‘int’
  530 | static int AtomViewElem = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:2316:12: error: redefinition of ‘AtomViewSerNo’
 2316 | static int AtomViewSerNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:531:12: note: previous definition of ‘AtomViewSerNo’ with type ‘int’
  531 | static int AtomViewSerNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:2317:13: error: redefinition of ‘AtomViewName’
 2317 | static char AtomViewName[16] = "";
      |             ^~~~~~~~~~~~
sdlwin.c:532:13: note: previous definition of ‘AtomViewName’ with type ‘char[16]’
  532 | static char AtomViewName[16] = "";
      |             ^~~~~~~~~~~~
sdlwin.c:2318:13: error: redefinition of ‘AtomViewRes’
 2318 | static char AtomViewRes[16] = "";
      |             ^~~~~~~~~~~
sdlwin.c:533:13: note: previous definition of ‘AtomViewRes’ with type ‘char[16]’
  533 | static char AtomViewRes[16] = "";
      |             ^~~~~~~~~~~
sdlwin.c:2319:12: error: redefinition of ‘AtomViewResNo’
 2319 | static int AtomViewResNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:534:12: note: previous definition of ‘AtomViewResNo’ with type ‘int’
  534 | static int AtomViewResNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:2320:13: error: redefinition of ‘AtomViewChain’
 2320 | static char AtomViewChain = ' ';
      |             ^~~~~~~~~~~~~
sdlwin.c:535:13: note: previous definition of ‘AtomViewChain’ with type ‘char’
  535 | static char AtomViewChain = ' ';
      |             ^~~~~~~~~~~~~
sdlwin.c:2321:15: error: redefinition of ‘AtomViewX’
 2321 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |               ^~~~~~~~~
sdlwin.c:536:15: note: previous definition of ‘AtomViewX’ with type ‘double’
  536 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |               ^~~~~~~~~
sdlwin.c:2321:32: error: redefinition of ‘AtomViewY’
 2321 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                ^~~~~~~~~
sdlwin.c:536:32: note: previous definition of ‘AtomViewY’ with type ‘double’
  536 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                ^~~~~~~~~
sdlwin.c:2321:49: error: redefinition of ‘AtomViewZ’
 2321 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                                 ^~~~~~~~~
sdlwin.c:536:49: note: previous definition of ‘AtomViewZ’ with type ‘double’
  536 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                                 ^~~~~~~~~
sdlwin.c:2322:15: error: redefinition of ‘AtomPhase’
 2322 | static double AtomPhase = 0.0;
      |               ^~~~~~~~~
sdlwin.c:537:15: note: previous definition of ‘AtomPhase’ with type ‘double’
  537 | static double AtomPhase = 0.0;
      |               ^~~~~~~~~
sdlwin.c:2323:15: error: redefinition of ‘AtomZoom’
 2323 | static double AtomZoom = 1.0;
      |               ^~~~~~~~
sdlwin.c:538:15: note: previous definition of ‘AtomZoom’ with type ‘double’
  538 | static double AtomZoom = 1.0;
      |               ^~~~~~~~
sdlwin.c:2324:15: error: redefinition of ‘AtomRotX’
 2324 | static double AtomRotX = 0.0;
      |               ^~~~~~~~
sdlwin.c:539:15: note: previous definition of ‘AtomRotX’ with type ‘double’
  539 | static double AtomRotX = 0.0;
      |               ^~~~~~~~
sdlwin.c:2325:15: error: redefinition of ‘AtomRotY’
 2325 | static double AtomRotY = 0.0;
      |               ^~~~~~~~
sdlwin.c:540:15: note: previous definition of ‘AtomRotY’ with type ‘double’
  540 | static double AtomRotY = 0.0;
      |               ^~~~~~~~
sdlwin.c:2326:12: error: redefinition of ‘NucleusViewActive’
 2326 | static int NucleusViewActive = 0;
      |            ^~~~~~~~~~~~~~~~~
sdlwin.c:541:12: note: previous definition of ‘NucleusViewActive’ with type ‘int’
  541 | static int NucleusViewActive = 0;
      |            ^~~~~~~~~~~~~~~~~
sdlwin.c:2327:15: error: redefinition of ‘NucZoom’
 2327 | static double NucZoom = 1.0;
      |               ^~~~~~~
sdlwin.c:542:15: note: previous definition of ‘NucZoom’ with type ‘double’
  542 | static double NucZoom = 1.0;
      |               ^~~~~~~
sdlwin.c:2328:15: error: redefinition of ‘NucRotX’
 2328 | static double NucRotX = 0.0;
      |               ^~~~~~~
sdlwin.c:543:15: note: previous definition of ‘NucRotX’ with type ‘double’
  543 | static double NucRotX = 0.0;
      |               ^~~~~~~
sdlwin.c:2329:15: error: redefinition of ‘NucRotY’
 2329 | static double NucRotY = 0.0;
      |               ^~~~~~~
sdlwin.c:544:15: note: previous definition of ‘NucRotY’ with type ‘double’
  544 | static double NucRotY = 0.0;
      |               ^~~~~~~
sdlwin.c:2330:12: error: redefinition of ‘LastNucCX’
 2330 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |            ^~~~~~~~~
sdlwin.c:545:12: note: previous definition of ‘LastNucCX’ with type ‘int’
  545 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |            ^~~~~~~~~
sdlwin.c:2330:27: error: redefinition of ‘LastNucCY’
 2330 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                           ^~~~~~~~~
sdlwin.c:545:27: note: previous definition of ‘LastNucCY’ with type ‘int’
  545 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                           ^~~~~~~~~
sdlwin.c:2330:42: error: redefinition of ‘LastNucHitR’
 2330 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                                          ^~~~~~~~~~~
sdlwin.c:545:42: note: previous definition of ‘LastNucHitR’ with type ‘int’
  545 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                                          ^~~~~~~~~~~
sdlwin.c:2339:3: error: conflicting types for ‘ElemInfo’; have ‘struct <anonymous>’
 2339 | } ElemInfo;
      |   ^~~~~~~~
sdlwin.c:554:3: note: previous declaration of ‘ElemInfo’ with type ‘ElemInfo’
  554 | } ElemInfo;
      |   ^~~~~~~~
sdlwin.c:2341:23: error: conflicting types for ‘ElemTable’; have ‘const ElemInfo[]’
 2341 | static const ElemInfo ElemTable[] = {
      |                       ^~~~~~~~~
sdlwin.c:556:23: note: previous definition of ‘ElemTable’ with type ‘const ElemInfo[119]’
  556 | static const ElemInfo ElemTable[] = {
      |                       ^~~~~~~~~
sdlwin.c:2468:3: error: conflicting types for ‘Sphere3D’; have ‘struct <anonymous>’
 2468 | } Sphere3D;
      |   ^~~~~~~~
sdlwin.c:683:3: note: previous declaration of ‘Sphere3D’ with type ‘Sphere3D’
  683 | } Sphere3D;
      |   ^~~~~~~~
sdlwin.c:2470:13: error: redefinition of ‘PutPixelSafe’
 2470 | static void PutPixelSafe( int x, int y, Pixel col )
      |             ^~~~~~~~~~~~
sdlwin.c:685:13: note: previous definition of ‘PutPixelSafe’ with type ‘void(int,  int,  Pixel)’ {aka ‘void(int,  int,  int)’}
  685 | static void PutPixelSafe( int x, int y, Pixel col )
      |             ^~~~~~~~~~~~
sdlwin.c:2476:13: error: redefinition of ‘DrawSphere3D’
 2476 | static void DrawSphere3D( int cx, int cy, int r, Pixel baseCol )
      |             ^~~~~~~~~~~~
sdlwin.c:691:13: note: previous definition of ‘DrawSphere3D’ with type ‘void(int,  int,  int,  Pixel)’ {aka ‘void(int,  int,  int,  int)’}
  691 | static void DrawSphere3D( int cx, int cy, int r, Pixel baseCol )
      |             ^~~~~~~~~~~~
sdlwin.c:2514:13: error: redefinition of ‘Rotate3D’
 2514 | static void Rotate3D( double x, double y, double z,
      |             ^~~~~~~~
sdlwin.c:729:13: note: previous definition of ‘Rotate3D’ with type ‘void(double,  double,  double,  double,  double,  double,  double *, double *, double *)’
  729 | static void Rotate3D( double x, double y, double z,
      |             ^~~~~~~~
sdlwin.c:2529:12: error: redefinition of ‘ComputeShells’
 2529 | static int ComputeShells( int z, int shells[8] )
      |            ^~~~~~~~~~~~~
sdlwin.c:744:12: note: previous definition of ‘ComputeShells’ with type ‘int(int,  int *)’
  744 | static int ComputeShells( int z, int shells[8] )
      |            ^~~~~~~~~~~~~
sdlwin.c:2544:12: error: redefinition of ‘CmpSphereZ’
 2544 | static int CmpSphereZ( const void *a, const void *b )
      |            ^~~~~~~~~~
sdlwin.c:759:12: note: previous definition of ‘CmpSphereZ’ with type ‘int(const void *, const void *)’
  759 | static int CmpSphereZ( const void *a, const void *b )
      |            ^~~~~~~~~~
sdlwin.c:2555:13: error: redefinition of ‘DrawAtomInspector’
 2555 | static void DrawAtomInspector()
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:770:13: note: previous definition of ‘DrawAtomInspector’ with type ‘void(void)’
  770 | static void DrawAtomInspector()
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:2725:13: error: redefinition of ‘DrawNucleusInspector’
 2725 | static void DrawNucleusInspector()
      |             ^~~~~~~~~~~~~~~~~~~~
sdlwin.c:940:13: note: previous definition of ‘DrawNucleusInspector’ with type ‘void(void)’
  940 | static void DrawNucleusInspector()
      |             ^~~~~~~~~~~~~~~~~~~~
sdlwin.c:2871:13: error: redefinition of ‘OpenPeriodicTableDialog’
 2871 | static void OpenPeriodicTableDialog()
      |             ^~~~~~~~~~~~~~~~~~~~~~~
sdlwin.c:1086:13: note: previous definition of ‘OpenPeriodicTableDialog’ with type ‘void(void)’
 1086 | static void OpenPeriodicTableDialog()
      |             ^~~~~~~~~~~~~~~~~~~~~~~
sdlwin.c:2922:20: error: redefinition of ‘FindClickedAtom’
 2922 | static Atom __far *FindClickedAtom( int mx, int my )
      |                    ^~~~~~~~~~~~~~~
sdlwin.c:1137:20: note: previous definition of ‘FindClickedAtom’ with type ‘Atom *(int,  int)’ {aka ‘struct _Atom *(int,  int)’}
 1137 | static Atom __far *FindClickedAtom( int mx, int my )
      |                    ^~~~~~~~~~~~~~~
sdlwin.c:2951:13: error: redefinition of ‘FillRectBuffer’
 2951 | static void FillRectBuffer( int x, int y, int w, int h, Pixel col )
      |             ^~~~~~~~~~~~~~
sdlwin.c:1166:13: note: previous definition of ‘FillRectBuffer’ with type ‘void(int,  int,  int,  int,  Pixel)’ {aka ‘void(int,  int,  int,  int,  int)’}
 1166 | static void FillRectBuffer( int x, int y, int w, int h, Pixel col )
      |             ^~~~~~~~~~~~~~
sdlwin.c:2973:13: error: redefinition of ‘DrawBoldText’
 2973 | static void DrawBoldText( int x, int y, const char *text, int col )
      |             ^~~~~~~~~~~~
sdlwin.c:1188:13: note: previous definition of ‘DrawBoldText’ with type ‘void(int,  int,  const char *, int)’
 1188 | static void DrawBoldText( int x, int y, const char *text, int col )
      |             ^~~~~~~~~~~~
sdlwin.c:2981:13: error: redefinition of ‘DrawMoleculeInfoPanel’
 2981 | static void DrawMoleculeInfoPanel(void)
      |             ^~~~~~~~~~~~~~~~~~~~~
sdlwin.c:1196:13: note: previous definition of ‘DrawMoleculeInfoPanel’ with type ‘void(void)’
 1196 | static void DrawMoleculeInfoPanel(void)
      |             ^~~~~~~~~~~~~~~~~~~~~
sdlwin.c:3043:13: error: redefinition of ‘DrawUI’
 3043 | static void DrawUI()
      |             ^~~~~~
sdlwin.c:1258:13: note: previous definition of ‘DrawUI’ with type ‘void(void)’
 1258 | static void DrawUI()
      |             ^~~~~~
sdlwin.c:3117:12: error: redefinition of ‘HandleUIClick’
 3117 | static int HandleUIClick( int mx, int my )
      |            ^~~~~~~~~~~~~
sdlwin.c:1332:12: note: previous definition of ‘HandleUIClick’ with type ‘int(int,  int)’
 1332 | static int HandleUIClick( int mx, int my )
      |            ^~~~~~~~~~~~~
sdlwin.c:3188:1: error: expected identifier or ‘(’ before ‘{’ token
 3188 | {
      | ^
sdlwin.c:3203:13: error: redefinition of ‘ProcessEvent’
 3203 | static void ProcessEvent( event )
      |             ^~~~~~~~~~~~
sdlwin.c:1418:13: note: previous definition of ‘ProcessEvent’ with type ‘void()’
 1418 | static void ProcessEvent( event )
      |             ^~~~~~~~~~~~
sdlwin.c:3467:5: error: redefinition of ‘FetchEvent’
 3467 | int FetchEvent( wait )
      |     ^~~~~~~~~~
sdlwin.c:1682:5: note: previous definition of ‘FetchEvent’ with type ‘int()’
 1682 | int FetchEvent( wait )
      |     ^~~~~~~~~~
sdlwin.c:3510:5: error: redefinition of ‘OpenDisplay’
 3510 | int OpenDisplay( x, y )
      |     ^~~~~~~~~~~
sdlwin.c:1725:5: note: previous definition of ‘OpenDisplay’ with type ‘int()’
 1725 | int OpenDisplay( x, y )
      |     ^~~~~~~~~~~
sdlwin.c:3567:5: error: redefinition of ‘CreateImage’
 3567 | int CreateImage()
      |     ^~~~~~~~~~~
sdlwin.c:1782:5: note: previous definition of ‘CreateImage’ with type ‘int(void)’
 1782 | int CreateImage()
      |     ^~~~~~~~~~~
sdlwin.c:3613:3: error: conflicting types for ‘MenuItem’; have ‘struct <anonymous>’
 3613 | } MenuItem;
      |   ^~~~~~~~
sdlwin.c:1828:3: note: previous declaration of ‘MenuItem’ with type ‘MenuItem’
 1828 | } MenuItem;
      |   ^~~~~~~~
sdlwin.c:3620:3: error: conflicting types for ‘MenuCategory’; have ‘struct <anonymous>’
 3620 | } MenuCategory;
      |   ^~~~~~~~~~~~
sdlwin.c:1835:3: note: previous declaration of ‘MenuCategory’ with type ‘MenuCategory’
 1835 | } MenuCategory;
      |   ^~~~~~~~~~~~
sdlwin.c:3631:12: error: redefinition of ‘NumLangFiles’
 3631 | static int NumLangFiles = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:1846:12: note: previous definition of ‘NumLangFiles’ with type ‘int’
 1846 | static int NumLangFiles = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:3632:12: error: redefinition of ‘CurrentLangIdx’
 3632 | static int CurrentLangIdx = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:1847:12: note: previous definition of ‘CurrentLangIdx’ with type ‘int’
 1847 | static int CurrentLangIdx = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:3633:12: error: redefinition of ‘ShowMolInfo’
 3633 | static int ShowMolInfo = 1;
      |            ^~~~~~~~~~~
sdlwin.c:1848:12: note: previous definition of ‘ShowMolInfo’ with type ‘int’
 1848 | static int ShowMolInfo = 1;
      |            ^~~~~~~~~~~
sdlwin.c:3634:12: error: redefinition of ‘WindowMinimized’
 3634 | static int WindowMinimized = 0;
      |            ^~~~~~~~~~~~~~~
sdlwin.c:1849:12: note: previous definition of ‘WindowMinimized’ with type ‘int’
 1849 | static int WindowMinimized = 0;
      |            ^~~~~~~~~~~~~~~
sdlwin.c:3636:20: error: redefinition of ‘TR’
 3636 | static const char *TR( int idx )
      |                    ^~
sdlwin.c:1851:20: note: previous definition of ‘TR’ with type ‘const char *(int)’
 1851 | static const char *TR( int idx )
      |                    ^~
sdlwin.c:3643:13: error: redefinition of ‘GetLanguagesDir’
 3643 | static void GetLanguagesDir( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~
sdlwin.c:1858:13: note: previous definition of ‘GetLanguagesDir’ with type ‘void(char *, size_t)’ {aka ‘void(char *, long unsigned int)’}
 1858 | static void GetLanguagesDir( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~
sdlwin.c:3656:13: error: redefinition of ‘LoadLanguageFile’
 3656 | static void LoadLanguageFile( const char *filename )
      |             ^~~~~~~~~~~~~~~~
sdlwin.c:1871:13: note: previous definition of ‘LoadLanguageFile’ with type ‘void(const char *)’
 1871 | static void LoadLanguageFile( const char *filename )
      |             ^~~~~~~~~~~~~~~~
sdlwin.c:3690:13: error: redefinition of ‘ScanLanguages’
 3690 | static void ScanLanguages(void)
      |             ^~~~~~~~~~~~~
sdlwin.c:1905:13: note: previous definition of ‘ScanLanguages’ with type ‘void(void)’
 1905 | static void ScanLanguages(void)
      |             ^~~~~~~~~~~~~
sdlwin.c:3737:21: error: conflicting types for ‘Menus’; have ‘MenuCategory[]’
 3737 | static MenuCategory Menus[] = {
      |                     ^~~~~
sdlwin.c:1952:21: note: previous definition of ‘Menus’ with type ‘MenuCategory[7]’
 1952 | static MenuCategory Menus[] = {
      |                     ^~~~~
sdlwin.c:3791:12: error: redefinition of ‘ActiveMenu’
 3791 | static int ActiveMenu = -1;
      |            ^~~~~~~~~~
sdlwin.c:2006:12: note: previous definition of ‘ActiveMenu’ with type ‘int’
 2006 | static int ActiveMenu = -1;
      |            ^~~~~~~~~~
sdlwin.c:3792:12: error: redefinition of ‘ShowConsole’
 3792 | static int ShowConsole = 1;
      |            ^~~~~~~~~~~
sdlwin.c:2007:12: note: previous definition of ‘ShowConsole’ with type ‘int’
 2007 | static int ShowConsole = 1;
      |            ^~~~~~~~~~~
sdlwin.c:3793:12: error: redefinition of ‘AutoRotate’
 3793 | static int AutoRotate = 1;
      |            ^~~~~~~~~~
sdlwin.c:2008:12: note: previous definition of ‘AutoRotate’ with type ‘int’
 2008 | static int AutoRotate = 1;
      |            ^~~~~~~~~~
sdlwin.c:3794:12: error: redefinition of ‘AutoDir’
 3794 | static int AutoDir = 1;
      |            ^~~~~~~
sdlwin.c:2009:12: note: previous definition of ‘AutoDir’ with type ‘int’
 2009 | static int AutoDir = 1;
      |            ^~~~~~~
sdlwin.c:3795:13: error: redefinition of ‘CmdInput’
 3795 | static char CmdInput[256] = "";
      |             ^~~~~~~~
sdlwin.c:2010:13: note: previous definition of ‘CmdInput’ with type ‘char[256]’
 2010 | static char CmdInput[256] = "";
      |             ^~~~~~~~
sdlwin.c:3796:13: error: redefinition of ‘CmdStatus’
 3796 | static char CmdStatus[256] = "Skriv kommando + Enter (Pil opp/ned: historikk, Tab: skjul)";
      |             ^~~~~~~~~
sdlwin.c:2011:13: note: previous definition of ‘CmdStatus’ with type ‘char[256]’
 2011 | static char CmdStatus[256] = "Skriv kommando + Enter (Pil opp/ned: historikk, Tab: skjul)";
      |             ^~~~~~~~~
sdlwin.c:3799:12: error: redefinition of ‘HistCount’
 3799 | static int HistCount = 0;
      |            ^~~~~~~~~
sdlwin.c:2014:12: note: previous definition of ‘HistCount’ with type ‘int’
 2014 | static int HistCount = 0;
      |            ^~~~~~~~~
sdlwin.c:3800:12: error: redefinition of ‘HistPos’
 3800 | static int HistPos = 0;
      |            ^~~~~~~
sdlwin.c:2015:12: note: previous definition of ‘HistPos’ with type ‘int’
 2015 | static int HistPos = 0;
      |            ^~~~~~~
sdlwin.c:3805:13: error: redefinition of ‘AddHistory’
 3805 | static void AddHistory( const char *cmd )
      |             ^~~~~~~~~~
sdlwin.c:2020:13: note: previous definition of ‘AddHistory’ with type ‘void(const char *)’
 2020 | static void AddHistory( const char *cmd )
      |             ^~~~~~~~~~
sdlwin.c:3858:13: error: redefinition of ‘GetHelpScriptPath’
 3858 | static void GetHelpScriptPath( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:2073:13: note: previous definition of ‘GetHelpScriptPath’ with type ‘void(char *, size_t)’ {aka ‘void(char *, long unsigned int)’}
 2073 | static void GetHelpScriptPath( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:3869:13: error: redefinition of ‘OpenPDBDialog’
 3869 | static void OpenPDBDialog()
      |             ^~~~~~~~~~~~~
sdlwin.c:2084:13: note: previous definition of ‘OpenPDBDialog’ with type ‘void(void)’
 2084 | static void OpenPDBDialog()
      |             ^~~~~~~~~~~~~
sdlwin.c:3913:13: error: redefinition of ‘ShowHelpDialog’
 3913 | static void ShowHelpDialog()
      |             ^~~~~~~~~~~~~~
sdlwin.c:2128:13: note: previous definition of ‘ShowHelpDialog’ with type ‘void(void)’
 2128 | static void ShowHelpDialog()
      |             ^~~~~~~~~~~~~~
sdlwin.c:3928:13: error: redefinition of ‘ShowAboutDialog’
 3928 | static void ShowAboutDialog()
      |             ^~~~~~~~~~~~~~~
sdlwin.c:2143:13: note: previous definition of ‘ShowAboutDialog’ with type ‘void(void)’
 2143 | static void ShowAboutDialog()
      |             ^~~~~~~~~~~~~~~
sdlwin.c:3943:20: error: redefinition of ‘LangCmdTokens’
 3943 | static const char *LangCmdTokens[MAX_LANG_FILES] = {
      |                    ^~~~~~~~~~~~~
sdlwin.c:2158:20: note: previous definition of ‘LangCmdTokens’ with type ‘const char *[16]’
 2158 | static const char *LangCmdTokens[MAX_LANG_FILES] = {
      |                    ^~~~~~~~~~~~~
sdlwin.c:3950:13: error: redefinition of ‘RebuildMenuLabels’
 3950 | static void RebuildMenuLabels(void)
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:2165:13: note: previous definition of ‘RebuildMenuLabels’ with type ‘void(void)’
 2165 | static void RebuildMenuLabels(void)
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:4019:13: error: redefinition of ‘RunRasMolCmd’
 4019 | static void RunRasMolCmd( const char *cmd )
      |             ^~~~~~~~~~~~
sdlwin.c:2234:13: note: previous definition of ‘RunRasMolCmd’ with type ‘void(const char *)’
 2234 | static void RunRasMolCmd( const char *cmd )
      |             ^~~~~~~~~~~~
sdlwin.c:4099:12: error: redefinition of ‘AtomViewActive’
 4099 | static int AtomViewActive = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:2314:12: note: previous definition of ‘AtomViewActive’ with type ‘int’
 2314 | static int AtomViewActive = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:4100:12: error: redefinition of ‘AtomViewElem’
 4100 | static int AtomViewElem = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:2315:12: note: previous definition of ‘AtomViewElem’ with type ‘int’
 2315 | static int AtomViewElem = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:4101:12: error: redefinition of ‘AtomViewSerNo’
 4101 | static int AtomViewSerNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:2316:12: note: previous definition of ‘AtomViewSerNo’ with type ‘int’
 2316 | static int AtomViewSerNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:4102:13: error: redefinition of ‘AtomViewName’
 4102 | static char AtomViewName[16] = "";
      |             ^~~~~~~~~~~~
sdlwin.c:2317:13: note: previous definition of ‘AtomViewName’ with type ‘char[16]’
 2317 | static char AtomViewName[16] = "";
      |             ^~~~~~~~~~~~
sdlwin.c:4103:13: error: redefinition of ‘AtomViewRes’
 4103 | static char AtomViewRes[16] = "";
      |             ^~~~~~~~~~~
sdlwin.c:2318:13: note: previous definition of ‘AtomViewRes’ with type ‘char[16]’
 2318 | static char AtomViewRes[16] = "";
      |             ^~~~~~~~~~~
sdlwin.c:4104:12: error: redefinition of ‘AtomViewResNo’
 4104 | static int AtomViewResNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:2319:12: note: previous definition of ‘AtomViewResNo’ with type ‘int’
 2319 | static int AtomViewResNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:4105:13: error: redefinition of ‘AtomViewChain’
 4105 | static char AtomViewChain = ' ';
      |             ^~~~~~~~~~~~~
sdlwin.c:2320:13: note: previous definition of ‘AtomViewChain’ with type ‘char’
 2320 | static char AtomViewChain = ' ';
      |             ^~~~~~~~~~~~~
sdlwin.c:4106:15: error: redefinition of ‘AtomViewX’
 4106 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |               ^~~~~~~~~
sdlwin.c:2321:15: note: previous definition of ‘AtomViewX’ with type ‘double’
 2321 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |               ^~~~~~~~~
sdlwin.c:4106:32: error: redefinition of ‘AtomViewY’
 4106 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                ^~~~~~~~~
sdlwin.c:2321:32: note: previous definition of ‘AtomViewY’ with type ‘double’
 2321 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                ^~~~~~~~~
sdlwin.c:4106:49: error: redefinition of ‘AtomViewZ’
 4106 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                                 ^~~~~~~~~
sdlwin.c:2321:49: note: previous definition of ‘AtomViewZ’ with type ‘double’
 2321 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                                 ^~~~~~~~~
sdlwin.c:4107:15: error: redefinition of ‘AtomPhase’
 4107 | static double AtomPhase = 0.0;
      |               ^~~~~~~~~
sdlwin.c:2322:15: note: previous definition of ‘AtomPhase’ with type ‘double’
 2322 | static double AtomPhase = 0.0;
      |               ^~~~~~~~~
sdlwin.c:4108:15: error: redefinition of ‘AtomZoom’
 4108 | static double AtomZoom = 1.0;
      |               ^~~~~~~~
sdlwin.c:2323:15: note: previous definition of ‘AtomZoom’ with type ‘double’
 2323 | static double AtomZoom = 1.0;
      |               ^~~~~~~~
sdlwin.c:4109:15: error: redefinition of ‘AtomRotX’
 4109 | static double AtomRotX = 0.0;
      |               ^~~~~~~~
sdlwin.c:2324:15: note: previous definition of ‘AtomRotX’ with type ‘double’
 2324 | static double AtomRotX = 0.0;
      |               ^~~~~~~~
sdlwin.c:4110:15: error: redefinition of ‘AtomRotY’
 4110 | static double AtomRotY = 0.0;
      |               ^~~~~~~~
sdlwin.c:2325:15: note: previous definition of ‘AtomRotY’ with type ‘double’
 2325 | static double AtomRotY = 0.0;
      |               ^~~~~~~~
sdlwin.c:4111:12: error: redefinition of ‘NucleusViewActive’
 4111 | static int NucleusViewActive = 0;
      |            ^~~~~~~~~~~~~~~~~
sdlwin.c:2326:12: note: previous definition of ‘NucleusViewActive’ with type ‘int’
 2326 | static int NucleusViewActive = 0;
      |            ^~~~~~~~~~~~~~~~~
sdlwin.c:4112:15: error: redefinition of ‘NucZoom’
 4112 | static double NucZoom = 1.0;
      |               ^~~~~~~
sdlwin.c:2327:15: note: previous definition of ‘NucZoom’ with type ‘double’
 2327 | static double NucZoom = 1.0;
      |               ^~~~~~~
sdlwin.c:4113:15: error: redefinition of ‘NucRotX’
 4113 | static double NucRotX = 0.0;
      |               ^~~~~~~
sdlwin.c:2328:15: note: previous definition of ‘NucRotX’ with type ‘double’
 2328 | static double NucRotX = 0.0;
      |               ^~~~~~~
sdlwin.c:4114:15: error: redefinition of ‘NucRotY’
 4114 | static double NucRotY = 0.0;
      |               ^~~~~~~
sdlwin.c:2329:15: note: previous definition of ‘NucRotY’ with type ‘double’
 2329 | static double NucRotY = 0.0;
      |               ^~~~~~~
sdlwin.c:4115:12: error: redefinition of ‘LastNucCX’
 4115 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |            ^~~~~~~~~
sdlwin.c:2330:12: note: previous definition of ‘LastNucCX’ with type ‘int’
 2330 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |            ^~~~~~~~~
sdlwin.c:4115:27: error: redefinition of ‘LastNucCY’
 4115 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                           ^~~~~~~~~
sdlwin.c:2330:27: note: previous definition of ‘LastNucCY’ with type ‘int’
 2330 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                           ^~~~~~~~~
sdlwin.c:4115:42: error: redefinition of ‘LastNucHitR’
 4115 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                                          ^~~~~~~~~~~
sdlwin.c:2330:42: note: previous definition of ‘LastNucHitR’ with type ‘int’
 2330 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                                          ^~~~~~~~~~~
sdlwin.c:4124:3: error: conflicting types for ‘ElemInfo’; have ‘struct <anonymous>’
 4124 | } ElemInfo;
      |   ^~~~~~~~
sdlwin.c:2339:3: note: previous declaration of ‘ElemInfo’ with type ‘ElemInfo’
 2339 | } ElemInfo;
      |   ^~~~~~~~
sdlwin.c:4126:23: error: conflicting types for ‘ElemTable’; have ‘const ElemInfo[]’
 4126 | static const ElemInfo ElemTable[] = {
      |                       ^~~~~~~~~
sdlwin.c:2341:23: note: previous definition of ‘ElemTable’ with type ‘const ElemInfo[119]’
 2341 | static const ElemInfo ElemTable[] = {
      |                       ^~~~~~~~~
sdlwin.c:4253:3: error: conflicting types for ‘Sphere3D’; have ‘struct <anonymous>’
 4253 | } Sphere3D;
      |   ^~~~~~~~
sdlwin.c:2468:3: note: previous declaration of ‘Sphere3D’ with type ‘Sphere3D’
 2468 | } Sphere3D;
      |   ^~~~~~~~
sdlwin.c:4255:13: error: redefinition of ‘PutPixelSafe’
 4255 | static void PutPixelSafe( int x, int y, Pixel col )
      |             ^~~~~~~~~~~~
sdlwin.c:2470:13: note: previous definition of ‘PutPixelSafe’ with type ‘void(int,  int,  Pixel)’ {aka ‘void(int,  int,  int)’}
 2470 | static void PutPixelSafe( int x, int y, Pixel col )
      |             ^~~~~~~~~~~~
sdlwin.c:4261:13: error: redefinition of ‘DrawSphere3D’
 4261 | static void DrawSphere3D( int cx, int cy, int r, Pixel baseCol )
      |             ^~~~~~~~~~~~
sdlwin.c:2476:13: note: previous definition of ‘DrawSphere3D’ with type ‘void(int,  int,  int,  Pixel)’ {aka ‘void(int,  int,  int,  int)’}
 2476 | static void DrawSphere3D( int cx, int cy, int r, Pixel baseCol )
      |             ^~~~~~~~~~~~
sdlwin.c:4299:13: error: redefinition of ‘Rotate3D’
 4299 | static void Rotate3D( double x, double y, double z,
      |             ^~~~~~~~
sdlwin.c:2514:13: note: previous definition of ‘Rotate3D’ with type ‘void(double,  double,  double,  double,  double,  double,  double *, double *, double *)’
 2514 | static void Rotate3D( double x, double y, double z,
      |             ^~~~~~~~
sdlwin.c:4314:12: error: redefinition of ‘ComputeShells’
 4314 | static int ComputeShells( int z, int shells[8] )
      |            ^~~~~~~~~~~~~
sdlwin.c:2529:12: note: previous definition of ‘ComputeShells’ with type ‘int(int,  int *)’
 2529 | static int ComputeShells( int z, int shells[8] )
      |            ^~~~~~~~~~~~~
sdlwin.c:4329:12: error: redefinition of ‘CmpSphereZ’
 4329 | static int CmpSphereZ( const void *a, const void *b )
      |            ^~~~~~~~~~
sdlwin.c:2544:12: note: previous definition of ‘CmpSphereZ’ with type ‘int(const void *, const void *)’
 2544 | static int CmpSphereZ( const void *a, const void *b )
      |            ^~~~~~~~~~
sdlwin.c:4340:13: error: redefinition of ‘DrawAtomInspector’
 4340 | static void DrawAtomInspector()
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:2555:13: note: previous definition of ‘DrawAtomInspector’ with type ‘void(void)’
 2555 | static void DrawAtomInspector()
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:4510:13: error: redefinition of ‘DrawNucleusInspector’
 4510 | static void DrawNucleusInspector()
      |             ^~~~~~~~~~~~~~~~~~~~
sdlwin.c:2725:13: note: previous definition of ‘DrawNucleusInspector’ with type ‘void(void)’
 2725 | static void DrawNucleusInspector()
      |             ^~~~~~~~~~~~~~~~~~~~
sdlwin.c:4656:13: error: redefinition of ‘OpenPeriodicTableDialog’
 4656 | static void OpenPeriodicTableDialog()
      |             ^~~~~~~~~~~~~~~~~~~~~~~
sdlwin.c:2871:13: note: previous definition of ‘OpenPeriodicTableDialog’ with type ‘void(void)’
 2871 | static void OpenPeriodicTableDialog()
      |             ^~~~~~~~~~~~~~~~~~~~~~~
sdlwin.c:4707:20: error: redefinition of ‘FindClickedAtom’
 4707 | static Atom __far *FindClickedAtom( int mx, int my )
      |                    ^~~~~~~~~~~~~~~
sdlwin.c:2922:20: note: previous definition of ‘FindClickedAtom’ with type ‘Atom *(int,  int)’ {aka ‘struct _Atom *(int,  int)’}
 2922 | static Atom __far *FindClickedAtom( int mx, int my )
      |                    ^~~~~~~~~~~~~~~
sdlwin.c:4736:13: error: redefinition of ‘FillRectBuffer’
 4736 | static void FillRectBuffer( int x, int y, int w, int h, Pixel col )
      |             ^~~~~~~~~~~~~~
sdlwin.c:2951:13: note: previous definition of ‘FillRectBuffer’ with type ‘void(int,  int,  int,  int,  Pixel)’ {aka ‘void(int,  int,  int,  int,  int)’}
 2951 | static void FillRectBuffer( int x, int y, int w, int h, Pixel col )
      |             ^~~~~~~~~~~~~~
sdlwin.c:4758:13: error: redefinition of ‘DrawBoldText’
 4758 | static void DrawBoldText( int x, int y, const char *text, int col )
      |             ^~~~~~~~~~~~
sdlwin.c:2973:13: note: previous definition of ‘DrawBoldText’ with type ‘void(int,  int,  const char *, int)’
 2973 | static void DrawBoldText( int x, int y, const char *text, int col )
      |             ^~~~~~~~~~~~
sdlwin.c:4766:13: error: redefinition of ‘DrawMoleculeInfoPanel’
 4766 | static void DrawMoleculeInfoPanel(void)
      |             ^~~~~~~~~~~~~~~~~~~~~
sdlwin.c:2981:13: note: previous definition of ‘DrawMoleculeInfoPanel’ with type ‘void(void)’
 2981 | static void DrawMoleculeInfoPanel(void)
      |             ^~~~~~~~~~~~~~~~~~~~~
sdlwin.c:4828:13: error: redefinition of ‘DrawUI’
 4828 | static void DrawUI()
      |             ^~~~~~
sdlwin.c:3043:13: note: previous definition of ‘DrawUI’ with type ‘void(void)’
 3043 | static void DrawUI()
      |             ^~~~~~
sdlwin.c:4902:12: error: redefinition of ‘HandleUIClick’
 4902 | static int HandleUIClick( int mx, int my )
      |            ^~~~~~~~~~~~~
sdlwin.c:3117:12: note: previous definition of ‘HandleUIClick’ with type ‘int(int,  int)’
 3117 | static int HandleUIClick( int mx, int my )
      |            ^~~~~~~~~~~~~
sdlwin.c:4973:1: error: expected identifier or ‘(’ before ‘{’ token
 4973 | {
      | ^
sdlwin.c:4988:13: error: redefinition of ‘ProcessEvent’
 4988 | static void ProcessEvent( event )
      |             ^~~~~~~~~~~~
sdlwin.c:3203:13: note: previous definition of ‘ProcessEvent’ with type ‘void()’
 3203 | static void ProcessEvent( event )
      |             ^~~~~~~~~~~~
sdlwin.c:5252:5: error: redefinition of ‘FetchEvent’
 5252 | int FetchEvent( wait )
      |     ^~~~~~~~~~
sdlwin.c:1682:5: note: previous definition of ‘FetchEvent’ with type ‘int()’
 1682 | int FetchEvent( wait )
      |     ^~~~~~~~~~
sdlwin.c:5295:5: error: redefinition of ‘OpenDisplay’
 5295 | int OpenDisplay( x, y )
      |     ^~~~~~~~~~~
sdlwin.c:1725:5: note: previous definition of ‘OpenDisplay’ with type ‘int()’
 1725 | int OpenDisplay( x, y )
      |     ^~~~~~~~~~~
sdlwin.c:5352:5: error: redefinition of ‘CreateImage’
 5352 | int CreateImage()
      |     ^~~~~~~~~~~
sdlwin.c:1782:5: note: previous definition of ‘CreateImage’ with type ‘int(void)’
 1782 | int CreateImage()
      |     ^~~~~~~~~~~
sdlwin.c:5398:3: error: conflicting types for ‘MenuItem’; have ‘struct <anonymous>’
 5398 | } MenuItem;
      |   ^~~~~~~~
sdlwin.c:3613:3: note: previous declaration of ‘MenuItem’ with type ‘MenuItem’
 3613 | } MenuItem;
      |   ^~~~~~~~
sdlwin.c:5405:3: error: conflicting types for ‘MenuCategory’; have ‘struct <anonymous>’
 5405 | } MenuCategory;
      |   ^~~~~~~~~~~~
sdlwin.c:3620:3: note: previous declaration of ‘MenuCategory’ with type ‘MenuCategory’
 3620 | } MenuCategory;
      |   ^~~~~~~~~~~~
sdlwin.c:5416:12: error: redefinition of ‘NumLangFiles’
 5416 | static int NumLangFiles = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:3631:12: note: previous definition of ‘NumLangFiles’ with type ‘int’
 3631 | static int NumLangFiles = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:5417:12: error: redefinition of ‘CurrentLangIdx’
 5417 | static int CurrentLangIdx = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:3632:12: note: previous definition of ‘CurrentLangIdx’ with type ‘int’
 3632 | static int CurrentLangIdx = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:5418:12: error: redefinition of ‘ShowMolInfo’
 5418 | static int ShowMolInfo = 1;
      |            ^~~~~~~~~~~
sdlwin.c:3633:12: note: previous definition of ‘ShowMolInfo’ with type ‘int’
 3633 | static int ShowMolInfo = 1;
      |            ^~~~~~~~~~~
sdlwin.c:5419:12: error: redefinition of ‘WindowMinimized’
 5419 | static int WindowMinimized = 0;
      |            ^~~~~~~~~~~~~~~
sdlwin.c:3634:12: note: previous definition of ‘WindowMinimized’ with type ‘int’
 3634 | static int WindowMinimized = 0;
      |            ^~~~~~~~~~~~~~~
sdlwin.c:5421:20: error: redefinition of ‘TR’
 5421 | static const char *TR( int idx )
      |                    ^~
sdlwin.c:3636:20: note: previous definition of ‘TR’ with type ‘const char *(int)’
 3636 | static const char *TR( int idx )
      |                    ^~
sdlwin.c:5428:13: error: redefinition of ‘GetLanguagesDir’
 5428 | static void GetLanguagesDir( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~
sdlwin.c:3643:13: note: previous definition of ‘GetLanguagesDir’ with type ‘void(char *, size_t)’ {aka ‘void(char *, long unsigned int)’}
 3643 | static void GetLanguagesDir( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~
sdlwin.c:5441:13: error: redefinition of ‘LoadLanguageFile’
 5441 | static void LoadLanguageFile( const char *filename )
      |             ^~~~~~~~~~~~~~~~
sdlwin.c:3656:13: note: previous definition of ‘LoadLanguageFile’ with type ‘void(const char *)’
 3656 | static void LoadLanguageFile( const char *filename )
      |             ^~~~~~~~~~~~~~~~
sdlwin.c:5475:13: error: redefinition of ‘ScanLanguages’
 5475 | static void ScanLanguages(void)
      |             ^~~~~~~~~~~~~
sdlwin.c:3690:13: note: previous definition of ‘ScanLanguages’ with type ‘void(void)’
 3690 | static void ScanLanguages(void)
      |             ^~~~~~~~~~~~~
sdlwin.c:5522:21: error: conflicting types for ‘Menus’; have ‘MenuCategory[]’
 5522 | static MenuCategory Menus[] = {
      |                     ^~~~~
sdlwin.c:3737:21: note: previous definition of ‘Menus’ with type ‘MenuCategory[7]’
 3737 | static MenuCategory Menus[] = {
      |                     ^~~~~
sdlwin.c:5576:12: error: redefinition of ‘ActiveMenu’
 5576 | static int ActiveMenu = -1;
      |            ^~~~~~~~~~
sdlwin.c:3791:12: note: previous definition of ‘ActiveMenu’ with type ‘int’
 3791 | static int ActiveMenu = -1;
      |            ^~~~~~~~~~
sdlwin.c:5577:12: error: redefinition of ‘ShowConsole’
 5577 | static int ShowConsole = 1;
      |            ^~~~~~~~~~~
sdlwin.c:3792:12: note: previous definition of ‘ShowConsole’ with type ‘int’
 3792 | static int ShowConsole = 1;
      |            ^~~~~~~~~~~
sdlwin.c:5578:12: error: redefinition of ‘AutoRotate’
 5578 | static int AutoRotate = 1;
      |            ^~~~~~~~~~
sdlwin.c:3793:12: note: previous definition of ‘AutoRotate’ with type ‘int’
 3793 | static int AutoRotate = 1;
      |            ^~~~~~~~~~
sdlwin.c:5579:12: error: redefinition of ‘AutoDir’
 5579 | static int AutoDir = 1;
      |            ^~~~~~~
sdlwin.c:3794:12: note: previous definition of ‘AutoDir’ with type ‘int’
 3794 | static int AutoDir = 1;
      |            ^~~~~~~
sdlwin.c:5580:13: error: redefinition of ‘CmdInput’
 5580 | static char CmdInput[256] = "";
      |             ^~~~~~~~
sdlwin.c:3795:13: note: previous definition of ‘CmdInput’ with type ‘char[256]’
 3795 | static char CmdInput[256] = "";
      |             ^~~~~~~~
sdlwin.c:5581:13: error: redefinition of ‘CmdStatus’
 5581 | static char CmdStatus[256] = "Skriv kommando + Enter (Pil opp/ned: historikk, Tab: skjul)";
      |             ^~~~~~~~~
sdlwin.c:3796:13: note: previous definition of ‘CmdStatus’ with type ‘char[256]’
 3796 | static char CmdStatus[256] = "Skriv kommando + Enter (Pil opp/ned: historikk, Tab: skjul)";
      |             ^~~~~~~~~
sdlwin.c:5584:12: error: redefinition of ‘HistCount’
 5584 | static int HistCount = 0;
      |            ^~~~~~~~~
sdlwin.c:3799:12: note: previous definition of ‘HistCount’ with type ‘int’
 3799 | static int HistCount = 0;
      |            ^~~~~~~~~
sdlwin.c:5585:12: error: redefinition of ‘HistPos’
 5585 | static int HistPos = 0;
      |            ^~~~~~~
sdlwin.c:3800:12: note: previous definition of ‘HistPos’ with type ‘int’
 3800 | static int HistPos = 0;
      |            ^~~~~~~
sdlwin.c:5590:13: error: redefinition of ‘AddHistory’
 5590 | static void AddHistory( const char *cmd )
      |             ^~~~~~~~~~
sdlwin.c:3805:13: note: previous definition of ‘AddHistory’ with type ‘void(const char *)’
 3805 | static void AddHistory( const char *cmd )
      |             ^~~~~~~~~~
sdlwin.c:5643:13: error: redefinition of ‘GetHelpScriptPath’
 5643 | static void GetHelpScriptPath( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:3858:13: note: previous definition of ‘GetHelpScriptPath’ with type ‘void(char *, size_t)’ {aka ‘void(char *, long unsigned int)’}
 3858 | static void GetHelpScriptPath( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:5654:13: error: redefinition of ‘OpenPDBDialog’
 5654 | static void OpenPDBDialog()
      |             ^~~~~~~~~~~~~
sdlwin.c:3869:13: note: previous definition of ‘OpenPDBDialog’ with type ‘void(void)’
 3869 | static void OpenPDBDialog()
      |             ^~~~~~~~~~~~~
sdlwin.c:5698:13: error: redefinition of ‘ShowHelpDialog’
 5698 | static void ShowHelpDialog()
      |             ^~~~~~~~~~~~~~
sdlwin.c:3913:13: note: previous definition of ‘ShowHelpDialog’ with type ‘void(void)’
 3913 | static void ShowHelpDialog()
      |             ^~~~~~~~~~~~~~
sdlwin.c:5713:13: error: redefinition of ‘ShowAboutDialog’
 5713 | static void ShowAboutDialog()
      |             ^~~~~~~~~~~~~~~
sdlwin.c:3928:13: note: previous definition of ‘ShowAboutDialog’ with type ‘void(void)’
 3928 | static void ShowAboutDialog()
      |             ^~~~~~~~~~~~~~~
sdlwin.c:5728:20: error: redefinition of ‘LangCmdTokens’
 5728 | static const char *LangCmdTokens[MAX_LANG_FILES] = {
      |                    ^~~~~~~~~~~~~
sdlwin.c:3943:20: note: previous definition of ‘LangCmdTokens’ with type ‘const char *[16]’
 3943 | static const char *LangCmdTokens[MAX_LANG_FILES] = {
      |                    ^~~~~~~~~~~~~
sdlwin.c:5735:13: error: redefinition of ‘RebuildMenuLabels’
 5735 | static void RebuildMenuLabels(void)
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:3950:13: note: previous definition of ‘RebuildMenuLabels’ with type ‘void(void)’
 3950 | static void RebuildMenuLabels(void)
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:5804:13: error: redefinition of ‘RunRasMolCmd’
 5804 | static void RunRasMolCmd( const char *cmd )
      |             ^~~~~~~~~~~~
sdlwin.c:4019:13: note: previous definition of ‘RunRasMolCmd’ with type ‘void(const char *)’
 4019 | static void RunRasMolCmd( const char *cmd )
      |             ^~~~~~~~~~~~
sdlwin.c:5884:12: error: redefinition of ‘AtomViewActive’
 5884 | static int AtomViewActive = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:4099:12: note: previous definition of ‘AtomViewActive’ with type ‘int’
 4099 | static int AtomViewActive = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:5885:12: error: redefinition of ‘AtomViewElem’
 5885 | static int AtomViewElem = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:4100:12: note: previous definition of ‘AtomViewElem’ with type ‘int’
 4100 | static int AtomViewElem = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:5886:12: error: redefinition of ‘AtomViewSerNo’
 5886 | static int AtomViewSerNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:4101:12: note: previous definition of ‘AtomViewSerNo’ with type ‘int’
 4101 | static int AtomViewSerNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:5887:13: error: redefinition of ‘AtomViewName’
 5887 | static char AtomViewName[16] = "";
      |             ^~~~~~~~~~~~
sdlwin.c:4102:13: note: previous definition of ‘AtomViewName’ with type ‘char[16]’
 4102 | static char AtomViewName[16] = "";
      |             ^~~~~~~~~~~~
sdlwin.c:5888:13: error: redefinition of ‘AtomViewRes’
 5888 | static char AtomViewRes[16] = "";
      |             ^~~~~~~~~~~
sdlwin.c:4103:13: note: previous definition of ‘AtomViewRes’ with type ‘char[16]’
 4103 | static char AtomViewRes[16] = "";
      |             ^~~~~~~~~~~
sdlwin.c:5889:12: error: redefinition of ‘AtomViewResNo’
 5889 | static int AtomViewResNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:4104:12: note: previous definition of ‘AtomViewResNo’ with type ‘int’
 4104 | static int AtomViewResNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:5890:13: error: redefinition of ‘AtomViewChain’
 5890 | static char AtomViewChain = ' ';
      |             ^~~~~~~~~~~~~
sdlwin.c:4105:13: note: previous definition of ‘AtomViewChain’ with type ‘char’
 4105 | static char AtomViewChain = ' ';
      |             ^~~~~~~~~~~~~
sdlwin.c:5891:15: error: redefinition of ‘AtomViewX’
 5891 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |               ^~~~~~~~~
sdlwin.c:4106:15: note: previous definition of ‘AtomViewX’ with type ‘double’
 4106 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |               ^~~~~~~~~
sdlwin.c:5891:32: error: redefinition of ‘AtomViewY’
 5891 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                ^~~~~~~~~
sdlwin.c:4106:32: note: previous definition of ‘AtomViewY’ with type ‘double’
 4106 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                ^~~~~~~~~
sdlwin.c:5891:49: error: redefinition of ‘AtomViewZ’
 5891 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                                 ^~~~~~~~~
sdlwin.c:4106:49: note: previous definition of ‘AtomViewZ’ with type ‘double’
 4106 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                                 ^~~~~~~~~
sdlwin.c:5892:15: error: redefinition of ‘AtomPhase’
 5892 | static double AtomPhase = 0.0;
      |               ^~~~~~~~~
sdlwin.c:4107:15: note: previous definition of ‘AtomPhase’ with type ‘double’
 4107 | static double AtomPhase = 0.0;
      |               ^~~~~~~~~
sdlwin.c:5893:15: error: redefinition of ‘AtomZoom’
 5893 | static double AtomZoom = 1.0;
      |               ^~~~~~~~
sdlwin.c:4108:15: note: previous definition of ‘AtomZoom’ with type ‘double’
 4108 | static double AtomZoom = 1.0;
      |               ^~~~~~~~
sdlwin.c:5894:15: error: redefinition of ‘AtomRotX’
 5894 | static double AtomRotX = 0.0;
      |               ^~~~~~~~
sdlwin.c:4109:15: note: previous definition of ‘AtomRotX’ with type ‘double’
 4109 | static double AtomRotX = 0.0;
      |               ^~~~~~~~
sdlwin.c:5895:15: error: redefinition of ‘AtomRotY’
 5895 | static double AtomRotY = 0.0;
      |               ^~~~~~~~
sdlwin.c:4110:15: note: previous definition of ‘AtomRotY’ with type ‘double’
 4110 | static double AtomRotY = 0.0;
      |               ^~~~~~~~
sdlwin.c:5896:12: error: redefinition of ‘NucleusViewActive’
 5896 | static int NucleusViewActive = 0;
      |            ^~~~~~~~~~~~~~~~~
sdlwin.c:4111:12: note: previous definition of ‘NucleusViewActive’ with type ‘int’
 4111 | static int NucleusViewActive = 0;
      |            ^~~~~~~~~~~~~~~~~
sdlwin.c:5897:15: error: redefinition of ‘NucZoom’
 5897 | static double NucZoom = 1.0;
      |               ^~~~~~~
sdlwin.c:4112:15: note: previous definition of ‘NucZoom’ with type ‘double’
 4112 | static double NucZoom = 1.0;
      |               ^~~~~~~
sdlwin.c:5898:15: error: redefinition of ‘NucRotX’
 5898 | static double NucRotX = 0.0;
      |               ^~~~~~~
sdlwin.c:4113:15: note: previous definition of ‘NucRotX’ with type ‘double’
 4113 | static double NucRotX = 0.0;
      |               ^~~~~~~
sdlwin.c:5899:15: error: redefinition of ‘NucRotY’
 5899 | static double NucRotY = 0.0;
      |               ^~~~~~~
sdlwin.c:4114:15: note: previous definition of ‘NucRotY’ with type ‘double’
 4114 | static double NucRotY = 0.0;
      |               ^~~~~~~
sdlwin.c:5900:12: error: redefinition of ‘LastNucCX’
 5900 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |            ^~~~~~~~~
sdlwin.c:4115:12: note: previous definition of ‘LastNucCX’ with type ‘int’
 4115 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |            ^~~~~~~~~
sdlwin.c:5900:27: error: redefinition of ‘LastNucCY’
 5900 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                           ^~~~~~~~~
sdlwin.c:4115:27: note: previous definition of ‘LastNucCY’ with type ‘int’
 4115 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                           ^~~~~~~~~
sdlwin.c:5900:42: error: redefinition of ‘LastNucHitR’
 5900 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                                          ^~~~~~~~~~~
sdlwin.c:4115:42: note: previous definition of ‘LastNucHitR’ with type ‘int’
 4115 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                                          ^~~~~~~~~~~
sdlwin.c:5909:3: error: conflicting types for ‘ElemInfo’; have ‘struct <anonymous>’
 5909 | } ElemInfo;
      |   ^~~~~~~~
sdlwin.c:4124:3: note: previous declaration of ‘ElemInfo’ with type ‘ElemInfo’
 4124 | } ElemInfo;
      |   ^~~~~~~~
sdlwin.c:5911:23: error: conflicting types for ‘ElemTable’; have ‘const ElemInfo[]’
 5911 | static const ElemInfo ElemTable[] = {
      |                       ^~~~~~~~~
sdlwin.c:4126:23: note: previous definition of ‘ElemTable’ with type ‘const ElemInfo[119]’
 4126 | static const ElemInfo ElemTable[] = {
      |                       ^~~~~~~~~
sdlwin.c:6038:3: error: conflicting types for ‘Sphere3D’; have ‘struct <anonymous>’
 6038 | } Sphere3D;
      |   ^~~~~~~~
sdlwin.c:4253:3: note: previous declaration of ‘Sphere3D’ with type ‘Sphere3D’
 4253 | } Sphere3D;
      |   ^~~~~~~~
sdlwin.c:6040:13: error: redefinition of ‘PutPixelSafe’
 6040 | static void PutPixelSafe( int x, int y, Pixel col )
      |             ^~~~~~~~~~~~
sdlwin.c:4255:13: note: previous definition of ‘PutPixelSafe’ with type ‘void(int,  int,  Pixel)’ {aka ‘void(int,  int,  int)’}
 4255 | static void PutPixelSafe( int x, int y, Pixel col )
      |             ^~~~~~~~~~~~
sdlwin.c:6046:13: error: redefinition of ‘DrawSphere3D’
 6046 | static void DrawSphere3D( int cx, int cy, int r, Pixel baseCol )
      |             ^~~~~~~~~~~~
sdlwin.c:4261:13: note: previous definition of ‘DrawSphere3D’ with type ‘void(int,  int,  int,  Pixel)’ {aka ‘void(int,  int,  int,  int)’}
 4261 | static void DrawSphere3D( int cx, int cy, int r, Pixel baseCol )
      |             ^~~~~~~~~~~~
sdlwin.c:6084:13: error: redefinition of ‘Rotate3D’
 6084 | static void Rotate3D( double x, double y, double z,
      |             ^~~~~~~~
sdlwin.c:4299:13: note: previous definition of ‘Rotate3D’ with type ‘void(double,  double,  double,  double,  double,  double,  double *, double *, double *)’
 4299 | static void Rotate3D( double x, double y, double z,
      |             ^~~~~~~~
sdlwin.c:6099:12: error: redefinition of ‘ComputeShells’
 6099 | static int ComputeShells( int z, int shells[8] )
      |            ^~~~~~~~~~~~~
sdlwin.c:4314:12: note: previous definition of ‘ComputeShells’ with type ‘int(int,  int *)’
 4314 | static int ComputeShells( int z, int shells[8] )
      |            ^~~~~~~~~~~~~
sdlwin.c:6114:12: error: redefinition of ‘CmpSphereZ’
 6114 | static int CmpSphereZ( const void *a, const void *b )
      |            ^~~~~~~~~~
sdlwin.c:4329:12: note: previous definition of ‘CmpSphereZ’ with type ‘int(const void *, const void *)’
 4329 | static int CmpSphereZ( const void *a, const void *b )
      |            ^~~~~~~~~~
sdlwin.c:6125:13: error: redefinition of ‘DrawAtomInspector’
 6125 | static void DrawAtomInspector()
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:4340:13: note: previous definition of ‘DrawAtomInspector’ with type ‘void(void)’
 4340 | static void DrawAtomInspector()
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:6295:13: error: redefinition of ‘DrawNucleusInspector’
 6295 | static void DrawNucleusInspector()
      |             ^~~~~~~~~~~~~~~~~~~~
sdlwin.c:4510:13: note: previous definition of ‘DrawNucleusInspector’ with type ‘void(void)’
 4510 | static void DrawNucleusInspector()
      |             ^~~~~~~~~~~~~~~~~~~~
sdlwin.c:6441:13: error: redefinition of ‘OpenPeriodicTableDialog’
 6441 | static void OpenPeriodicTableDialog()
      |             ^~~~~~~~~~~~~~~~~~~~~~~
sdlwin.c:4656:13: note: previous definition of ‘OpenPeriodicTableDialog’ with type ‘void(void)’
 4656 | static void OpenPeriodicTableDialog()
      |             ^~~~~~~~~~~~~~~~~~~~~~~
sdlwin.c:6492:20: error: redefinition of ‘FindClickedAtom’
 6492 | static Atom __far *FindClickedAtom( int mx, int my )
      |                    ^~~~~~~~~~~~~~~
sdlwin.c:4707:20: note: previous definition of ‘FindClickedAtom’ with type ‘Atom *(int,  int)’ {aka ‘struct _Atom *(int,  int)’}
 4707 | static Atom __far *FindClickedAtom( int mx, int my )
      |                    ^~~~~~~~~~~~~~~
sdlwin.c:6521:13: error: redefinition of ‘FillRectBuffer’
 6521 | static void FillRectBuffer( int x, int y, int w, int h, Pixel col )
      |             ^~~~~~~~~~~~~~
sdlwin.c:4736:13: note: previous definition of ‘FillRectBuffer’ with type ‘void(int,  int,  int,  int,  Pixel)’ {aka ‘void(int,  int,  int,  int,  int)’}
 4736 | static void FillRectBuffer( int x, int y, int w, int h, Pixel col )
      |             ^~~~~~~~~~~~~~
sdlwin.c:6543:13: error: redefinition of ‘DrawBoldText’
 6543 | static void DrawBoldText( int x, int y, const char *text, int col )
      |             ^~~~~~~~~~~~
sdlwin.c:4758:13: note: previous definition of ‘DrawBoldText’ with type ‘void(int,  int,  const char *, int)’
 4758 | static void DrawBoldText( int x, int y, const char *text, int col )
      |             ^~~~~~~~~~~~
sdlwin.c:6551:13: error: redefinition of ‘DrawMoleculeInfoPanel’
 6551 | static void DrawMoleculeInfoPanel(void)
      |             ^~~~~~~~~~~~~~~~~~~~~
sdlwin.c:4766:13: note: previous definition of ‘DrawMoleculeInfoPanel’ with type ‘void(void)’
 4766 | static void DrawMoleculeInfoPanel(void)
      |             ^~~~~~~~~~~~~~~~~~~~~
sdlwin.c:6613:13: error: redefinition of ‘DrawUI’
 6613 | static void DrawUI()
      |             ^~~~~~
sdlwin.c:4828:13: note: previous definition of ‘DrawUI’ with type ‘void(void)’
 4828 | static void DrawUI()
      |             ^~~~~~
sdlwin.c:6687:12: error: redefinition of ‘HandleUIClick’
 6687 | static int HandleUIClick( int mx, int my )
      |            ^~~~~~~~~~~~~
sdlwin.c:4902:12: note: previous definition of ‘HandleUIClick’ with type ‘int(int,  int)’
 4902 | static int HandleUIClick( int mx, int my )
      |            ^~~~~~~~~~~~~
sdlwin.c:6758:1: error: expected identifier or ‘(’ before ‘{’ token
 6758 | {
      | ^
sdlwin.c:6773:13: error: redefinition of ‘ProcessEvent’
 6773 | static void ProcessEvent( event )
      |             ^~~~~~~~~~~~
sdlwin.c:4988:13: note: previous definition of ‘ProcessEvent’ with type ‘void()’
 4988 | static void ProcessEvent( event )
      |             ^~~~~~~~~~~~
sdlwin.c:7037:5: error: redefinition of ‘FetchEvent’
 7037 | int FetchEvent( wait )
      |     ^~~~~~~~~~
sdlwin.c:1682:5: note: previous definition of ‘FetchEvent’ with type ‘int()’
 1682 | int FetchEvent( wait )
      |     ^~~~~~~~~~
sdlwin.c:7080:5: error: redefinition of ‘OpenDisplay’
 7080 | int OpenDisplay( x, y )
      |     ^~~~~~~~~~~
sdlwin.c:1725:5: note: previous definition of ‘OpenDisplay’ with type ‘int()’
 1725 | int OpenDisplay( x, y )
      |     ^~~~~~~~~~~
sdlwin.c:7137:5: error: redefinition of ‘CreateImage’
 7137 | int CreateImage()
      |     ^~~~~~~~~~~
sdlwin.c:1782:5: note: previous definition of ‘CreateImage’ with type ‘int(void)’
 1782 | int CreateImage()
      |     ^~~~~~~~~~~
sdlwin.c:7183:3: error: conflicting types for ‘MenuItem’; have ‘struct <anonymous>’
 7183 | } MenuItem;
      |   ^~~~~~~~
sdlwin.c:5398:3: note: previous declaration of ‘MenuItem’ with type ‘MenuItem’
 5398 | } MenuItem;
      |   ^~~~~~~~
sdlwin.c:7190:3: error: conflicting types for ‘MenuCategory’; have ‘struct <anonymous>’
 7190 | } MenuCategory;
      |   ^~~~~~~~~~~~
sdlwin.c:5405:3: note: previous declaration of ‘MenuCategory’ with type ‘MenuCategory’
 5405 | } MenuCategory;
      |   ^~~~~~~~~~~~
sdlwin.c:7201:12: error: redefinition of ‘NumLangFiles’
 7201 | static int NumLangFiles = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:5416:12: note: previous definition of ‘NumLangFiles’ with type ‘int’
 5416 | static int NumLangFiles = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:7202:12: error: redefinition of ‘CurrentLangIdx’
 7202 | static int CurrentLangIdx = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:5417:12: note: previous definition of ‘CurrentLangIdx’ with type ‘int’
 5417 | static int CurrentLangIdx = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:7203:12: error: redefinition of ‘ShowMolInfo’
 7203 | static int ShowMolInfo = 1;
      |            ^~~~~~~~~~~
sdlwin.c:5418:12: note: previous definition of ‘ShowMolInfo’ with type ‘int’
 5418 | static int ShowMolInfo = 1;
      |            ^~~~~~~~~~~
sdlwin.c:7204:12: error: redefinition of ‘WindowMinimized’
 7204 | static int WindowMinimized = 0;
      |            ^~~~~~~~~~~~~~~
sdlwin.c:5419:12: note: previous definition of ‘WindowMinimized’ with type ‘int’
 5419 | static int WindowMinimized = 0;
      |            ^~~~~~~~~~~~~~~
sdlwin.c:7206:20: error: redefinition of ‘TR’
 7206 | static const char *TR( int idx )
      |                    ^~
sdlwin.c:5421:20: note: previous definition of ‘TR’ with type ‘const char *(int)’
 5421 | static const char *TR( int idx )
      |                    ^~
sdlwin.c:7213:13: error: redefinition of ‘GetLanguagesDir’
 7213 | static void GetLanguagesDir( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~
sdlwin.c:5428:13: note: previous definition of ‘GetLanguagesDir’ with type ‘void(char *, size_t)’ {aka ‘void(char *, long unsigned int)’}
 5428 | static void GetLanguagesDir( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~
sdlwin.c:7226:13: error: redefinition of ‘LoadLanguageFile’
 7226 | static void LoadLanguageFile( const char *filename )
      |             ^~~~~~~~~~~~~~~~
sdlwin.c:5441:13: note: previous definition of ‘LoadLanguageFile’ with type ‘void(const char *)’
 5441 | static void LoadLanguageFile( const char *filename )
      |             ^~~~~~~~~~~~~~~~
sdlwin.c:7260:13: error: redefinition of ‘ScanLanguages’
 7260 | static void ScanLanguages(void)
      |             ^~~~~~~~~~~~~
sdlwin.c:5475:13: note: previous definition of ‘ScanLanguages’ with type ‘void(void)’
 5475 | static void ScanLanguages(void)
      |             ^~~~~~~~~~~~~
sdlwin.c:7307:21: error: conflicting types for ‘Menus’; have ‘MenuCategory[]’
 7307 | static MenuCategory Menus[] = {
      |                     ^~~~~
sdlwin.c:5522:21: note: previous definition of ‘Menus’ with type ‘MenuCategory[7]’
 5522 | static MenuCategory Menus[] = {
      |                     ^~~~~
sdlwin.c:7361:12: error: redefinition of ‘ActiveMenu’
 7361 | static int ActiveMenu = -1;
      |            ^~~~~~~~~~
sdlwin.c:5576:12: note: previous definition of ‘ActiveMenu’ with type ‘int’
 5576 | static int ActiveMenu = -1;
      |            ^~~~~~~~~~
sdlwin.c:7362:12: error: redefinition of ‘ShowConsole’
 7362 | static int ShowConsole = 1;
      |            ^~~~~~~~~~~
sdlwin.c:5577:12: note: previous definition of ‘ShowConsole’ with type ‘int’
 5577 | static int ShowConsole = 1;
      |            ^~~~~~~~~~~
sdlwin.c:7363:12: error: redefinition of ‘AutoRotate’
 7363 | static int AutoRotate = 1;
      |            ^~~~~~~~~~
sdlwin.c:5578:12: note: previous definition of ‘AutoRotate’ with type ‘int’
 5578 | static int AutoRotate = 1;
      |            ^~~~~~~~~~
sdlwin.c:7364:12: error: redefinition of ‘AutoDir’
 7364 | static int AutoDir = 1;
      |            ^~~~~~~
sdlwin.c:5579:12: note: previous definition of ‘AutoDir’ with type ‘int’
 5579 | static int AutoDir = 1;
      |            ^~~~~~~
sdlwin.c:7365:13: error: redefinition of ‘CmdInput’
 7365 | static char CmdInput[256] = "";
      |             ^~~~~~~~
sdlwin.c:5580:13: note: previous definition of ‘CmdInput’ with type ‘char[256]’
 5580 | static char CmdInput[256] = "";
      |             ^~~~~~~~
sdlwin.c:7366:13: error: redefinition of ‘CmdStatus’
 7366 | static char CmdStatus[256] = "Skriv kommando + Enter (Pil opp/ned: historikk, Tab: skjul)";
      |             ^~~~~~~~~
sdlwin.c:5581:13: note: previous definition of ‘CmdStatus’ with type ‘char[256]’
 5581 | static char CmdStatus[256] = "Skriv kommando + Enter (Pil opp/ned: historikk, Tab: skjul)";
      |             ^~~~~~~~~
sdlwin.c:7369:12: error: redefinition of ‘HistCount’
 7369 | static int HistCount = 0;
      |            ^~~~~~~~~
sdlwin.c:5584:12: note: previous definition of ‘HistCount’ with type ‘int’
 5584 | static int HistCount = 0;
      |            ^~~~~~~~~
sdlwin.c:7370:12: error: redefinition of ‘HistPos’
 7370 | static int HistPos = 0;
      |            ^~~~~~~
sdlwin.c:5585:12: note: previous definition of ‘HistPos’ with type ‘int’
 5585 | static int HistPos = 0;
      |            ^~~~~~~
sdlwin.c:7375:13: error: redefinition of ‘AddHistory’
 7375 | static void AddHistory( const char *cmd )
      |             ^~~~~~~~~~
sdlwin.c:5590:13: note: previous definition of ‘AddHistory’ with type ‘void(const char *)’
 5590 | static void AddHistory( const char *cmd )
      |             ^~~~~~~~~~
sdlwin.c:7428:13: error: redefinition of ‘GetHelpScriptPath’
 7428 | static void GetHelpScriptPath( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:5643:13: note: previous definition of ‘GetHelpScriptPath’ with type ‘void(char *, size_t)’ {aka ‘void(char *, long unsigned int)’}
 5643 | static void GetHelpScriptPath( char *out, size_t outSize )
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:7439:13: error: redefinition of ‘OpenPDBDialog’
 7439 | static void OpenPDBDialog()
      |             ^~~~~~~~~~~~~
sdlwin.c:5654:13: note: previous definition of ‘OpenPDBDialog’ with type ‘void(void)’
 5654 | static void OpenPDBDialog()
      |             ^~~~~~~~~~~~~
sdlwin.c:7483:13: error: redefinition of ‘ShowHelpDialog’
 7483 | static void ShowHelpDialog()
      |             ^~~~~~~~~~~~~~
sdlwin.c:5698:13: note: previous definition of ‘ShowHelpDialog’ with type ‘void(void)’
 5698 | static void ShowHelpDialog()
      |             ^~~~~~~~~~~~~~
sdlwin.c:7498:13: error: redefinition of ‘ShowAboutDialog’
 7498 | static void ShowAboutDialog()
      |             ^~~~~~~~~~~~~~~
sdlwin.c:5713:13: note: previous definition of ‘ShowAboutDialog’ with type ‘void(void)’
 5713 | static void ShowAboutDialog()
      |             ^~~~~~~~~~~~~~~
sdlwin.c:7513:20: error: redefinition of ‘LangCmdTokens’
 7513 | static const char *LangCmdTokens[MAX_LANG_FILES] = {
      |                    ^~~~~~~~~~~~~
sdlwin.c:5728:20: note: previous definition of ‘LangCmdTokens’ with type ‘const char *[16]’
 5728 | static const char *LangCmdTokens[MAX_LANG_FILES] = {
      |                    ^~~~~~~~~~~~~
sdlwin.c:7520:13: error: redefinition of ‘RebuildMenuLabels’
 7520 | static void RebuildMenuLabels(void)
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:5735:13: note: previous definition of ‘RebuildMenuLabels’ with type ‘void(void)’
 5735 | static void RebuildMenuLabels(void)
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:7589:13: error: redefinition of ‘RunRasMolCmd’
 7589 | static void RunRasMolCmd( const char *cmd )
      |             ^~~~~~~~~~~~
sdlwin.c:5804:13: note: previous definition of ‘RunRasMolCmd’ with type ‘void(const char *)’
 5804 | static void RunRasMolCmd( const char *cmd )
      |             ^~~~~~~~~~~~
sdlwin.c:7669:12: error: redefinition of ‘AtomViewActive’
 7669 | static int AtomViewActive = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:5884:12: note: previous definition of ‘AtomViewActive’ with type ‘int’
 5884 | static int AtomViewActive = 0;
      |            ^~~~~~~~~~~~~~
sdlwin.c:7670:12: error: redefinition of ‘AtomViewElem’
 7670 | static int AtomViewElem = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:5885:12: note: previous definition of ‘AtomViewElem’ with type ‘int’
 5885 | static int AtomViewElem = 0;
      |            ^~~~~~~~~~~~
sdlwin.c:7671:12: error: redefinition of ‘AtomViewSerNo’
 7671 | static int AtomViewSerNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:5886:12: note: previous definition of ‘AtomViewSerNo’ with type ‘int’
 5886 | static int AtomViewSerNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:7672:13: error: redefinition of ‘AtomViewName’
 7672 | static char AtomViewName[16] = "";
      |             ^~~~~~~~~~~~
sdlwin.c:5887:13: note: previous definition of ‘AtomViewName’ with type ‘char[16]’
 5887 | static char AtomViewName[16] = "";
      |             ^~~~~~~~~~~~
sdlwin.c:7673:13: error: redefinition of ‘AtomViewRes’
 7673 | static char AtomViewRes[16] = "";
      |             ^~~~~~~~~~~
sdlwin.c:5888:13: note: previous definition of ‘AtomViewRes’ with type ‘char[16]’
 5888 | static char AtomViewRes[16] = "";
      |             ^~~~~~~~~~~
sdlwin.c:7674:12: error: redefinition of ‘AtomViewResNo’
 7674 | static int AtomViewResNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:5889:12: note: previous definition of ‘AtomViewResNo’ with type ‘int’
 5889 | static int AtomViewResNo = 0;
      |            ^~~~~~~~~~~~~
sdlwin.c:7675:13: error: redefinition of ‘AtomViewChain’
 7675 | static char AtomViewChain = ' ';
      |             ^~~~~~~~~~~~~
sdlwin.c:5890:13: note: previous definition of ‘AtomViewChain’ with type ‘char’
 5890 | static char AtomViewChain = ' ';
      |             ^~~~~~~~~~~~~
sdlwin.c:7676:15: error: redefinition of ‘AtomViewX’
 7676 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |               ^~~~~~~~~
sdlwin.c:5891:15: note: previous definition of ‘AtomViewX’ with type ‘double’
 5891 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |               ^~~~~~~~~
sdlwin.c:7676:32: error: redefinition of ‘AtomViewY’
 7676 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                ^~~~~~~~~
sdlwin.c:5891:32: note: previous definition of ‘AtomViewY’ with type ‘double’
 5891 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                ^~~~~~~~~
sdlwin.c:7676:49: error: redefinition of ‘AtomViewZ’
 7676 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                                 ^~~~~~~~~
sdlwin.c:5891:49: note: previous definition of ‘AtomViewZ’ with type ‘double’
 5891 | static double AtomViewX = 0.0, AtomViewY = 0.0, AtomViewZ = 0.0;
      |                                                 ^~~~~~~~~
sdlwin.c:7677:15: error: redefinition of ‘AtomPhase’
 7677 | static double AtomPhase = 0.0;
      |               ^~~~~~~~~
sdlwin.c:5892:15: note: previous definition of ‘AtomPhase’ with type ‘double’
 5892 | static double AtomPhase = 0.0;
      |               ^~~~~~~~~
sdlwin.c:7678:15: error: redefinition of ‘AtomZoom’
 7678 | static double AtomZoom = 1.0;
      |               ^~~~~~~~
sdlwin.c:5893:15: note: previous definition of ‘AtomZoom’ with type ‘double’
 5893 | static double AtomZoom = 1.0;
      |               ^~~~~~~~
sdlwin.c:7679:15: error: redefinition of ‘AtomRotX’
 7679 | static double AtomRotX = 0.0;
      |               ^~~~~~~~
sdlwin.c:5894:15: note: previous definition of ‘AtomRotX’ with type ‘double’
 5894 | static double AtomRotX = 0.0;
      |               ^~~~~~~~
sdlwin.c:7680:15: error: redefinition of ‘AtomRotY’
 7680 | static double AtomRotY = 0.0;
      |               ^~~~~~~~
sdlwin.c:5895:15: note: previous definition of ‘AtomRotY’ with type ‘double’
 5895 | static double AtomRotY = 0.0;
      |               ^~~~~~~~
sdlwin.c:7681:12: error: redefinition of ‘NucleusViewActive’
 7681 | static int NucleusViewActive = 0;
      |            ^~~~~~~~~~~~~~~~~
sdlwin.c:5896:12: note: previous definition of ‘NucleusViewActive’ with type ‘int’
 5896 | static int NucleusViewActive = 0;
      |            ^~~~~~~~~~~~~~~~~
sdlwin.c:7682:15: error: redefinition of ‘NucZoom’
 7682 | static double NucZoom = 1.0;
      |               ^~~~~~~
sdlwin.c:5897:15: note: previous definition of ‘NucZoom’ with type ‘double’
 5897 | static double NucZoom = 1.0;
      |               ^~~~~~~
sdlwin.c:7683:15: error: redefinition of ‘NucRotX’
 7683 | static double NucRotX = 0.0;
      |               ^~~~~~~
sdlwin.c:5898:15: note: previous definition of ‘NucRotX’ with type ‘double’
 5898 | static double NucRotX = 0.0;
      |               ^~~~~~~
sdlwin.c:7684:15: error: redefinition of ‘NucRotY’
 7684 | static double NucRotY = 0.0;
      |               ^~~~~~~
sdlwin.c:5899:15: note: previous definition of ‘NucRotY’ with type ‘double’
 5899 | static double NucRotY = 0.0;
      |               ^~~~~~~
sdlwin.c:7685:12: error: redefinition of ‘LastNucCX’
 7685 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |            ^~~~~~~~~
sdlwin.c:5900:12: note: previous definition of ‘LastNucCX’ with type ‘int’
 5900 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |            ^~~~~~~~~
sdlwin.c:7685:27: error: redefinition of ‘LastNucCY’
 7685 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                           ^~~~~~~~~
sdlwin.c:5900:27: note: previous definition of ‘LastNucCY’ with type ‘int’
 5900 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                           ^~~~~~~~~
sdlwin.c:7685:42: error: redefinition of ‘LastNucHitR’
 7685 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                                          ^~~~~~~~~~~
sdlwin.c:5900:42: note: previous definition of ‘LastNucHitR’ with type ‘int’
 5900 | static int LastNucCX = 0, LastNucCY = 0, LastNucHitR = 24;
      |                                          ^~~~~~~~~~~
sdlwin.c:7694:3: error: conflicting types for ‘ElemInfo’; have ‘struct <anonymous>’
 7694 | } ElemInfo;
      |   ^~~~~~~~
sdlwin.c:5909:3: note: previous declaration of ‘ElemInfo’ with type ‘ElemInfo’
 5909 | } ElemInfo;
      |   ^~~~~~~~
sdlwin.c:7696:23: error: conflicting types for ‘ElemTable’; have ‘const ElemInfo[]’
 7696 | static const ElemInfo ElemTable[] = {
      |                       ^~~~~~~~~
sdlwin.c:5911:23: note: previous definition of ‘ElemTable’ with type ‘const ElemInfo[119]’
 5911 | static const ElemInfo ElemTable[] = {
      |                       ^~~~~~~~~
sdlwin.c:7823:3: error: conflicting types for ‘Sphere3D’; have ‘struct <anonymous>’
 7823 | } Sphere3D;
      |   ^~~~~~~~
sdlwin.c:6038:3: note: previous declaration of ‘Sphere3D’ with type ‘Sphere3D’
 6038 | } Sphere3D;
      |   ^~~~~~~~
sdlwin.c:7825:13: error: redefinition of ‘PutPixelSafe’
 7825 | static void PutPixelSafe( int x, int y, Pixel col )
      |             ^~~~~~~~~~~~
sdlwin.c:6040:13: note: previous definition of ‘PutPixelSafe’ with type ‘void(int,  int,  Pixel)’ {aka ‘void(int,  int,  int)’}
 6040 | static void PutPixelSafe( int x, int y, Pixel col )
      |             ^~~~~~~~~~~~
sdlwin.c:7831:13: error: redefinition of ‘DrawSphere3D’
 7831 | static void DrawSphere3D( int cx, int cy, int r, Pixel baseCol )
      |             ^~~~~~~~~~~~
sdlwin.c:6046:13: note: previous definition of ‘DrawSphere3D’ with type ‘void(int,  int,  int,  Pixel)’ {aka ‘void(int,  int,  int,  int)’}
 6046 | static void DrawSphere3D( int cx, int cy, int r, Pixel baseCol )
      |             ^~~~~~~~~~~~
sdlwin.c:7869:13: error: redefinition of ‘Rotate3D’
 7869 | static void Rotate3D( double x, double y, double z,
      |             ^~~~~~~~
sdlwin.c:6084:13: note: previous definition of ‘Rotate3D’ with type ‘void(double,  double,  double,  double,  double,  double,  double *, double *, double *)’
 6084 | static void Rotate3D( double x, double y, double z,
      |             ^~~~~~~~
sdlwin.c:7884:12: error: redefinition of ‘ComputeShells’
 7884 | static int ComputeShells( int z, int shells[8] )
      |            ^~~~~~~~~~~~~
sdlwin.c:6099:12: note: previous definition of ‘ComputeShells’ with type ‘int(int,  int *)’
 6099 | static int ComputeShells( int z, int shells[8] )
      |            ^~~~~~~~~~~~~
sdlwin.c:7899:12: error: redefinition of ‘CmpSphereZ’
 7899 | static int CmpSphereZ( const void *a, const void *b )
      |            ^~~~~~~~~~
sdlwin.c:6114:12: note: previous definition of ‘CmpSphereZ’ with type ‘int(const void *, const void *)’
 6114 | static int CmpSphereZ( const void *a, const void *b )
      |            ^~~~~~~~~~
sdlwin.c:7910:13: error: redefinition of ‘DrawAtomInspector’
 7910 | static void DrawAtomInspector()
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:6125:13: note: previous definition of ‘DrawAtomInspector’ with type ‘void(void)’
 6125 | static void DrawAtomInspector()
      |             ^~~~~~~~~~~~~~~~~
sdlwin.c:8080:13: error: redefinition of ‘DrawNucleusInspector’
 8080 | static void DrawNucleusInspector()
      |             ^~~~~~~~~~~~~~~~~~~~
sdlwin.c:6295:13: note: previous definition of ‘DrawNucleusInspector’ with type ‘void(void)’
 6295 | static void DrawNucleusInspector()
      |             ^~~~~~~~~~~~~~~~~~~~
sdlwin.c:8226:13: error: redefinition of ‘OpenPeriodicTableDialog’
 8226 | static void OpenPeriodicTableDialog()
      |             ^~~~~~~~~~~~~~~~~~~~~~~
sdlwin.c:6441:13: note: previous definition of ‘OpenPeriodicTableDialog’ with type ‘void(void)’
 6441 | static void OpenPeriodicTableDialog()
      |             ^~~~~~~~~~~~~~~~~~~~~~~
sdlwin.c:8277:20: error: redefinition of ‘FindClickedAtom’
 8277 | static Atom __far *FindClickedAtom( int mx, int my )
      |                    ^~~~~~~~~~~~~~~
sdlwin.c:6492:20: note: previous definition of ‘FindClickedAtom’ with type ‘Atom *(int,  int)’ {aka ‘struct _Atom *(int,  int)’}
 6492 | static Atom __far *FindClickedAtom( int mx, int my )
      |                    ^~~~~~~~~~~~~~~
sdlwin.c:8306:13: error: redefinition of ‘FillRectBuffer’
 8306 | static void FillRectBuffer( int x, int y, int w, int h, Pixel col )
      |             ^~~~~~~~~~~~~~
sdlwin.c:6521:13: note: previous definition of ‘FillRectBuffer’ with type ‘void(int,  int,  int,  int,  Pixel)’ {aka ‘void(int,  int,  int,  int,  int)’}
 6521 | static void FillRectBuffer( int x, int y, int w, int h, Pixel col )
      |             ^~~~~~~~~~~~~~
sdlwin.c:8328:13: error: redefinition of ‘DrawBoldText’
 8328 | static void DrawBoldText( int x, int y, const char *text, int col )
      |             ^~~~~~~~~~~~
sdlwin.c:6543:13: note: previous definition of ‘DrawBoldText’ with type ‘void(int,  int,  const char *, int)’
 6543 | static void DrawBoldText( int x, int y, const char *text, int col )
      |             ^~~~~~~~~~~~
sdlwin.c:8336:13: error: redefinition of ‘DrawMoleculeInfoPanel’
 8336 | static void DrawMoleculeInfoPanel(void)
      |             ^~~~~~~~~~~~~~~~~~~~~
sdlwin.c:6551:13: note: previous definition of ‘DrawMoleculeInfoPanel’ with type ‘void(void)’
 6551 | static void DrawMoleculeInfoPanel(void)
      |             ^~~~~~~~~~~~~~~~~~~~~
sdlwin.c:8398:13: error: redefinition of ‘DrawUI’
 8398 | static void DrawUI()
      |             ^~~~~~
sdlwin.c:6613:13: note: previous definition of ‘DrawUI’ with type ‘void(void)’
 6613 | static void DrawUI()
      |             ^~~~~~
sdlwin.c:8472:12: error: redefinition of ‘HandleUIClick’
 8472 | static int HandleUIClick( int mx, int my )
      |            ^~~~~~~~~~~~~
sdlwin.c:6687:12: note: previous definition of ‘HandleUIClick’ with type ‘int(int,  int)’
 6687 | static int HandleUIClick( int mx, int my )
      |            ^~~~~~~~~~~~~
sdlwin.c:8543:1: error: expected identifier or ‘(’ before ‘{’ token
 8543 | {
      | ^
sdlwin.c:8558:13: error: redefinition of ‘ProcessEvent’
 8558 | static void ProcessEvent( event )
      |             ^~~~~~~~~~~~
sdlwin.c:6773:13: note: previous definition of ‘ProcessEvent’ with type ‘void()’
 6773 | static void ProcessEvent( event )
      |             ^~~~~~~~~~~~
sdlwin.c:8822:5: error: redefinition of ‘FetchEvent’
 8822 | int FetchEvent( wait )
      |     ^~~~~~~~~~
sdlwin.c:1682:5: note: previous definition of ‘FetchEvent’ with type ‘int()’
 1682 | int FetchEvent( wait )
      |     ^~~~~~~~~~
sdlwin.c:8865:5: error: redefinition of ‘OpenDisplay’
 8865 | int OpenDisplay( x, y )
      |     ^~~~~~~~~~~
sdlwin.c:1725:5: note: previous definition of ‘OpenDisplay’ with type ‘int()’
 1725 | int OpenDisplay( x, y )
      |     ^~~~~~~~~~~
sdlwin.c:8922:5: error: redefinition of ‘CreateImage’
 8922 | int CreateImage()
      |     ^~~~~~~~~~~
sdlwin.c:1782:5: note: previous definition of ‘CreateImage’ with type ‘int(void)’
 1782 | int CreateImage()
      |     ^~~~~~~~~~~
sdlwin.c: In function ‘CloseDisplay’:
sdlwin.c:9087:5: error: expected declaration or statement at end of input
 9087 |     if( Texture ) { SDL_DestroyTexture(Texture); Texture = NULL; }
      |     ^~
make: *** [Makefile:61: sdlwin.o] Error 1
[user@mypc rasmol26b2]$ 

