#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <dirent.h>
#include "sdl_gui.h"

char LangStr[MAX_LANG_STRINGS][128];
char LangFileNames[MAX_LANG_FILES][64];
char LangDisplayNames[MAX_LANG_FILES][64];
int NumLangFiles = 0;
int CurrentLangIdx = 0;

static const char *LangCmdTokens[MAX_LANG_FILES] = {
    "__LANG_0__", "__LANG_1__", "__LANG_2__", "__LANG_3__",
    "__LANG_4__", "__LANG_5__", "__LANG_6__", "__LANG_7__",
    "__LANG_8__", "__LANG_9__", "__LANG_10__", "__LANG_11__",
    "__LANG_12__", "__LANG_13__", "__LANG_14__", "__LANG_15__"
};

MenuCategory Menus[NUM_MENUS] = {
    { "File", 8, 68, 7, {
        { "Open PDB...",     "__OPEN_PDB__" },
        { "Fetch PDB ID...", "__FETCH_PDB__" },
        { "Fetch PubChem...", "__FETCH_PUBCHEM__" },
        { "Close Molecule",  "zap" },
        { "Save PNG...",     "__SAVE_PNG__" },
        { "Export 3D (.OBJ/.STL)...", "__EXPORT_3D__" },
        { "Exit",            "exit" }
    }},
    { "Display", 80, 82, 11, {
        { "Wireframe",  "__DISP_WIRE__" },
        { "Atoms Only", "__DISP_ATOMS__" },
        { "Backbone",   "__DISP_BACKBONE__" },
        { "Sticks",     "__DISP_STICKS__" },
        { "Spacefill",  "__DISP_SPACE__" },
        { "Ribbons",    "__DISP_RIBBONS__" },
        { "Cartoons",   "__DISP_CARTOONS__" },
        { "H-Bonds & Interactions", "__TOGGLE_HBONDS__" },
        { "Binding Pocket (5 A)", "__TOGGLE_POCKET__" },
        { "OpenGL 3.3 GPU Mode", "__TOGGLE_GL33__" },
        { "Reset Display", "__RESET_DISPLAY__" }
    }},
    { "Colours", 166, 82, 7, {
        { "CPK",         "color cpk" },
        { "Structure",   "color structure" },
        { "Chain",       "color chain" },
        { "Group",       "color group" },
        { "Temperature", "color temperature" },
        { "Shapely",     "color shapely" },
        { "Functional Groups & Chiral", "__TOGGLE_FUNCGROUPS__" }
    }},
    { "Options", 252, 82, 12, {
        { "Periodic Table...", "__PERIODIC_TABLE__" },
        { "Molecule Info",     "__TOGGLE_MOLINFO__" },
        { "Smart Molecule Detective...", "__SMART_DETECT__" },
        { "Anaglyph 3D",       "__TOGGLE_ANAGLYPH__" },
        { "Reset View",        "reset" },
        { "Auto Rotate",       "__TOGGLE_ROT__" },
        { "Spin Right",        "__ROT_RIGHT__" },
        { "Spin Left",         "__ROT_LEFT__" },
        { "Slab On/Off",       "slab" },
        { "Specular",          "set specular on" },
        { "Shadows",           "set shadows on" },
        { "Stereo",            "stereo" }
    }},
    { "3D Simulation", 338, 110, 16, {
        { "Reaction 3D...",    "__REACTION_3D__" },
        { "Predict 3D...",     "__PREDICT_3D__" },
        { "Enzyme 3D...",      "__ENZYME_3D__" },
        { "Orbitals 3D...",    "__ORBITALS_3D__" },
        { "VSEPR Geometry 3D...", "__VSEPR_3D__" },
        { "Electrochem 3D...", "__ELECTRO_3D__" },
        { "Crystal 3D...",     "__CRYSTAL_3D__" },
        { "Titration 3D...",   "__TITRATION_3D__" },
        { "IR Spectrum 3D...", "__IRSPEC_3D__" },
        { "NMR 3D (1H/13C)...", "__NMR_3D__" },
        { "Mass Spec 3D...",    "__MS_3D__" },
        { "Conformation 3D...", "__CONFORM_3D__" },
        { "Phase Diagram 3D...", "__PHASE_3D__" },
        { "Radioactive 3D...",   "__DECAY_3D__" },
        { "Lab Quiz...",         "__LAB_QUIZ__" },
        { "Export Report...",    "__EXPORT_REPORT__" }
    }},
    { "Console", 452, 82, 2, {
        { "Toggle Bar",  "__TOGGLE_CMD__" },
        { "Clear Text",  "__CLEAR_CMD__" }
    }},
    { "Language", 538, 82, 2, {
        { "Norsk",   "__LANG_0__" },
        { "English", "__LANG_1__" }
    }},
    { "Help", 624, 68, 2, {
        { "Help",  "__SHOW_HELP__" },
        { "About", "__SHOW_ABOUT__" }
    }}
};

