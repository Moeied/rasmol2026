#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include "sdl_gui.h"

#ifdef _WIN32
#ifdef SetSize
#undef SetSize
#endif
#include <windows.h>
#include <commdlg.h>
#include <direct.h>
#define MKDIR(d) _mkdir(d)
#else
#include <dirent.h>
#include <sys/stat.h>
#define MKDIR(d) mkdir(d, 0755)
#endif

static void GetAtomRGB01( Atom __far *ap, float *r, float *g, float *b )
{
    if( ap && ap->col > 0 && ap->col < LutSize )
    {   Pixel c = Lut[ap->col];
        *r = ((c >> 16) & 0xFF) / 255.0f;
        *g = ((c >> 8)  & 0xFF) / 255.0f;
        *b = ( c        & 0xFF) / 255.0f;
        return;
    }
    switch( ap ? ap->elemno : 6 )
    {   case 1:  *r = 0.95f; *g = 0.95f; *b = 0.95f; break; /* H */
        case 6:  *r = 0.35f; *g = 0.38f; *b = 0.42f; break; /* C */
        case 7:  *r = 0.18f; *g = 0.35f; *b = 0.92f; break; /* N */
        case 8:  *r = 0.90f; *g = 0.16f; *b = 0.16f; break; /* O */
        case 15: *r = 0.95f; *g = 0.50f; *b = 0.10f; break; /* P */
        case 16: *r = 0.92f; *g = 0.80f; *b = 0.15f; break; /* S */
        case 26: *r = 0.85f; *g = 0.42f; *b = 0.14f; break; /* Fe */
        default: *r = 0.55f; *g = 0.65f; *b = 0.75f; break;
    }
}

static void WriteSTLTriangle( FILE *fp, const float v1[3], const float v2[3], const float v3[3] )
{
    float ux = v2[0] - v1[0], uy = v2[1] - v1[1], uz = v2[2] - v1[2];
    float vx = v3[0] - v1[0], vy = v3[1] - v1[1], vz = v3[2] - v1[2];
    float nx = uy * vz - uz * vy;
    float ny = uz * vx - ux * vz;
    float nz = ux * vy - uy * vx;
    float len = sqrtf( nx*nx + ny*ny + nz*nz );
    uint16_t attr = 0;
    if( len > 1e-8f ) { nx /= len; ny /= len; nz /= len; }
    float n[3] = { nx, ny, nz };
    fwrite( n,  sizeof(float), 3, fp );
    fwrite( v1, sizeof(float), 3, fp );
    fwrite( v2, sizeof(float), 3, fp );
    fwrite( v3, sizeof(float), 3, fp );
    fwrite( &attr, sizeof(uint16_t), 1, fp );
}

static void AddSphereTrianglesSTL( FILE *fp, float cx, float cy, float cz, float rad, int stacks, int slices, uint32_t *triCount )
{
    int i, j;
    const float pi = 3.1415926535f;
    for( i = 0; i < stacks; i++ )
    {   float p0 = pi * ((float)i / stacks - 0.5f);
        float p1 = pi * ((float)(i + 1) / stacks - 0.5f);
        float z0 = sinf(p0), r0 = cosf(p0);
        float z1 = sinf(p1), r1 = cosf(p1);
        for( j = 0; j < slices; j++ )
        {   float t0 = 2.0f * pi * (float)j / slices;
            float t1 = 2.0f * pi * (float)(j + 1) / slices;
            float v00[3] = { cx + rad*r0*cosf(t0), cy + rad*r0*sinf(t0), cz + rad*z0 };
            float v10[3] = { cx + rad*r0*cosf(t1), cy + rad*r0*sinf(t1), cz + rad*z0 };
            float v11[3] = { cx + rad*r1*cosf(t1), cy + rad*r1*sinf(t1), cz + rad*z1 };
            float v01[3] = { cx + rad*r1*cosf(t0), cy + rad*r1*sinf(t0), cz + rad*z1 };
            WriteSTLTriangle( fp, v00, v10, v11 ); (*triCount)++;
            WriteSTLTriangle( fp, v00, v11, v01 ); (*triCount)++;
        }
    }
}

