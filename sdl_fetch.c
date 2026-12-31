#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include "rasmol.h"
#include "sdl_gui.h"

#ifdef _WIN32
#include <direct.h>
#define MKDIR(d) _mkdir(d)
#else
#include <sys/stat.h>
#define MKDIR(d) mkdir(d, 0755)
#endif

static void TrimStr( char *s )
{
    size_t len = strlen( s );
    size_t start = 0;
    while( start < len && isspace((unsigned char)s[start]) ) start++;
    if( start > 0 ) memmove( s, s + start, len - start + 1 );
    len = strlen( s );
    while( len > 0 && isspace((unsigned char)s[len - 1]) ) s[--len] = '\0';
}

static void UrlEncode( const char *src, char *dst, size_t dstSize )
{
    static const char hex[] = "0123456789ABCDEF";
    size_t j = 0;
    while( *src && j + 4 < dstSize )
    {   unsigned char c = (unsigned char)(*src++);
        if( isalnum(c) || c == '-' || c == '_' || c == '.' )
            dst[j++] = (char)c;
        else
        {   dst[j++] = '%';
            dst[j++] = hex[(c >> 4) & 0xF];
            dst[j++] = hex[c & 0xF];
        }
    }
    dst[j] = '\0';
}

static int ConvertSDFToPDB( const char *sdfPath, const char *pdbPath, const char *molTitle )
{
    FILE *in = fopen( sdfPath, "r" );
    FILE *out;
    char line[512];
    int lineNo = 0, numAtoms = 0, numBonds = 0, i;

    if( !in ) return 0;

    while( lineNo < 3 && fgets(line, sizeof(line), in) ) lineNo++;
    if( !fgets(line, sizeof(line), in) ) { fclose(in); return 0; }
    if( strlen(line) < 6 ) { fclose(in); return 0; }

    {   char aBuf[4] = { line[0], line[1], line[2], '\0' };
        char bBuf[4] = { line[3], line[4], line[5], '\0' };
        numAtoms = atoi( aBuf );
        numBonds = atoi( bBuf );
    }
    if( numAtoms <= 0 || numAtoms > 9999 ) { fclose(in); return 0; }

    out = fopen( pdbPath, "w" );
    if( !out ) { fclose(in); return 0; }

    fprintf( out, "HEADER    PUBCHEM 3D STRUCTURE: %s\n", molTitle );
    fprintf( out, "COMPND    %s\n", molTitle );

    for( i = 1; i <= numAtoms; i++ )
    {   double x = 0.0, y = 0.0, z = 0.0;
        char elem[8] = "C";
        char atomName[8];
        if( !fgets(line, sizeof(line), in) ) break;
        if( sscanf(line, "%lf %lf %lf %7s", &x, &y, &z, elem) >= 4 )
        {   elem[2] = '\0';
            if( elem[1] ) elem[1] = (char)tolower((unsigned char)elem[1]);
            if( strlen(elem) == 1 )
                snprintf( atomName, sizeof(atomName), " %-3s", elem );
            else
                snprintf( atomName, sizeof(atomName), "%-4s", elem );
            fprintf( out, "HETATM%5d %4s LIG A   1    %8.3f%8.3f%8.3f  1.00 20.00          %2s\n",
                     i, atomName, x, y, z, elem );
        }
    }

    for( i = 0; i < numBonds; i++ )
    {   int a1 = 0, a2 = 0, bType = 1;
        if( !fgets(line, sizeof(line), in) ) break;
        if( strlen(line) >= 9 )
        {   char b1[4] = { line[0], line[1], line[2], '\0' };
            char b2[4] = { line[3], line[4], line[5], '\0' };
            char bt[4] = { line[6], line[7], line[8], '\0' };
            a1 = atoi( b1 );
            a2 = atoi( b2 );
            bType = atoi( bt );
            if( a1 > 0 && a2 > 0 )
            {   fprintf( out, "CONECT%5d%5d\n", a1, a2 );
                if( bType >= 2 ) fprintf( out, "CONECT%5d%5d\n", a1, a2 );
                if( bType >= 3 ) fprintf( out, "CONECT%5d%5d\n", a1, a2 );
            }
        }
    }

    fprintf( out, "END\n" );
    fclose( out );
    fclose( in );
    return 1;
}

