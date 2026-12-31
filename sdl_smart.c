#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include "sdl_gui.h"
extern char DataFileName[];
extern char DataFileName[];

extern int MainAtomCount;
extern int HetaAtomCount;
void GetInteractionCounts( int *hb, int *salt, int *metal );
void ToggleBindingPocket( double radiusAng );
int FetchPubChemByName( const char *rawName );
void OpenVseprDialog(void);

static int StrContainsCI( const char *haystack, const char *needle )
{
    size_t nlen;
    if( !haystack || !needle || !*needle ) return 0;
    nlen = strlen( needle );
    for( ; *haystack; haystack++ )
        if( !strncasecmp(haystack, needle, nlen) )
            return 1;
    return 0;
}

void RunSmartMoleculeDetective(void)
{
    char title[180];
    char sub[220];
    char line1[140], line2[140], line3[140], line4[140], line5[140], line6[140];
    const char *labels[6] = { line1, line2, line3, line4, line5, line6 };
    const char *vals[6]   = { "pocket", "hbonds", "chiral", "reset", "vsepr", "close" };
    char choice[32] = "";
    int isProtein = (MainAtomCount > 120);

    if( !Database )
    {   snprintf( CmdStatus, sizeof(CmdStatus), "Smart Detektiv: Last inn et molekyl forst (f.eks. 4HHB eller 'pubchem aspirin')" );
        return;
    }

    int CountHBond = 0, CountSalt = 0, CountMetal = 0;
    GetInteractionCounts( &CountHBond, &CountSalt, &CountMetal );

    snprintf( title, sizeof(title), "Smart Molecule Detective - %s",
              DataFileName[0] ? DataFileName : "Loaded Structure" );
    snprintf( sub, sizeof(sub), "Classification: %s | Main Atoms: %d | Hetero/Ligand Atoms: %d",
              isProtein ? "Macromolecule (Protein / Nucleic Acid)" : "Small Organic Molecule / Ligand",
              MainAtomCount, HetaAtomCount );

    if( isProtein )
    {   snprintf( line1, sizeof(line1), "[1] Active Site & Binding Pocket (5 A) -> Inspect %d hetero atoms", HetaAtomCount );
        snprintf( line2, sizeof(line2), "[2] Non-Covalent Network -> %d H-bonds, %d Salt Bridges, %d Metal bonds",
                  CountHBond, CountSalt, CountMetal );
        snprintf( line3, sizeof(line3), "[3] Chemical Groups & Chiral Centers -> Highlight polar/charged/chiral" );
        snprintf( line4, sizeof(line4), "[4] Reset Display -> Restore clean default protein view" );
        snprintf( line5, sizeof(line5), "[5] Open VSEPR 3D Geometry Lab -> Compare local coordination shapes" );
        snprintf( line6, sizeof(line6), "[6] Close Detective Report" );
    } else
    {   double estMW = (MainAtomCount + HetaAtomCount) * 12.6;
        snprintf( line1, sizeof(line1), "[1] Highlight Functional Groups & Chiral Centers (R/S scanner)" );
        snprintf( line2, sizeof(line2), "[2] Show Intramolecular H-Bonds (%d detected)", CountHBond );
        snprintf( line3, sizeof(line3), "[3] Drug-Likeness (Lipinski Est.): ~%.0f Da (%s)",
                  estMW, (estMW <= 500.0) ? "PASS (<500 Da)" : "HEAVY (>500 Da)" );
        snprintf( line4, sizeof(line4), "[4] Reset Display -> Restore Ball-and-Stick CPK view" );
        snprintf( line5, sizeof(line5), "[5] Open VSEPR 3D Geometry Lab -> Inspect sp/sp2/sp3 angles" );
        snprintf( line6, sizeof(line6), "[6] Close Detective Report" );
    }

    if( !FBuffer ) CreateImage();
    if( RunNativeChoiceDialog( title, sub, labels, vals, 6, NULL, "Execute Selected Action",
                               choice, sizeof(choice) ) )
    {   if( !strcmp(choice, "pocket") )
        {   if( isProtein ) ToggleBindingPocket( 5.0 );
            else RunRasMolCmd( "groups" );
        } else if( !strcmp(choice, "hbonds") )
            RunRasMolCmd( "hbonds on" );
        else if( !strcmp(choice, "chiral") )
            RunRasMolCmd( "groups chiral" );
        else if( !strcmp(choice, "reset") )
            RunRasMolCmd( "__RESET_DISPLAY__" );
        else if( !strcmp(choice, "vsepr") )
            OpenVseprDialog();
    }
}