static void AddCylinderTrianglesSTL( FILE *fp, const float p1[3], const float p2[3], float rad, int segs, uint32_t *triCount )
{
    float dx = p2[0] - p1[0], dy = p2[1] - p1[1], dz = p2[2] - p1[2];
    float len = sqrtf( dx*dx + dy*dy + dz*dz );
    float ux, uy, uz, vx, vy, vz, ax, ay, az;
    int j;
    const float pi = 3.1415926535f;
    if( len < 1e-4f ) return;
    ax = dx / len; ay = dy / len; az = dz / len;
    if( fabsf(ax) < 0.8f ) { ux = 0.0f; uy = -az; uz = ay; }
    else { ux = -az; uy = 0.0f; uz = ax; }
    {   float ul = sqrtf( ux*ux + uy*uy + uz*uz );
        ux /= ul; uy /= ul; uz /= ul;
    }
    vx = ay * uz - az * uy;
    vy = az * ux - ax * uz;
    vz = ax * uy - ay * ux;

    for( j = 0; j < segs; j++ )
    {   float a0 = 2.0f * pi * (float)j / segs;
        float a1 = 2.0f * pi * (float)(j + 1) / segs;
        float c0 = cosf(a0)*rad, s0 = sinf(a0)*rad;
        float c1 = cosf(a1)*rad, s1 = sinf(a1)*rad;
        float b0[3] = { p1[0] + ux*c0 + vx*s0, p1[1] + uy*c0 + vy*s0, p1[2] + uz*c0 + vz*s0 };
        float b1[3] = { p1[0] + ux*c1 + vx*s1, p1[1] + uy*c1 + vy*s1, p1[2] + uz*c1 + vz*s1 };
        float t1[3] = { p2[0] + ux*c1 + vx*s1, p2[1] + uy*c1 + vy*s1, p2[2] + uz*c1 + vz*s1 };
        float t0[3] = { p2[0] + ux*c0 + vx*s0, p2[1] + uy*c0 + vy*s0, p2[2] + uz*c0 + vz*s0 };
        WriteSTLTriangle( fp, b0, b1, t1 ); (*triCount)++;
        WriteSTLTriangle( fp, b0, t1, t0 ); (*triCount)++;
    }
}