int FetchPubChemByName( const char *rawName )
{
    char name[128];
    char encoded[256];
    char safeFile[128];
    char sdfPath[320];
    char pdbPath[320];
    char url[512];
    char cmd[900];
    int i, j = 0;

    if( !rawName || !rawName[0] ) return 0;
    strncpy( name, rawName, sizeof(name) - 1 );
    name[sizeof(name) - 1] = '\0';
    {   char *dash = strstr( name, " - " );
        if( dash ) *dash = '\0';
    }
    TrimStr( name );
    if( !name[0] ) return 0;

    MKDIR( "FetchedPDBs" );
    for( i = 0; name[i] && j < 100; i++ )
        safeFile[j++] = isalnum((unsigned char)name[i]) ? (char)tolower((unsigned char)name[i]) : '_';
    safeFile[j] = '\0';

    snprintf( sdfPath, sizeof(sdfPath), "FetchedPDBs/pubchem_%s.sdf", safeFile );
    snprintf( pdbPath, sizeof(pdbPath), "FetchedPDBs/pubchem_%s.pdb", safeFile );
    UrlEncode( name, encoded, sizeof(encoded) );

    snprintf( url, sizeof(url),
              "https://%s/rest/pug/compound/name/%s/SDF?record_type=3d",
              "pubchem.ncbi.nlm.nih.gov", encoded );

#ifdef _WIN32
    snprintf( cmd, sizeof(cmd), "curl.exe -fsSL \"%s\" -o \"%s\"", url, sdfPath );
#else
    snprintf( cmd, sizeof(cmd), "curl -fsSL \"%s\" -o \"%s\"", url, sdfPath );
#endif

    if( system(cmd) != 0 || !ConvertSDFToPDB(sdfPath, pdbPath, name) )
    {   snprintf( CmdStatus, sizeof(CmdStatus), "Fant ikke 3D-struktur i PubChem for: %s", name );
        TransferImage();
        return 0;
    }

    ResetAll3DViews();
    strncpy( CurLine, "zap", MAXLINELEN - 1 );
    CurLine[MAXLINELEN - 1] = '\0';
    ExecuteCommand();

    snprintf( cmd, sizeof(cmd), "load \"%s\"", pdbPath );
    strncpy( CurLine, cmd, MAXLINELEN - 1 );
    CurLine[MAXLINELEN - 1] = '\0';
    ExecuteCommand();

    strncpy( CurLine, "wireframe 35", MAXLINELEN - 1 );
    CurLine[MAXLINELEN - 1] = '\0';
    ExecuteCommand();
    strncpy( CurLine, "spacefill 75", MAXLINELEN - 1 );
    CurLine[MAXLINELEN - 1] = '\0';
    ExecuteCommand();

    snprintf( CmdStatus, sizeof(CmdStatus), "PubChem 3D OK: %s", name );
    ReDrawFlag |= RFInitial | RFRefresh | RFColour;
    RefreshScreen();
    TransferImage();
    return 1;
}

void OpenPubChemDialog(void)
{
    const char *labels[8] = {
        "aspirin      - Acetylsalicylic acid (C9H8O4)",
        "caffeine     - Stimulant alkaloid (C8H10N4O2)",
        "glucose      - D-Glucose sugar (C6H12O6)",
        "ibuprofen    - Anti-inflammatory (C13H18O2)",
        "penicillin g - Beta-lactam antibiotic (C16H18N2O4S)",
        "adenine      - DNA/RNA nucleobase (C5H5N5)",
        "cholesterol  - Steroid lipid (C27H46O)",
        "nicotine     - Pyridine alkaloid (C10H14N2)"
    };
    const char *vals[8] = {
        "aspirin", "caffeine", "glucose", "ibuprofen",
        "penicillin g", "adenine", "cholesterol", "nicotine"
    };
    char choice[128] = "";
    if( !FBuffer ) CreateImage();
    if( RunNativeChoiceDialog( "Hent 3D-molekyl fra PubChem",
                               "Velg et kjent stoff eller skriv inn valgfritt kjemisk navn (engelsk):",
                               labels, vals, 8, "Eller skriv molekylnavn (f.eks. morphine, ethanol, taxol):",
                               "Hent 3D-molekyl", choice, sizeof(choice) ) )
    {   FetchPubChemByName( choice );
    }
}

void FetchAndLoadPDB(void)
{
    char pdbId[32] = "";
    char pdbPath[320];
    char url[512];
    char cmd[900];
    const char *labels[4] = {
        "4HHB - Human Deoxyhemoglobin (4 chains + Heme Fe)",
        "1BNA - B-DNA Double Helix Dodecamer",
        "1CRN - Crambin Plant Seed Protein (High Resolution)",
        "2POR - Porin Membrane Beta-Barrel Channel"
    };
    const char *vals[4] = { "4HHB", "1BNA", "1CRN", "2POR" };

    if( !FBuffer ) CreateImage();
    if( !RunNativeChoiceDialog( "Hent proteinstruktur fra RCSB PDB",
                               "Velg eksempel eller skriv inn 4-tegns PDB ID:",
                               labels, vals, 4, "PDB ID (f.eks. 4HHB, 1EMA, 6LU7):",
                               "Last ned PDB", pdbId, sizeof(pdbId) ) )
        return;

    {   char *dash = strstr( pdbId, " - " );
        if( dash ) *dash = '\0';
    }
    TrimStr( pdbId );
    if( !pdbId[0] ) return;

    MKDIR( "FetchedPDBs" );
    snprintf( pdbPath, sizeof(pdbPath), "FetchedPDBs/%s.pdb", pdbId );
    snprintf( url, sizeof(url), "https://%s/download/%s.pdb", "files.rcsb.org", pdbId );

#ifdef _WIN32
    snprintf( cmd, sizeof(cmd), "curl.exe -fsSL \"%s\" -o \"%s\"", url, pdbPath );
#else
    snprintf( cmd, sizeof(cmd), "curl -fsSL \"%s\" -o \"%s\"", url, pdbPath );
#endif

    if( system(cmd) == 0 )
    {   ResetAll3DViews();
        strncpy( CurLine, "zap", MAXLINELEN - 1 );
        CurLine[MAXLINELEN - 1] = '\0';
        ExecuteCommand();

        snprintf( cmd, sizeof(cmd), "load \"%s\"", pdbPath );
        RunRasMolCmd( cmd );
        ReDrawFlag |= RFInitial | RFRefresh | RFColour;
        RefreshScreen();
        TransferImage();
    } else
    {   snprintf( CmdStatus, sizeof(CmdStatus), "Kunne ikke laste ned PDB ID: %s", pdbId );
        TransferImage();
    }
}