const char *TR( int idx )
{
    if( idx >= 0 && idx < MAX_LANG_STRINGS && LangStr[idx][0] != '\0' )
        return LangStr[idx];
    return "?";
}

static void GetLanguagesDir( char *out, size_t outSize )
{
    char *base = SDL_GetBasePath();
    if( base )
    {   snprintf( out, outSize, "%sLanguages", base );
        SDL_free( base );
    } else
    {   snprintf( out, outSize, "Languages" );
    }
}

void RebuildMenuLabels(void)
{
    int i, curX = 6;
    Menus[0].title = TR(1);
    Menus[0].items[0].label = TR(2);
    Menus[0].items[1].label = TR(94);
    Menus[0].items[3].label = TR(3);
    Menus[0].items[4].label = TR(4);
    Menus[0].items[5].label = "Eksporter 3D (.OBJ/.STL)...";
    Menus[0].items[6].label = TR(5);

    Menus[1].title = TR(6);
    Menus[1].items[0].label = TR(7);
    Menus[1].items[1].label = TR(8);
    Menus[1].items[2].label = TR(9);
    Menus[1].items[3].label = TR(10);
    Menus[1].items[4].label = TR(11);
    Menus[1].items[5].label = TR(12);
    Menus[1].items[6].label = TR(13);
    Menus[1].items[7].label = TR(134);
    Menus[1].items[8].label = "Bindingslomme (5 A)";
    Menus[1].items[9].label = TR(320);
    Menus[1].items[10].label = "Tilbakestill visning";

    Menus[2].title = TR(14);
    Menus[2].items[0].label = TR(15);
    Menus[2].items[1].label = TR(16);
    Menus[2].items[2].label = TR(17);
    Menus[2].items[3].label = TR(18);
    Menus[2].items[4].label = TR(19);
    Menus[2].items[5].label = TR(20);
    Menus[2].items[6].label = TR(152);

    Menus[3].title = TR(21);
    Menus[3].items[0].label = TR(22);
    Menus[3].items[1].label = TR(23);
    Menus[3].items[2].label = "Smart Molekyl-detektiv...";
    Menus[3].items[3].label = TR(91);
    Menus[3].items[4].label = TR(24);
    Menus[3].items[5].label = TR(25);
    Menus[3].items[6].label = TR(26);
    Menus[3].items[7].label = TR(27);
    Menus[3].items[8].label = TR(28);
    Menus[3].items[9].label = TR(29);
    Menus[3].items[10].label = TR(30);
    Menus[3].items[11].label = TR(31);

    Menus[4].title = TR(227);
    Menus[4].items[0].label = TR(103);
    Menus[4].items[1].label = TR(183);
    Menus[4].items[2].label = TR(116);
    Menus[4].items[3].label = TR(141);
    Menus[4].items[4].label = "VSEPR Geometri 3D...";
    Menus[4].items[5].label = TR(162);
    Menus[4].items[6].label = TR(173);
    Menus[4].items[7].label = TR(216);
    Menus[4].items[8].label = TR(228);
    Menus[4].items[9].label = TR(250);
    Menus[4].items[10].label = TR(262);
    Menus[4].items[11].label = TR(273);
    Menus[4].items[12].label = TR(285);
    Menus[4].items[13].label = TR(298);
    Menus[4].items[14].label = TR(309);
    Menus[4].items[14].label = TR(310);
    Menus[4].items[15].label = TR(311);

    Menus[5].title = TR(32);
    Menus[5].items[0].label = TR(33);
    Menus[5].items[1].label = TR(34);

    Menus[6].title = TR(38);
    Menus[6].count = (NumLangFiles > 0) ? NumLangFiles : 1;
    for( i = 0; i < Menus[6].count && i < 24; i++ )
    {   Menus[6].items[i].label = LangDisplayNames[i];
        Menus[6].items[i].cmd   = LangCmdTokens[i];
    }

    Menus[7].title = TR(35);
    Menus[7].items[0].label = TR(36);
    Menus[7].items[1].label = TR(37);

    for( i = 0; i < NUM_MENUS; i++ )
    {   int tlen = (int)strlen( Menus[i].title );
        int w = tlen * 10 + 18;
        if( w < 54 ) w = 54;
        Menus[i].x = curX;
        Menus[i].w = w;
        curX += w + 4;
    }

    strncpy( CmdStatus, TR(48), sizeof(CmdStatus) - 1 );
}