int ExportMolecule3DPrint( const char *format, const char *customPath )
{
    Chain __far *ch;
    Group __far *gr;
    Atom __far *ap;
    Bond __far *bp;
    char outPath[320];
    char mtlPath[320];
    int isOBJ = (format && (!strcasecmp(format, "obj") || !strcasecmp(format, ".obj")));
    /* RasMol bruker 250 enheter per Angstrom; 1 Angstrom -> 6.0 mm gir fin 3D-printstørrelse */
    const float mmScale = 6.0f / 250.0f;

    if( !Database )
    {   snprintf( CmdStatus, sizeof(CmdStatus), "Last inn et molekyl forst for a eksportere 3D-modell" );
        return 0;
    }

    MKDIR( "Reports" );
    if( customPath && customPath[0] )
        strncpy( outPath, customPath, sizeof(outPath) - 1 );
    else
        snprintf( outPath, sizeof(outPath), isOBJ ? "Reports/molecule_3d.obj" : "Reports/molecule_3d.stl" );
    outPath[sizeof(outPath) - 1] = '\0';

    if( !isOBJ )
    {   FILE *fp = fopen( outPath, "wb" );
        char hdr[80];
        uint32_t triCount = 0;
        if( !fp ) return 0;
        memset( hdr, 0, sizeof(hdr) );
        snprintf( hdr, sizeof(hdr), "RasMol 2026 3D Print Binary STL" );
        fwrite( hdr, 1, 80, fp );
        fwrite( &triCount, sizeof(uint32_t), 1, fp );

        for( ch = Database->clist; ch; ch = ch->cnext )
            for( gr = ch->glist; gr; gr = gr->gnext )
                for( ap = gr->alist; ap; ap = ap->anext )
                {   float rad = (ap->elemno == 1) ? 1.8f : 2.8f;
                    AddSphereTrianglesSTL( fp, (float)ap->x * mmScale, (float)ap->y * mmScale,
                                           (float)ap->z * mmScale, rad, 10, 14, &triCount );
                }

        for( bp = Database->blist; bp; bp = bp->bnext )
        {   Atom __far *a1 = bp->srcatom;
            Atom __far *a2 = bp->dstatom;
            if( a1 && a2 )
            {   float p1[3] = { (float)a1->x * mmScale, (float)a1->y * mmScale, (float)a1->z * mmScale };
                float p2[3] = { (float)a2->x * mmScale, (float)a2->y * mmScale, (float)a2->z * mmScale };
                AddCylinderTrianglesSTL( fp, p1, p2, 1.05f, 10, &triCount );
            }
        }

        fseek( fp, 80, SEEK_SET );
        fwrite( &triCount, sizeof(uint32_t), 1, fp );
        fclose( fp );
        snprintf( CmdStatus, sizeof(CmdStatus), "3D-print STL eksportert: %s (%u trekanter)", outPath, triCount );
        return 1;
    } else
    {   FILE *obj, *mtl;
        int vOffset = 1, matIdx = 0;
        const int stacks = 10, slices = 14;
        const float pi = 3.1415926535f;

        snprintf( mtlPath, sizeof(mtlPath), "%s.mtl", outPath );
        obj = fopen( outPath, "w" );
        mtl = fopen( mtlPath, "w" );
        if( !obj || !mtl )
        {   if( obj ) fclose(obj);
            if( mtl ) fclose(mtl);
            return 0;
        }

        fprintf( obj, "# RasMol 2026 3D Molecular Mesh (Wavefront OBJ)\n" );
        fprintf( obj, "mtllib %s\n", strrchr(mtlPath, '/') ? strrchr(mtlPath, '/') + 1 : mtlPath );

        fprintf( mtl, "newmtl bond_gray\nKd 0.65 0.68 0.72\nKs 0.25 0.25 0.25\nNs 32.0\n\n" );

        for( ch = Database->clist; ch; ch = ch->cnext )
            for( gr = ch->glist; gr; gr = gr->gnext )
                for( ap = gr->alist; ap; ap = ap->anext )
                {   float r, g, b;
                    float cx = (float)ap->x * mmScale;
                    float cy = (float)ap->y * mmScale;
                    float cz = (float)ap->z * mmScale;
                    float rad = (ap->elemno == 1) ? 1.8f : 2.8f;
                    int i, j, baseV = vOffset;

                    GetAtomRGB01( ap, &r, &g, &b );
                    fprintf( mtl, "newmtl atom_%d\nKd %.3f %.3f %.3f\nKs 0.30 0.30 0.30\nNs 40.0\n\n",
                             matIdx, r, g, b );
                    fprintf( obj, "g atom_%d\nusemtl atom_%d\n", matIdx, matIdx );
                    matIdx++;

                    for( i = 0; i <= stacks; i++ )
                    {   float p = pi * ((float)i / stacks - 0.5f);
                        float z0 = sinf(p), r0 = cosf(p);
                        for( j = 0; j < slices; j++ )
                        {   float t = 2.0f * pi * (float)j / slices;
                            fprintf( obj, "v %.4f %.4f %.4f\n",
                                     cx + rad*r0*cosf(t), cy + rad*r0*sinf(t), cz + rad*z0 );
                            vOffset++;
                        }
                    }
                    for( i = 0; i < stacks; i++ )
                        for( j = 0; j < slices; j++ )
                        {   int jn = (j + 1) % slices;
                            int a = baseV + i * slices + j;
                            int bV = baseV + i * slices + jn;
                            int c = baseV + (i + 1) * slices + jn;
                            int d = baseV + (i + 1) * slices + j;
                            fprintf( obj, "f %d %d %d\nf %d %d %d\n", a, bV, c, a, c, d );
                        }
                }

        fprintf( obj, "g covalent_bonds\nusemtl bond_gray\n" );
        for( bp = Database->blist; bp; bp = bp->bnext )
        {   Atom __far *a1 = bp->srcatom;
            Atom __far *a2 = bp->dstatom;
            if( a1 && a2 )
            {   float x1 = (float)a1->x * mmScale, y1 = (float)a1->y * mmScale, z1 = (float)a1->z * mmScale;
                float x2 = (float)a2->x * mmScale, y2 = (float)a2->y * mmScale, z2 = (float)a2->z * mmScale;
                float dx = x2 - x1, dy = y2 - y1, dz = z2 - z1;
float len = sqrtf( dx*dx + dy*dy + dz*dz );
if( len > 1e-4f )
{   float ax = dx / len, ay = dy / len, az = dz / len;
float ux, uy, uz, vx, vy, vz;
const int segs = 10;
const float br = 1.05f;
int j, baseV = vOffset;
if( fabsf(ax) < 0.8f ) { ux = 0.0f; uy = -az; uz = ay; }
else { ux = -az; uy = 0.0f; uz = ax; }
{   float ul = sqrtf( ux*ux + uy*uy + uz*uz );
ux /= ul; uy /= ul; uz /= ul;
}
vx = ay * uz - az * uy;
vy = az * ux - ax * uz;
vz = ax * uy - ay * ux;
for( j = 0; j < segs; j++ )
{   float a = 2.0f * pi * (float)j / segs;
float ca = cosf(a)*br, sa = sinf(a)*br;
fprintf( obj, "v %.4f %.4f %.4f\n", x1 + ux*ca + vx*sa, y1 + uy*ca + vy*sa, z1 + uz*ca + vz*sa );
fprintf( obj, "v %.4f %.4f %.4f\n", x2 + ux*ca + vx*sa, y2 + uy*ca + vy*sa, z2 + uz*ca + vz*sa );
vOffset += 2;
}
for( j = 0; j < segs; j++ )
{   int jn = (j + 1) % segs;
int b0 = baseV + j * 2, t0 = b0 + 1;
int b1 = baseV + jn * 2, t1 = b1 + 1;
fprintf( obj, "f %d %d %d\nf %d %d %d\n", b0, b1, t1, b0, t1, t0 );
}
}
}
}
fclose( obj );
fclose( mtl );
snprintf( CmdStatus, sizeof(CmdStatus), "3D-modell OBJ + MTL eksportert: %s", outPath );
return 1;
}
}
static void EnsureParentDir( const char *filepath )
{
    char tmp[512];
    char *p;
    if( !filepath || !filepath[0] ) return;
    strncpy( tmp, filepath, sizeof(tmp) - 1 );
    tmp[sizeof(tmp) - 1] = '\0';
    for( p = tmp + 1; *p; p++ )
    {   if( *p == '/' || *p == '\\' )
        {   char old = *p;
            *p = '\0';
            MKDIR( tmp );
            *p = old;
        }
    }
}