/* Naturlig-språk-tolker for kommandolinjen (norsk & engelsk) */
int TryNaturalLanguageCommand( const char *raw )
{
    char buf[256];
    size_t len;

    if( !raw || !raw[0] ) return 0;
    strncpy( buf, raw, sizeof(buf) - 1 );
    buf[sizeof(buf) - 1] = '\0';
    len = strlen( buf );
    while( len > 0 && (buf[len-1] == '?' || buf[len-1] == '!' || isspace((unsigned char)buf[len-1])) )
        buf[--len] = '\0';
    if( !buf[0] ) return 0;

    /* 1. Analyse / diagnose */
    if( !strcasecmp(buf, "analyze") || !strcasecmp(buf, "analyse") || !strcasecmp(buf, "analyser") ||
        !strcasecmp(buf, "detect") || !strcasecmp(buf, "what is this") || !strcasecmp(buf, "hva er dette") )
    {   RunSmartMoleculeDetective();
        return 1;
    }

    /* 2. Aktivt sete / bindingslomme */
    if( StrContainsCI(buf, "active site") || StrContainsCI(buf, "aktivt sete") ||
        StrContainsCI(buf, "binding pocket") || StrContainsCI(buf, "bindingslomme") )
    {   ToggleBindingPocket( 5.0 );
        TransferImage();
        return 1;
    }

    /* 3. Finn spesifikt grunnstoff / ligand (f.eks. "find iron", "finn jern", "find heme", "find ligand") */
    if( !strncasecmp(buf, "find ", 5) || !strncasecmp(buf, "finn ", 5) )
    {   const char *target = buf + 5;
        while( *target == ' ' ) target++;
        if( !Database )
        {   snprintf( CmdStatus, sizeof(CmdStatus), "Last inn et molekyl forst for a soke etter '%s'", target );
            TransferImage();
            return 1;
        }
        RunRasMolCmd( "__RESET_DISPLAY__" );
        if( !strcasecmp(target, "iron") || !strcasecmp(target, "jern") || !strcasecmp(target, "fe") )
        {   strncpy( CurLine, "select iron", MAXLINELEN - 1 ); ExecuteCommand();
            strncpy( CurLine, "spacefill 160", MAXLINELEN - 1 ); ExecuteCommand();
            strncpy( CurLine, "color yellow", MAXLINELEN - 1 ); ExecuteCommand();
            strncpy( CurLine, "select all", MAXLINELEN - 1 ); ExecuteCommand();
            snprintf( CmdStatus, sizeof(CmdStatus), "Smart Sok: Jernioner (Fe) fremhevet i gult" );
        } else if( !strcasecmp(target, "heme") || !strcasecmp(target, "hem") || !strcasecmp(target, "ligand") )
        {   strncpy( CurLine, "select hetero and not water", MAXLINELEN - 1 ); ExecuteCommand();
            strncpy( CurLine, "wireframe 55", MAXLINELEN - 1 ); ExecuteCommand();
            strncpy( CurLine, "spacefill 110", MAXLINELEN - 1 ); ExecuteCommand();
            strncpy( CurLine, "color cpk", MAXLINELEN - 1 ); ExecuteCommand();
            strncpy( CurLine, "select all", MAXLINELEN - 1 ); ExecuteCommand();
            snprintf( CmdStatus, sizeof(CmdStatus), "Smart Sok: Ligander / hem-grupper fremhevet" );
        } else
        {   char sel[160];
            snprintf( sel, sizeof(sel), "select %s", target );
            strncpy( CurLine, sel, MAXLINELEN - 1 ); ExecuteCommand();
            strncpy( CurLine, "spacefill 130", MAXLINELEN - 1 ); ExecuteCommand();
            strncpy( CurLine, "color magenta", MAXLINELEN - 1 ); ExecuteCommand();
            strncpy( CurLine, "select all", MAXLINELEN - 1 ); ExecuteCommand();
            snprintf( CmdStatus, sizeof(CmdStatus), "Smart Sok: Fremhevet '%s' i magenta", target );
        }
        ReDrawFlag |= RFRefresh | RFColour;
        TransferImage();
        return 1;
    }

    /* 4. Bygg / hent molekyl ved naturlig navn (f.eks. "build caffeine", "lag aspirin", "hent glucose") */
    if( !strncasecmp(buf, "build ", 6) || !strncasecmp(buf, "lag ", 4) || !strncasecmp(buf, "hent ", 5) )
    {   const char *mol = strchr( buf, ' ' );
        if( mol )
        {   while( *mol == ' ' ) mol++;
            if( *mol )
            {   FetchPubChemByName( mol );
                return 1;
            }
        }
    }

    return 0;
}