void LoadLanguageFile( const char *filename )
{
    char dir[512], fullpath[600], line[256];
    FILE *fp;

    GetLanguagesDir( dir, sizeof(dir) );
    snprintf( fullpath, sizeof(fullpath), "%s/%s", dir, filename );
    fp = fopen( fullpath, "r" );
    if( !fp )
    {   snprintf( fullpath, sizeof(fullpath), "Languages/%s", filename );
        fp = fopen( fullpath, "r" );
    }
    if( !fp ) return;

    while( fgets(line, sizeof(line), fp) )
    {   char *eq;
        int idx;
        size_t len = strlen(line);
        while( len > 0 && (line[len-1] == '\n' || line[len-1] == '\r') )
            line[--len] = '\0';
        if( line[0] == '#' || line[0] == '\0' ) continue;
        eq = strchr( line, '=' );
        if( !eq ) continue;
        *eq = '\0';
        idx = atoi( line );
        if( idx >= 0 && idx < MAX_LANG_STRINGS )
        {   strncpy( LangStr[idx], eq + 1, 127 );
            LangStr[idx][127] = '\0';
        }
    }
    fclose( fp );
    RebuildMenuLabels();
}

void ScanLanguages(void)
{
    char dir[512];
    DIR *d;
    struct dirent *ent;

    NumLangFiles = 0;
    GetLanguagesDir( dir, sizeof(dir) );
    d = opendir( dir );
    if( !d ) d = opendir( "Languages" );
    if( !d ) return;

    while( (ent = readdir(d)) != NULL && NumLangFiles < MAX_LANG_FILES )
    {   size_t nlen = strlen( ent->d_name );
        if( nlen > 5 && !strcmp(ent->d_name + nlen - 5, ".lang") )
        {   char path[600], line[128];
            FILE *fp;
            snprintf( LangFileNames[NumLangFiles], 64, "%s", ent->d_name );
            LangFileNames[NumLangFiles][63] = '\0';
            snprintf( LangDisplayNames[NumLangFiles], 64, "%s", ent->d_name );
            LangDisplayNames[NumLangFiles][nlen - 5] = '\0';

            snprintf( path, sizeof(path), "%s/%s", dir, ent->d_name );
            fp = fopen( path, "r" );
            if( fp )
            {   while( fgets(line, sizeof(line), fp) )
                {   if( !strncmp(line, "0=", 2) )
                    {   size_t l = strlen(line + 2);
                        while( l > 0 && (line[2+l-1] == '\n' || line[2+l-1] == '\r') )
                            line[2 + (--l)] = '\0';
                        snprintf( LangDisplayNames[NumLangFiles], 64, "%s", line + 2 );
                        LangDisplayNames[NumLangFiles][63] = '\0';
                        break;
                    }
                }
                fclose( fp );
            }
            if( !strcmp(ent->d_name, "norsk.lang") )
                CurrentLangIdx = NumLangFiles;
            NumLangFiles++;
        }
    }
    closedir( d );
    if( NumLangFiles > 0 )
        LoadLanguageFile( LangFileNames[CurrentLangIdx] );
}