#ifndef _WIN32
static int CmpStrPtr( const void *a, const void *b )
{
    return strcasecmp( *(const char * const *)a, *(const char * const *)b );
}

/* Visuell, interaktiv mappe- og filutforsker i ren C/SDL2 */
static int BrowseSavePathVisual( const char *ext, char *outPath, size_t outSize )
{
    char curDir[512];
    char fileName[128];
    const char *home = getenv( "HOME" );

    if( home && *home )
        strncpy( curDir, home, sizeof(curDir) - 1 );
    else
        strcpy( curDir, "." );
    curDir[sizeof(curDir) - 1] = '\0';

    snprintf( fileName, sizeof(fileName), "molecule_3d.%s", ext );

    while( 1 )
    {   DIR *d = opendir( curDir );
        struct dirent *ent;
        char dirNames[64][160];
        char dispLabels[66][190];
        const char *labels[66];
        const char *vals[66];
        char *sortPtrs[64];
        int nSub = 0, nItems = 0, i;
        char titleBuf[600];
        char promptBuf[220];
        char choice[256] = "";

        if( d )
        {   while( (ent = readdir(d)) != NULL && nSub < 64 )
            {   char full[700];
                struct stat st;
                if( ent->d_name[0] == '.' ) continue;
                snprintf( full, sizeof(full), "%s/%s", curDir, ent->d_name );
                if( stat(full, &st) == 0 && S_ISDIR(st.st_mode) )
                {   strncpy( dirNames[nSub], ent->d_name, sizeof(dirNames[nSub]) - 1 );
                    dirNames[nSub][sizeof(dirNames[nSub]) - 1] = '\0';
                    sortPtrs[nSub] = dirNames[nSub];
                    nSub++;
                }
            }
            closedir( d );
        }

        if( nSub > 1 )
            qsort( sortPtrs, (size_t)nSub, sizeof(char *), CmpStrPtr );

        /* Valg 0: Lagre direkte i denne mappen */
        snprintf( dispLabels[nItems], sizeof(dispLabels[nItems]), "[SAVE HERE]  %s/%s", curDir, fileName );
        labels[nItems] = dispLabels[nItems];
        vals[nItems] = "__SAVE_HERE__";
        nItems++;

        /* Valg 1: Gå opp ett mappenivå */
        if( strcmp(curDir, "/") != 0 )
        {   snprintf( dispLabels[nItems], sizeof(dispLabels[nItems]), "[DIR]  ..  (Parent Folder)" );
            labels[nItems] = dispLabels[nItems];
            vals[nItems] = "__PARENT__";
            nItems++;
        }

        /* Undermapper (maks 9 synlige om gangen i dialogen) */
        for( i = 0; i < nSub && nItems < 11; i++ )
        {   snprintf( dispLabels[nItems], sizeof(dispLabels[nItems]), "[DIR]  %s/", sortPtrs[i] );
            labels[nItems] = dispLabels[nItems];
            vals[nItems] = sortPtrs[i];
            nItems++;
        }

        snprintf( titleBuf, sizeof(titleBuf), "Browse Folder: %s", curDir );
        snprintf( promptBuf, sizeof(promptBuf), "Filename (.%s) - or leave blank to save '%s':", ext, fileName );

        if( !RunNativeChoiceDialog( titleBuf,
                                   "Click a folder to open it, or select [SAVE HERE] / enter filename:",
                                   labels, vals, nItems, promptBuf,
                                   "Open Folder / Save", choice, sizeof(choice) ) )
            return 0;

        if( !strcmp(choice, "__SAVE_HERE__") )
        {   snprintf( outPath, outSize, "%s/%s", curDir, fileName );
            return 1;
        } else if( !strcmp(choice, "__PARENT__") )
        {   char *slash = strrchr( curDir, '/' );
            if( slash && slash != curDir ) *slash = '\0';
            else strcpy( curDir, "/" );
        } else
        {   /* Sjekk om brukeren valgte en undermappe eller skrev et nytt filnavn */
            char testSub[700];
            struct stat st;
            snprintf( testSub, sizeof(testSub), "%s/%s", curDir, choice );
            if( stat(testSub, &st) == 0 && S_ISDIR(st.st_mode) )
            {   strncpy( curDir, testSub, sizeof(curDir) - 1 );
                curDir[sizeof(curDir) - 1] = '\0';
            } else if( choice[0] == '/' )
            {   strncpy( outPath, choice, outSize - 1 );
                outPath[outSize - 1] = '\0';
                return 1;
            } else
            {   snprintf( outPath, outSize, "%s/%s", curDir, choice );
                return 1;
            }
        }
    }
}
#endif

