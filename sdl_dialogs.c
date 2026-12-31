int NativeDialogActive = 0;
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <dirent.h>
#include "rasmol.h"
#include "sdl_gui.h"

#undef SetSize
#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#endif

static int MeasureDialogStr( const char *str, int fontSz )
{
    int len = str ? (int)strlen(str) : 0;
    return len * (fontSz + 2);
}

int RunNativeChoiceDialog( const char *title, const char *subtitle,
                           const char **optLabels, const char **optValues, int numOpts,
                           const char *inputPrompt, const char *okLabel,
                           char *outBuf, size_t outSize )
{
    int selected = 0;
    char textBuf[256] = "";
    int textLen = 0;
    int done = 0, accepted = 0;
    SDL_Event ev;

    if( !outBuf || outSize == 0 ) return 0;
    outBuf[0] = '\0';

    NativeDialogActive = 1;
    SDL_StartTextInput();

    while( !done )
    {   int maxChars = title ? (int)strlen(title) : 20;
        if( GuiWindow )
        {   int ww = 0, wh = 0;
            SDL_GetWindowSize( GuiWindow, &ww, &wh );
            if( ww >= 320 && wh >= 240 && (ww != XRange || wh != YRange) )
            {   XRange = ww;
                YRange = wh;
            }
        }
        int k, optFont = 10;
        if( subtitle && (int)strlen(subtitle) > maxChars ) maxChars = (int)strlen(subtitle);
        if( inputPrompt && (int)strlen(inputPrompt) > maxChars ) maxChars = (int)strlen(inputPrompt);
        for( k = 0; k < numOpts; k++ )
            if( optLabels[k] && (int)strlen(optLabels[k]) > maxChars )
                maxChars = (int)strlen(optLabels[k]);

        int reqW = maxChars * 12 + 96;
        if( reqW < 560 ) reqW = 560;
        int boxW = (reqW > XRange - 24) ? (XRange - 24) : reqW;
        if( MeasureDialogStr("A", 10) * maxChars > boxW - 64 )
            optFont = 8;

        int hasInput = (inputPrompt && inputPrompt[0] != '\0');
        int boxH = 128 + numOpts * 34 + (hasInput ? 62 : 0);
        int bx = (XRange - boxW) / 2;
        int by = (YRange - boxH) / 2;
        int curY = by + 58;

        if( bx < 12 ) bx = 12;
        if( by < MENU_H + 8 ) by = MENU_H + 8;

        FillRectBuffer( 0, MENU_H, XRange, YRange - MENU_H, 0x00070D19 );
        FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
        FillRectBuffer( bx, by, boxW, 3, 0x000EA5E9 );
        FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
        FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
        FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

        SetFontSize( (MeasureDialogStr(title, 11) > boxW - 40) ? 9 : 11 );
        DrawBoldText( bx + 18, by + 22, title ? title : "RasMol 2026", 4 );

        if( subtitle && subtitle[0] )
        {   SetFontSize( (MeasureDialogStr(subtitle, 9) > boxW - 40) ? 8 : 9 );
            DrawBoldText( bx + 18, by + 42, subtitle, 4 );
        }

        SetFontSize( optFont );
        for( k = 0; k < numOpts; k++ )
        {   int ry = curY + k * 34;
            int isSel = (k == selected && textLen == 0);
            FillRectBuffer( bx + 18, ry, boxW - 36, 28, isSel ? 0x001E3A8A : 0x001E293B );
            if( isSel )
                FillRectBuffer( bx + 18, ry, 4, 28, 0x0038BDF8 );
            DrawBoldText( bx + 28, ry + 18, optLabels[k], 4 );
        }
        curY += numOpts * 34 + 6;

        if( hasInput )
        {   char dispTxt[280];
            SetFontSize( 9 );
            DrawBoldText( bx + 18, curY + 10, inputPrompt, 4 );
            FillRectBuffer( bx + 18, curY + 18, boxW - 36, 28, 0x00020617 );
            FillRectBuffer( bx + 18, curY + 18, boxW - 36, 1, 0x0038BDF8 );
            FillRectBuffer( bx + 18, curY + 45, boxW - 36, 1, 0x0038BDF8 );
            snprintf( dispTxt, sizeof(dispTxt), "%s_", textBuf );
            SetFontSize( 10 );
            DrawBoldText( bx + 26, curY + 36, dispTxt, 4 );
            curY += 56;
        }

        {   int btnY = by + boxH - 42;
            int cancelW = 120;
            int okW = boxW - 48 - cancelW;
            FillRectBuffer( bx + 18, btnY, okW, 30, 0x00059669 );
            SetFontSize( 10 );
            DrawBoldText( bx + 29, btnY + 20, okLabel ? okLabel : "Start / OK", 4 );

            FillRectBuffer( bx + 18 + okW + 12, btnY, cancelW, 30, 0x00334155 );
            SetFontSize( 9 );
            DrawBoldText( bx + 18 + okW + 25, btnY + 19, "Cancel [Esc]", 4 );
        }

        TransferImage();

        if( !SDL_WaitEventTimeout(&ev, 40) )
            continue;

        if( ev.type == SDL_QUIT )
        {   done = 1;
            accepted = 0;
        } else if( ev.type == SDL_KEYDOWN )
        {   SDL_Keycode sym = ev.key.keysym.sym;
            if( sym == SDLK_ESCAPE )
            {   done = 1;
                accepted = 0;
            } else if( sym == SDLK_RETURN || sym == SDLK_KP_ENTER )
            {   done = 1;
                accepted = 1;
            } else if( sym == SDLK_DOWN && numOpts > 0 )
            {   selected = (selected + 1) % numOpts;
            } else if( sym == SDLK_UP && numOpts > 0 )
            {   selected = (selected > 0) ? (selected - 1) : (numOpts - 1);
            } else if( sym == SDLK_BACKSPACE && textLen > 0 )
            {   textBuf[--textLen] = '\0';
            }
        } else if( ev.type == SDL_TEXTINPUT && hasInput )
        {   const char *t = ev.text.text;
            while( *t && textLen < (int)sizeof(textBuf) - 2 )
            {   if( (unsigned char)*t >= 32 )
                    textBuf[textLen++] = *t;
                t++;
            }
            textBuf[textLen] = '\0';
        } else if( ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT )
        {   int mx = ev.button.x, my = ev.button.y;
            int listTop = by + 58;
            int btnY = by + boxH - 42;
            int cancelW = 120;
            int okW = boxW - 48 - cancelW;

            if( my >= listTop && my < listTop + numOpts * 34 )
            {   int clicked = (my - listTop) / 34;
                if( ev.button.clicks >= 2 || clicked == selected )
                {   selected = clicked;
                    textLen = 0;
                    textBuf[0] = '\0';
                    done = 1;
                    accepted = 1;
                } else
                {   selected = clicked;
                    textLen = 0;
                    textBuf[0] = '\0';
                }
            } else if( my >= btnY && my <= btnY + 30 )
            {   if( mx >= bx + 18 && mx <= bx + 18 + okW )
                {   done = 1;
                    accepted = 1;
                } else if( mx >= bx + 18 + okW + 12 )
                {   done = 1;
                    accepted = 0;
                }
            }
        }
    }

    SDL_StopTextInput();
    NativeDialogActive = 0;
    FillRectBuffer( 0, MENU_H, XRange, YRange - MENU_H, 0x00070D19 );
    ReDrawFlag |= RFRefresh | RFColour;

    if( accepted )
    {   if( textLen > 0 )
            strncpy( outBuf, textBuf, outSize - 1 );
        else if( numOpts > 0 && optValues && optValues[selected] )
            strncpy( outBuf, optValues[selected], outSize - 1 );
        outBuf[outSize - 1] = '\0';
        return (outBuf[0] != '\0');
    }
    return 0;
}

