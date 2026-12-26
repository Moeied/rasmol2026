#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "sdl_gui.h"
#include "transfor.h"
#include "render.h"

int AnaglyphMode = 0;

static Pixel *LeftEyeBuf = NULL;
static Long LeftEyeCap = 0;
static int InAnaglyphRender = 0;

void ToggleAnaglyphMode(void)
{
    AnaglyphMode = !AnaglyphMode;
    snprintf( CmdStatus, sizeof(CmdStatus), "%s", AnaglyphMode ? TR(92) : TR(93) );
    ReDrawFlag |= RFRefresh;
}

void CombineAnaglyphBuffers( Pixel *leftBuf, Pixel *rightBuf, int width, int height )
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int x, y;

    if( !leftBuf || !rightBuf ) return;
    if( botY > height ) botY = height;

    for( y = topY; y < botY; y++ )
    {   Pixel *lrow = leftBuf + (Long)y * width;
        Pixel *rrow = rightBuf + (Long)y * width;
        for( x = 0; x < width; x++ )
        {   Pixel lp = lrow[x];
            Pixel rp = rrow[x];
            int lr = (lp >> 16) & 0xFF;
            int lg = (lp >> 8)  & 0xFF;
            int lb =  lp        & 0xFF;
            int lumL = (lr * 77 + lg * 150 + lb * 29) >> 8;

            int rr = (rp >> 16) & 0xFF;
            int rg = (rp >> 8)  & 0xFF;
            int rb =  rp        & 0xFF;
            int lumR = (rr * 77 + rg * 150 + rb * 29) >> 8;

            int outR = (lumL * 3 + lr) >> 2;
            int outG = (lumR * 3 + rg) >> 2;
            int outB = (lumR * 3 + rb) >> 2;

            rrow[x] = ((Pixel)outR << 16) | ((Pixel)outG << 8) | (Pixel)outB;
        }
    }
}

void RenderInspectorAnaglyph( void (*drawFn)(void) )
{
    Long needed = (Long)XRange * YRange * sizeof(Pixel);
    double origAtomY = AtomRotY;
    double origNucY  = NucRotY;
    double eyeAngle  = 0.055;

    if( needed <= 0 ) return;
    if( !LeftEyeBuf || LeftEyeCap < needed )
    {   Pixel *nb = (Pixel*)realloc( LeftEyeBuf, needed + 64 );
        if( !nb ) { drawFn(); return; }
        LeftEyeBuf = nb;
        LeftEyeCap = needed;
    }

    AtomRotY = origAtomY - eyeAngle;
    NucRotY  = origNucY  - eyeAngle;
    drawFn();
    memcpy( LeftEyeBuf, FBuffer, needed );

    AtomRotY = origAtomY + eyeAngle;
    NucRotY  = origNucY  + eyeAngle;
    drawFn();

    AtomRotY = origAtomY;
    NucRotY  = origNucY;
    CombineAnaglyphBuffers( LeftEyeBuf, FBuffer, XRange, YRange );
}

void RenderMoleculeAnaglyph(void)
{
    Long needed = (Long)XRange * YRange * sizeof(Pixel);
    Real origY = DialValue[1];
    Real eyeShift = 0.018;

    if( InAnaglyphRender || needed <= 0 || !Database ) return;
    if( !LeftEyeBuf || LeftEyeCap < needed )
    {   Pixel *nb = (Pixel*)realloc( LeftEyeBuf, needed + 64 );
        if( !nb ) return;
        LeftEyeBuf = nb;
        LeftEyeCap = needed;
    }

    InAnaglyphRender = 1;

    /* 1. Tegn venstre oye via RasMols RefreshScreen() */
    DialValue[1] = origY - eyeShift;
    ReDrawFlag = RFRotateY | RFRefresh;
    RefreshScreen();
    memcpy( LeftEyeBuf, FBuffer, needed );

    /* 2. Tegn hoyre oye via RasMols RefreshScreen() */
    DialValue[1] = origY + eyeShift;
    ReDrawFlag = RFRotateY | RFRefresh;
    RefreshScreen();

    /* 3. Gjenopprett original kameravinkel */
    DialValue[1] = origY;
    ReDrawFlag = RFRotateY;
    PrepareTransform();

    CombineAnaglyphBuffers( LeftEyeBuf, FBuffer, XRange, YRange );
    InAnaglyphRender = 0;
}