void OpenExport3DDialog(void)
{
    const char *fmtLabels[2] = {
        "Binary .STL (3D Printing - Cura, PrusaSlicer, Bambu Studio)",
        "Wavefront .OBJ + .MTL (3D Graphics & Color - Blender, Maya)"
    };
    const char *fmtVals[2] = { "stl", "obj" };
    char fmtChoice[32] = "";
    int isOBJ = 0;
    const char *ext;

    if( !Database )
    {   snprintf( CmdStatus, sizeof(CmdStatus), "Last inn et molekyl forst for a eksportere 3D-modell" );
        TransferImage();
        return;
    }

    if( !FBuffer ) CreateImage();

    /* Steg 1: Velg 3D-format (.STL eller .OBJ) */
    if( !RunNativeChoiceDialog( "Eksporter 3D-modell - Steg 1: Velg format",
                               "Velg 3D-filformat for 3D-printing eller Blender:",
                               fmtLabels, fmtVals, 2, NULL,
                               "Neste: Velg mappe...", fmtChoice, sizeof(fmtChoice) ) )
        return;

    isOBJ = (!strcasecmp(fmtChoice, "obj") || strstr(fmtChoice, ".obj") != NULL);
    ext = isOBJ ? "obj" : "stl";

#ifdef _WIN32
    {   OPENFILENAMEA ofn;
        char fileBuf[512];
        snprintf( fileBuf, sizeof(fileBuf), "molecule_3d.%s", ext );
        ZeroMemory( &ofn, sizeof(ofn) );
        ofn.lStructSize = sizeof(ofn);
        ofn.lpstrFile = fileBuf;
        ofn.nMaxFile = sizeof(fileBuf);
        ofn.lpstrFilter = isOBJ ? "Wavefront OBJ (*.obj)\0*.obj\0All Files\0*.*\0"
                                : "Binary STL (*.stl)\0*.stl\0All Files\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.lpstrDefExt = ext;
        ofn.lpstrTitle = "Velg mappe og filnavn for 3D-modell";
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
        if( GetSaveFileNameA(&ofn) )
        {   EnsureParentDir( fileBuf );
            ExportMolecule3DPrint( ext, fileBuf );
            TransferImage();
        }
    }
#else
    {   const char *home = getenv( "HOME" );
        char pDown[320], pDesk[320], pRep[320];
        const char *dirLabels[4];
        const char *dirVals[4];
        int nDirs = 0;
        char chosenPath[512] = "";

        dirLabels[nDirs] = "Browse Folders... (Bla visuelt gjennom mapper)";
        dirVals[nDirs++] = "__BROWSE__";

        if( home && *home )
        {   snprintf( pDown, sizeof(pDown), "%s/Downloads/molecule_3d.%s", home, ext );
            dirLabels[nDirs] = "Downloads: ~/Downloads/molecule_3d...";
            dirVals[nDirs++] = pDown;

            snprintf( pDesk, sizeof(pDesk), "%s/Desktop/molecule_3d.%s", home, ext );
            dirLabels[nDirs] = "Desktop: ~/Desktop/molecule_3d...";
            dirVals[nDirs++] = pDesk;
        }

        snprintf( pRep, sizeof(pRep), "Reports/molecule_3d.%s", ext );
        dirLabels[nDirs] = "Reports Folder: ./Reports/molecule_3d...";
        dirVals[nDirs++] = pRep;

        if( RunNativeChoiceDialog( "Eksporter 3D-modell - Steg 2: Velg mappe",
                                   "Velg 'Browse Folders...' for a bla visuelt, eller velg hurtigmappe:",
                                   dirLabels, dirVals, nDirs,
                                   isOBJ ? "Valgfri sti (f.eks. /home/user/koffein.obj):"
                                         : "Valgfri sti (f.eks. /home/user/koffein.stl):",
                                   "Fortsett / Lagre", chosenPath, sizeof(chosenPath) ) )
        {   if( !strcmp(chosenPath, "__BROWSE__") )
            {   if( !BrowseSavePathVisual(ext, chosenPath, sizeof(chosenPath)) )
                    return;
            }
            EnsureParentDir( chosenPath );
            ExportMolecule3DPrint( ext, chosenPath );
            TransferImage();
        }
    }
#endif
}