void OpenNativeHelpDialog(void)
{
    char hlpPath[600];
    const char *base = SDL_GetBasePath();
    FILE *fp;
    static char lines[600][112];
    int numLines = 0, scroll = 0, done = 0;
    SDL_Event ev;

    if( base && *base )
        snprintf( hlpPath, sizeof(hlpPath), "%srasmol.hlp", base );
    else
        snprintf( hlpPath, sizeof(hlpPath), "rasmol.hlp" );

    fp = fopen( hlpPath, "r" );
    if( fp )
    {   char raw[256];
        while( fgets(raw, sizeof(raw), fp) && numLines < 600 )
        {   size_t l = strlen(raw);
            while( l > 0 && (raw[l-1] == '\n' || raw[l-1] == '\r') ) raw[--l] = '\0';
            if( raw[0] == '?' ) continue;
            snprintf( lines[numLines], sizeof(lines[numLines]), "%s", raw );
            numLines++;
        }
        fclose( fp );
    }
    if( numLines == 0 )
    {   strcpy( lines[0], "RasMol 2026 - Interactive 3D Molecular & Chemistry Suite" );
        strcpy( lines[1], "Type 'help' in the console for all chemistry commands." );
        numLines = 2;
    }

    NativeDialogActive = 1;
    while( !done )
    {   int boxW = (XRange - 36 < 860) ? (XRange - 36) : 860;
        int boxH = YRange - MENU_H - (ShowConsole ? CMD_H : 0) - 28;
        int bx = (XRange - boxW) / 2;
        int by = MENU_H + 14;
        int visRows = (boxH - 68) / 16;
        int r;

        if( visRows < 5 ) visRows = 5;
        if( scroll > numLines - visRows ) scroll = numLines - visRows;
        if( scroll < 0 ) scroll = 0;

        FillRectBuffer( 0, MENU_H, XRange, YRange - MENU_H, 0x00070D19 );
        FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
        FillRectBuffer( bx, by, boxW, 3, 0x0038BDF8 );
        FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
        FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
        FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

        SetFontSize( 11 );
        DrawBoldText( bx + 16, by + 22, "RasMol 2026 Reference Manual (rasmol.hlp)", 4 );

        SetFontSize( 9 );
        for( r = 0; r < visRows && (scroll + r) < numLines; r++ )
            DrawBoldText( bx + 16, by + 46 + r * 16, lines[scroll + r], 4 );

        DrawBoldText( bx + 16, by + boxH - 12, "[Up/Down / Mouse Wheel] Scroll   [Esc] Close Manual", 4 );

        TransferImage();

        if( !SDL_WaitEventTimeout(&ev, 50) ) continue;
        if( ev.type == SDL_QUIT || (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) )
            done = 1;
        else if( ev.type == SDL_KEYDOWN )
        {   if( ev.key.keysym.sym == SDLK_DOWN ) scroll += 3;
            else if( ev.key.keysym.sym == SDLK_UP ) scroll -= 3;
            else if( ev.key.keysym.sym == SDLK_PAGEDOWN ) scroll += visRows;
            else if( ev.key.keysym.sym == SDLK_PAGEUP ) scroll -= visRows;
        } else if( ev.type == SDL_MOUSEWHEEL )
        {   scroll -= ev.wheel.y * 3;
        }
    }
    NativeDialogActive = 0;
}

