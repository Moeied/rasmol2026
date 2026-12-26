#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <stdint.h>
#include "sdl_gui.h"
#include "infile.h"
#include "transfor.h"
#include "render.h"

static int TokenizeCIFLine( char *line, char *tokens[], int maxTok )
{
    int count = 0;
    char *p = line;

    while( *p && count < maxTok )
    {   while( *p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' )
            p++;
        if( !*p || *p == '#' )
            break;

        if( *p == '\'' || *p == '"' )
        {   char q = *p++;
            tokens[count++] = p;
            while( *p && !(*p == q && (p[1] == ' ' || p[1] == '\t' || p[1] == '\r' || p[1] == '\n' || p[1] == '\0')) )
                p++;
            if( *p ) *p++ = '\0';
        } else
        {   tokens[count++] = p;
            while( *p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' )
                p++;
            if( *p ) *p++ = '\0';
        }
    }
    return count;
}

static int FindElementFromSymbol( const char *sym )
{
    static const char *syms[] = {
        "?",  "H",  "HE", "LI", "BE", "B",  "C",  "N",  "O",  "F",
        "NE", "NA", "MG", "AL", "SI", "P",  "S",  "CL", "AR", "K",
        "CA", "SC", "TI", "V",  "CR", "MN", "FE", "CO", "NI", "CU",
        "ZN", "GA", "GE", "AS", "SE", "BR", "KR", "RB", "SR", "Y",
        "ZR", "NB", "MO", "TC", "RU", "RH", "PD", "AG", "CD", "IN",
        "SN", "SB", "TE", "I",  "XE", "CS", "BA", "LA", "CE", "PR",
        "ND", "PM", "SM", "EU", "GD", "TB", "DY", "HO", "ER", "TM",
        "YB", "LU", "HF", "TA", "W",  "RE", "OS", "IR", "PT", "AU",
        "HG", "TL", "PB", "BI", "PO", "AT", "RN", "FR", "RA", "AC",
        "TH", "PA", "U",  "NP", "PU", "AM", "CM", "BK", "CF", "ES",
        "FM", "MD", "NO", "LR", "RF", "DB", "SG", "BH", "HS", "MT",
        "DS", "RG", "CN", "NH", "FL", "MC", "LV", "TS", "OG"
    };
    char clean[8];
    int i, j = 0;

    if( !sym ) return 6;
    for( i = 0; sym[i] && j < 3; i++ )
        if( isalpha((unsigned char)sym[i]) )
            clean[j++] = (char)toupper((unsigned char)sym[i]);
    clean[j] = '\0';

    for( i = 1; i <= 118; i++ )
        if( !strcmp(clean, syms[i]) )
            return i;
    return 6;
}

int LoadCIFFile( const char *filename )
{
    FILE *fp;
    static char line[2048];
    char *tokens[96];
    int inAtomLoop = 0;
    int colCount = 0;
    int colGroup = -1, colId = -1, colSym = -1, colAtomId = -1;
    int colComp = -1, colAsym = -1, colAuthAsym = -1;
    int colSeq = -1, colAuthSeq = -1;
    int colX = -1, colY = -1, colZ = -1, colB = -1, colModel = -1;

    char lastChainIdent[16] = "";
    int64_t lastSeqNo = -999999999LL;
    char lastComp[16] = "";
    int64_t loadedAtoms = 0;
    Long minX = 0, maxX = 0, minY = 0, maxY = 0, minZ = 0, maxZ = 0;

    fp = fopen( filename, "r" );
    if( !fp ) return False;

    /* Nullstill gammelt molekyl, pekere og malinger trygt via RasMols zap */
    ClearMeasurement();
    QAtom = (Atom __far*)NULL;
    QGroup = (Group __far*)NULL;
    QChain = (Chain __far*)NULL;
    RunRasMolCmd( "zap" );

    if( !Database )
    {   Database = (Molecule __far*)malloc( sizeof(Molecule) );
        if( !Database ) { fclose(fp); return False; }
        memset( Database, 0, sizeof(Molecule) );
    }

    strncpy( DataFileName, filename, 127 );
    DataFileName[127] = '\0';

    while( fgets(line, sizeof(line), fp) )
    {   char *p = line;
        while( *p == ' ' || *p == '\t' ) p++;
        if( !*p || *p == '#' || *p == '\r' || *p == '\n' )
            continue;

        if( !strncmp(p, "loop_", 5) )
        {   inAtomLoop = 0;
            colCount = 0;
            colGroup = colId = colSym = colAtomId = -1;
            colComp = colAsym = colAuthAsym = -1;
            colSeq = colAuthSeq = -1;
            colX = colY = colZ = colB = colModel = -1;
            continue;
        }

        if( !strncmp(p, "_atom_site.", 11) )
        {   char field[64];
            int k = 0;
            char *f = p + 11;
            inAtomLoop = 1;
            while( *f && !isspace((unsigned char)*f) && k < 63 )
                field[k++] = *f++;
            field[k] = '\0';

            if( !strcmp(field, "group_PDB") )         colGroup = colCount;
            else if( !strcmp(field, "id") )           colId = colCount;
            else if( !strcmp(field, "type_symbol") )  colSym = colCount;
            else if( !strcmp(field, "label_atom_id")) colAtomId = colCount;
            else if( !strcmp(field, "label_comp_id")) colComp = colCount;
            else if( !strcmp(field, "auth_comp_id") && colComp == -1 ) colComp = colCount;
            else if( !strcmp(field, "label_asym_id")) colAsym = colCount;
            else if( !strcmp(field, "auth_asym_id") ) colAuthAsym = colCount;
            else if( !strcmp(field, "auth_seq_id") )  colAuthSeq = colCount;
            else if( !strcmp(field, "label_seq_id") ) colSeq = colCount;
            else if( !strcmp(field, "Cartn_x") )      colX = colCount;
            else if( !strcmp(field, "Cartn_y") )      colY = colCount;
            else if( !strcmp(field, "Cartn_z") )      colZ = colCount;
            else if( !strcmp(field, "B_iso_or_equiv") ) colB = colCount;
            else if( !strcmp(field, "pdbx_PDB_model_num") ) colModel = colCount;

            colCount++;
            continue;
        }

        if( inAtomLoop && *p != '_' )
        {   int ntok = TokenizeCIFLine( p, tokens, 96 );
            int cIdx = (colAuthAsym >= 0) ? colAuthAsym : colAsym;
            int sIdx = (colAuthSeq >= 0) ? colAuthSeq : colSeq;
            const char *chStr, *compStr, *atomNameStr, *symStr;
            int64_t seqNo, serNo;
            double x, y, z, bfac = 0.0;
            int isHet = 0;
            Atom __far *aptr;

            if( ntok < colCount || colX < 0 || colY < 0 || colZ < 0 )
            {   inAtomLoop = 0;
                continue;
            }

            if( colModel >= 0 && atoi(tokens[colModel]) > 1 )
                continue;

            chStr = (cIdx >= 0) ? tokens[cIdx] : "A";
            compStr = (colComp >= 0) ? tokens[colComp] : "UNK";
            atomNameStr = (colAtomId >= 0) ? tokens[colAtomId] : "C";
            symStr = (colSym >= 0) ? tokens[colSym] : atomNameStr;
            seqNo = (sIdx >= 0 && tokens[sIdx][0] != '.') ? atoll(tokens[sIdx]) : 1;
            serNo = (colId >= 0) ? atoll(tokens[colId]) : (loadedAtoms + 1);
            x = atof( tokens[colX] );
            y = atof( tokens[colY] );
            z = atof( tokens[colZ] );
            if( colB >= 0 && tokens[colB][0] != '.' && tokens[colB][0] != '?' )
                bfac = atof( tokens[colB] );
            if( colGroup >= 0 && !strcmp(tokens[colGroup], "HETATM") )
                isHet = 1;

            if( !CurChain || strcmp(lastChainIdent, chStr) != 0 )
            {   char chShort[2];
                chShort[0] = chStr[0] ? chStr[0] : 'A';
                chShort[1] = '\0';
                CreateChain( chShort );
                strncpy( lastChainIdent, chStr, 15 );
                lastChainIdent[15] = '\0';
                CurGroup = NULL;
            }

            if( !CurGroup || seqNo != lastSeqNo || strcmp(lastComp, compStr) != 0 )
            {   char res3[4] = "   ";
                int rlen = (int)strlen( compStr );
                int r;
                for( r = 0; r < 3 && r < rlen; r++ )
                    res3[r] = compStr[r];
                CreateGroup( 8 );
                if( CurGroup )
                {   CurGroup->serno = seqNo;
                    CurGroup->refno = FindResNo( res3 );
                }
                lastSeqNo = seqNo;
                strncpy( lastComp, compStr, 15 );
                lastComp[15] = '\0';
            }

            aptr = CreateAtom();
            if( aptr )
            {   char el4[5] = "    ";
                int alen = (int)strlen( atomNameStr );
                int k;
                if( alen < 4 && strlen(symStr) == 1 )
                {   el4[0] = ' ';
                    for( k = 0; k < alen && k < 3; k++ ) el4[k + 1] = atomNameStr[k];
                } else
                {   for( k = 0; k < alen && k < 4; k++ ) el4[k] = atomNameStr[k];
                }
                aptr->serno  = serNo;
                aptr->refno  = NewAtomType( el4 );
                aptr->elemno = FindElementFromSymbol( symStr );
                aptr->xorg   = (Long)(x * 250.0);
                aptr->yorg   = (Long)(y * 250.0);
                aptr->zorg   = (Long)(z * 250.0);
                aptr->temp   = (short)(bfac * 100.0);
                aptr->flag   = SelectFlag | (isHet ? HeteroFlag : 0);
                ProcessAtom( aptr );

                if( loadedAtoms == 0 )
                {   minX = maxX = aptr->xorg;
                    minY = maxY = aptr->yorg;
                    minZ = maxZ = aptr->zorg;
                } else
                {   if( aptr->xorg < minX ) minX = aptr->xorg;
                    if( aptr->xorg > maxX ) maxX = aptr->xorg;
                    if( aptr->yorg < minY ) minY = aptr->yorg;
                    if( aptr->yorg > maxY ) maxY = aptr->yorg;
                    if( aptr->zorg < minZ ) minZ = aptr->zorg;
                    if( aptr->zorg > maxZ ) maxZ = aptr->zorg;
                }
                loadedAtoms++;
            }
        }
    }

    fclose( fp );
    if( loadedAtoms == 0 )
        return False;

    {
        Long midX = (minX + maxX) / 2;
        Long midY = (minY + maxY) / 2;
        Long midZ = (minZ + maxZ) / 2;
        Chain __far *ch;
        Group __far *gr;
        Atom __far *ap;
        for( ch = Database->clist; ch; ch = ch->cnext )
            for( gr = ch->glist; gr; gr = gr->gnext )
                for( ap = gr->alist; ap; ap = ap->anext )
                {   ap->xorg -= midX;
                    ap->yorg -= midY;
                    ap->zorg -= midZ;
                }
        MinX = minX - midX; MaxX = maxX - midX;
        MinY = minY - midY; MaxY = maxY - midY;
        MinZ = minZ - midZ; MaxZ = maxZ - midZ;
        CenX = 0; CenY = 0; CenZ = 0;
    }

    {   int d;
        for( d = 0; d < 8; d++ ) DialValue[d] = 0.0;
    }
    CreateMoleculeBonds( True, False );
    InitialTransform();
    ReDrawFlag |= RFRefresh | RFInitial;
    RunRasMolCmd( "select all" );
    RunRasMolCmd( "wireframe on" );
    RunRasMolCmd( "color cpk" );
    ReDrawFlag = RFRefresh | RFInitial;
    RefreshScreen();
    return True;
}
