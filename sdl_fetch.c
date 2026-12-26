#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "sdl_gui.h"

void FetchAndLoadPDB(void)
{
    FILE *fp = NULL;
    char scriptPath[600];
    char path[512] = "";
    char loadCmd[540];
    char line[512];
    char pyCmd[800];
    const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";

    GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
    snprintf( pyCmd, sizeof(pyCmd), "python \"%s\" --fetch-pdb --lang \"%s\"", scriptPath, lf );
#else
    snprintf( pyCmd, sizeof(pyCmd), "python3 \"%s\" --fetch-pdb --lang \"%s\"", scriptPath, lf );
#endif

    fp = popen( pyCmd, "r" );
    if( fp )
    {   while( fgets(line, sizeof(line), fp) )
        {   size_t len = strlen(line);
            while( len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' || line[len - 1] == ' ') )
                line[--len] = '\0';
            if( len > 4 && strstr(line, ".cif") )
            {   strncpy( path, line, sizeof(path) - 1 );
                path[sizeof(path) - 1] = '\0';
            }
        }
        pclose( fp );
    }

    if( GuiWindow )
        SDL_RaiseWindow( GuiWindow );

    if( path[0] != '\0' )
    {   strncpy( CurLine, "zap", MAXLINELEN - 1 );
        CurLine[MAXLINELEN - 1] = '\0';
        ExecuteCommand();

        snprintf( loadCmd, sizeof(loadCmd), "load cif \"%s\"", path );
        strncpy( CurLine, loadCmd, MAXLINELEN - 1 );
        CurLine[MAXLINELEN - 1] = '\0';
        ExecuteCommand();

        snprintf( CmdStatus, sizeof(CmdStatus), "OK: %s", path );
        ReDrawFlag |= RFTransX;
        TransferImage();
    }
}