int RunNativeFileDialog( int isSave, const char *title, char *outPath, size_t outSize )
{
    if( !outPath || outSize == 0 ) return 0;
    outPath[0] = '\0';

#ifdef _WIN32
    {   OPENFILENAMEA ofn;
        char fileBuf[512] = "";
        ZeroMemory( &ofn, sizeof(ofn) );
        ofn.lStructSize = sizeof(ofn);
        ofn.lpstrFile = fileBuf;
        ofn.nMaxFile = sizeof(fileBuf);
        ofn.lpstrFilter = isSave ? "PNG Image (*.png)\0*.png\0All Files\0*.*\0"
                                 : "Molecule Files (*.pdb;*.cif)\0*.pdb;*.cif;*.ent\0All Files\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.lpstrTitle = title;
        ofn.Flags = OFN_PATHMUSTEXIST | (isSave ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST) | OFN_NOCHANGEDIR;
        if( isSave )
        {   ofn.lpstrDefExt = "png";
            if( GetSaveFileNameA(&ofn) )
            {   strncpy( outPath, fileBuf, outSize - 1 );
                outPath[outSize - 1] = '\0';
                return 1;
            }
        } else
        {   if( GetOpenFileNameA(&ofn) )
            {   strncpy( outPath, fileBuf, outSize - 1 );
                outPath[outSize - 1] = '\0';
                return 1;
            }
        }
        return 0;
    }
#else
    {   if( isSave )
        {   const char *home = getenv("HOME");
            char pBilder[256], pCurrent[256], pReports[256], pDesk[256];
            char stamp[48];
            const char *sLabels[4];
            const char *sVals[4];
            int nLocs = 0;
            time_t now = time(NULL);
            struct tm *tm_i = localtime(&now);

            strftime( stamp, sizeof(stamp), "rasmol_%Y%m%d_%H%M%S.png", tm_i );

            if( home && *home )
            {   snprintf( pBilder, sizeof(pBilder), "%s/Bilder/rasmol/%s", home, stamp );
                sLabels[nLocs] = "Pictures (Bilder/rasmol): ~/Bilder/rasmol/rasmol_...png";
                sVals[nLocs++] = pBilder;

                snprintf( pDesk, sizeof(pDesk), "%s/Desktop/%s", home, stamp );
                sLabels[nLocs] = "Desktop: ~/Desktop/rasmol_...png";
                sVals[nLocs++] = pDesk;
            }

            snprintf( pReports, sizeof(pReports), "Reports/%s", stamp );
            sLabels[nLocs] = "Reports Folder: ./Reports/rasmol_...png";
            sVals[nLocs++] = pReports;

            snprintf( pCurrent, sizeof(pCurrent), "%s", stamp );
            sLabels[nLocs] = "Current Folder: ./rasmol_...png";
            sVals[nLocs++] = pCurrent;

            return RunNativeChoiceDialog( title, "Choose destination folder or enter custom folder/filename.png:",
                                          sLabels, sVals, nLocs,
                                          "Custom path (e.g. Reports/my_molecule.png):",
                                          "Save PNG", outPath, outSize );
        }

        {   const char *labels[32];
            char paths[32][280];
            int count = 0, dIdx;
            const char *dirs[2] = { ".", "Molecules" };
            for( dIdx = 0; dIdx < 2 && count < 32; dIdx++ )
            {   DIR *d = opendir( dirs[dIdx] );
                struct dirent *ent;
                if( !d ) continue;
                while( (ent = readdir(d)) != NULL && count < 32 )
                {   const char *dot = strrchr( ent->d_name, '.' );
                    if( dot && (!strcasecmp(dot, ".pdb") || !strcasecmp(dot, ".cif") || !strcasecmp(dot, ".ent")) )
                    {   if( dIdx == 0 ) snprintf( paths[count], sizeof(paths[count]), "%s", ent->d_name );
                        else snprintf( paths[count], sizeof(paths[count]), "Molecules/%s", ent->d_name );
                        labels[count] = paths[count];
                        count++;
                    }
                }
                closedir( d );
            }
            if( count > 0 )
                return RunNativeChoiceDialog( title, "Select local PDB / mmCIF molecule:",
                                              labels, labels, (count > 8 ? 8 : count),
                                              "Or type path/filename:", "Open Molecule",
                                              outPath, outSize );
        }
        return 0;
    }
#endif
}
