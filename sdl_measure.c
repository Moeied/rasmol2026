#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "sdl_gui.h"

#define MAX_MEAS_ATOMS 3

static Atom __far *MeasAtoms[MAX_MEAS_ATOMS];
static char MeasLabels[MAX_MEAS_ATOMS][24];
static int MeasCount = 0;

void ClearMeasurement(void)
{
    MeasCount = 0;
    snprintf( CmdStatus, sizeof(CmdStatus), "%s", TR(100) );
}

static void FormatAtomTag( Atom __far *aptr, char *out, size_t outSize )
{
    char aname[8] = "";
    int j = 0;
    if( aptr && aptr->refno >= 0 && aptr->refno < MAXELEM )
    {   char *src = ElemDesc[aptr->refno];
        for( j = 0; j < 4 && src[j] && src[j] != ' '; j++ )
            aname[j] = src[j];
    }
    aname[j] = '\0';
    snprintf( out, outSize, "%s#%lld", aname, aptr ? (long long)aptr->serno : 0LL );
}

static double CalcDistanceA( Atom __far *a, Atom __far *b )
{
    double dx = (a->xorg - b->xorg) / 250.0;
    double dy = (a->yorg - b->yorg) / 250.0;
    double dz = (a->zorg - b->zorg) / 250.0;
    return sqrt( dx*dx + dy*dy + dz*dz );
}

static double CalcAngleDeg( Atom __far *a, Atom __far *b, Atom __far *c )
{
    double v1x = (a->xorg - b->xorg) / 250.0;
    double v1y = (a->yorg - b->yorg) / 250.0;
    double v1z = (a->zorg - b->zorg) / 250.0;
    double v2x = (c->xorg - b->xorg) / 250.0;
    double v2y = (c->yorg - b->yorg) / 250.0;
    double v2z = (c->zorg - b->zorg) / 250.0;
    double len1 = sqrt( v1x*v1x + v1y*v1y + v1z*v1z );
    double len2 = sqrt( v2x*v2x + v2y*v2y + v2z*v2z );
    double cosA;

    if( len1 < 1e-6 || len2 < 1e-6 ) return 0.0;
    cosA = (v1x*v2x + v1y*v2y + v1z*v2z) / (len1 * len2);
    if( cosA > 1.0 ) cosA = 1.0;
    if( cosA < -1.0 ) cosA = -1.0;
    return acos( cosA ) * (180.0 / 3.14159265358979);
}

void HandleMeasureClick( Atom __far *aptr )
{
    if( !aptr )
    {   if( MeasCount > 0 )
            ClearMeasurement();
        return;
    }

    if( MeasCount >= MAX_MEAS_ATOMS )
        MeasCount = 0;

    MeasAtoms[MeasCount] = aptr;
    FormatAtomTag( aptr, MeasLabels[MeasCount], sizeof(MeasLabels[0]) );
    MeasCount++;

    if( MeasCount == 1 )
    {   snprintf( CmdStatus, sizeof(CmdStatus), "%s: [%s] -> %s",
                  TR(98), MeasLabels[0], TR(101) );
    } else if( MeasCount == 2 )
    {   double dist = CalcDistanceA( MeasAtoms[0], MeasAtoms[1] );
        snprintf( CmdStatus, sizeof(CmdStatus), "%s (%s - %s): %.3f A",
                  TR(98), MeasLabels[0], MeasLabels[1], dist );
    } else if( MeasCount == 3 )
    {   double ang = CalcAngleDeg( MeasAtoms[0], MeasAtoms[1], MeasAtoms[2] );
        snprintf( CmdStatus, sizeof(CmdStatus), "%s (%s - %s - %s): %.2f deg",
                  TR(99), MeasLabels[0], MeasLabels[1], MeasLabels[2], ang );
    }
}

static void DrawDashedLine2D( int x1, int y1, int x2, int y2, Pixel col )
{
    int dx = abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
    int dy = -abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
    int err = dx + dy, e2, step = 0;

    while( 1 )
    {   if( (step % 8) < 5 )
            FillRectBuffer( x1 - 1, y1 - 1, 2, 2, col );
        if( x1 == x2 && y1 == y2 ) break;
        e2 = 2 * err;
        if( e2 >= dy ) { err += dy; x1 += sx; }
        if( e2 <= dx ) { err += dx; y1 += sy; }
        step++;
        if( step > 4000 ) break;
    }
}

void DrawMeasurementsOverlay(void)
{
    int i;
    int oldFont = FontSize;
    char label[64];

    if( !Database || MeasCount <= 0 || NucleusViewActive || AtomViewActive )
        return;

    SetFontSize( 10 );

    /* Marker valgte atomer med tydelige sirkler/firkanter */
    for( i = 0; i < MeasCount; i++ )
    {   Atom __far *a = MeasAtoms[i];
        if( !a ) continue;
        FillRectBuffer( a->x - 5, a->y - 5, 10, 2, 0x00FACC15 );
        FillRectBuffer( a->x - 5, a->y + 4, 10, 2, 0x00FACC15 );
        FillRectBuffer( a->x - 5, a->y - 5, 2, 10, 0x00FACC15 );
        FillRectBuffer( a->x + 4, a->y - 5, 2, 10, 0x00FACC15 );
        DrawBoldText( a->x + 8, a->y - 6, MeasLabels[i], 4 );
    }

    if( MeasCount >= 2 && MeasAtoms[0] && MeasAtoms[1] )
    {   double d1 = CalcDistanceA( MeasAtoms[0], MeasAtoms[1] );
        int mx = (MeasAtoms[0]->x + MeasAtoms[1]->x) / 2;
        int my = (MeasAtoms[0]->y + MeasAtoms[1]->y) / 2;
        DrawDashedLine2D( MeasAtoms[0]->x, MeasAtoms[0]->y, MeasAtoms[1]->x, MeasAtoms[1]->y, 0x0038BDF8 );
        snprintf( label, sizeof(label), "%.2f A", d1 );
        DrawBoldText( mx + 6, my - 6, label, 4 );
    }

    if( MeasCount == 3 && MeasAtoms[1] && MeasAtoms[2] )
    {   double d2 = CalcDistanceA( MeasAtoms[1], MeasAtoms[2] );
        double ang = CalcAngleDeg( MeasAtoms[0], MeasAtoms[1], MeasAtoms[2] );
        int mx = (MeasAtoms[1]->x + MeasAtoms[2]->x) / 2;
        int my = (MeasAtoms[1]->y + MeasAtoms[2]->y) / 2;
        DrawDashedLine2D( MeasAtoms[1]->x, MeasAtoms[1]->y, MeasAtoms[2]->x, MeasAtoms[2]->y, 0x0038BDF8 );
        snprintf( label, sizeof(label), "%.2f A", d2 );
        DrawBoldText( mx + 6, my - 6, label, 4 );

        snprintf( label, sizeof(label), "%.1f deg", ang );
        DrawBoldText( MeasAtoms[1]->x + 10, MeasAtoms[1]->y + 14, label, 4 );
    }

    SetFontSize( oldFont );
}
