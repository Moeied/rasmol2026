#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include "sdl_gui.h"
extern int ReactionViewActive;

int EnzymeViewActive = 0;
double EnzymePhase = 0.0;
double EnzymeZoom = 1.0;
double EnzymeRotX = 0.25;
double EnzymeRotY = 0.0;
int EnzymePaused = 0;

/* 0=PDB/CIF fra minnet, 1=Sukrase, 2=Karbonanhydrase, 3=Katalase, 4=Syntase, 5=Inhibitor */
static int EnzymeMode = 1;
static char EnzymeTitle[160] = "Sucrase (E + S -> ES -> E + P)";

#define MAX_ENZ_PTS 1800
typedef struct {
    double x, y, z;
    Pixel col;
    int isActiveSite;
    int radius;
} EnzProteinPt;

static EnzProteinPt EnzPts[MAX_ENZ_PTS];
static int NumEnzPts = 0;
static double ActiveSiteX = 0.0, ActiveSiteY = 0.0, ActiveSiteZ = 0.0;
static double ApproachDirX = 0.0, ApproachDirY = -1.0, ApproachDirZ = 0.25;

/* Analyserer innlastet PDB/CIF i Database og finner aktivt sete automatisk */
static int ExtractActiveSiteFromDatabase(void)
{
    Chain __far *ch;
    Group __far *gr;
    Atom __far *ap;
    double protX = 0.0, protY = 0.0, protZ = 0.0;
    long protN = 0;
    double hetX = 0.0, hetY = 0.0, hetZ = 0.0;
    long hetN = 0;
    double catX = 0.0, catY = 0.0, catZ = 0.0;
    long catN = 0;
    double maxR = 1.0;
    int step = 1;
    long totalAtoms = 0;

    NumEnzPts = 0;
    if( !Database || !Database->clist )
        return 0;

    /* 1. Finn tyngdepunkt for protein, bundne ligander (HETATM != HOH) og katalytiske rester */
    for( ch = Database->clist; ch; ch = ch->cnext )
    {   for( gr = ch->glist; gr; gr = gr->gnext )
        {   const char *resName = Residue[gr->refno];
            int isWater = (!strncmp(resName, "HOH", 3) || !strncmp(resName, "WAT", 3));
            int isCatalytic = (!strncmp(resName, "HIS", 3) || !strncmp(resName, "ASP", 3) ||
                               !strncmp(resName, "SER", 3) || !strncmp(resName, "GLU", 3) ||
                               !strncmp(resName, "CYS", 3));
            for( ap = gr->alist; ap; ap = ap->anext )
            {   double ax = (double)ap->xorg / 250.0;
                double ay = (double)ap->yorg / 250.0;
                double az = (double)ap->zorg / 250.0;
                totalAtoms++;
                if( ap->flag & HeteroFlag )
                {   if( !isWater )
                    {   hetX += ax; hetY += ay; hetZ += az;
                        hetN++;
                    }
                } else
                {   protX += ax; protY += ay; protZ += az;
                    protN++;
                    if( isCatalytic )
                    {   catX += ax; catY += ay; catZ += az;
                        catN++;
                    }
                }
            }
        }
    }

    if( protN == 0 && hetN == 0 )
        return 0;

    if( protN > 0 )
    {   protX /= (double)protN;
        protY /= (double)protN;
        protZ /= (double)protN;
    }

    /* Aktivt sete: prioriter bundet ligand/kofaktor (HETATM), deretter katalytiske rester */
    if( hetN > 0 )
    {   ActiveSiteX = hetX / (double)hetN;
        ActiveSiteY = hetY / (double)hetN;
        ActiveSiteZ = hetZ / (double)hetN;
    } else if( catN > 0 )
    {   ActiveSiteX = catX / (double)catN;
        ActiveSiteY = catY / (double)catN;
        ActiveSiteZ = catZ / (double)catN;
    } else
    {   ActiveSiteX = protX;
        ActiveSiteY = protY - 8.0;
        ActiveSiteZ = protZ;
    }

    /* Beregn maksimal radius for normalisering til 3D-lerretet */
    for( ch = Database->clist; ch; ch = ch->cnext )
        for( gr = ch->glist; gr; gr = gr->gnext )
            for( ap = gr->alist; ap; ap = ap->anext )
            {   double dx = ((double)ap->xorg / 250.0) - protX;
                double dy = ((double)ap->yorg / 250.0) - protY;
                double dz = ((double)ap->zorg / 250.0) - protZ;
                double r = sqrt( dx * dx + dy * dy + dz * dz );
                if( r > maxR ) maxR = r;
            }

    double norm = 175.0 / maxR;
    ActiveSiteX = (ActiveSiteX - protX) * norm;
    ActiveSiteY = (ActiveSiteY - protY) * norm;
    ActiveSiteZ = (ActiveSiteZ - protZ) * norm;

    /* Innfallsvinkel for substrat: utover fra proteinets senter gjennom det aktive setet */
    {   double len = sqrt( ActiveSiteX * ActiveSiteX + ActiveSiteY * ActiveSiteY + ActiveSiteZ * ActiveSiteZ );
        if( len > 5.0 )
        {   ApproachDirX = ActiveSiteX / len;
            ApproachDirY = ActiveSiteY / len;
            ApproachDirZ = ActiveSiteZ / len;
        } else
        {   ApproachDirX = 0.0;
            ApproachDirY = -1.0;
            ApproachDirZ = 0.25;
        }
    }

    if( totalAtoms > MAX_ENZ_PTS )
        step = (int)(totalAtoms / MAX_ENZ_PTS) + 1;

    long idx = 0;
    for( ch = Database->clist; ch; ch = ch->cnext )
    {   for( gr = ch->glist; gr; gr = gr->gnext )
        {   const char *resName = Residue[gr->refno];
            int isWater = (!strncmp(resName, "HOH", 3) || !strncmp(resName, "WAT", 3));
            if( isWater ) continue;
            for( ap = gr->alist; ap; ap = ap->anext )
            {   idx++;
                if( (idx % step) != 0 ) continue;
                if( NumEnzPts >= MAX_ENZ_PTS ) break;

                double px = (((double)ap->xorg / 250.0) - protX) * norm;
                double py = (((double)ap->yorg / 250.0) - protY) * norm;
                double pz = (((double)ap->zorg / 250.0) - protZ) * norm;

                double adx = px - ActiveSiteX;
                double ady = py - ActiveSiteY;
                double adz = pz - ActiveSiteZ;
                double distAct = sqrt( adx * adx + ady * ady + adz * adz );

                /* Lag en liten apning rett i aktivt sete slik at substratet kan entre */
                if( (ap->flag & HeteroFlag) && distAct < 26.0 )
                    continue;

                EnzPts[NumEnzPts].x = px;
                EnzPts[NumEnzPts].y = py;
                EnzPts[NumEnzPts].z = pz;
                if( distAct < 42.0 )
                {   EnzPts[NumEnzPts].isActiveSite = 1;
                    EnzPts[NumEnzPts].col = 0x00F59E0B; /* Gyllent aktivt sete */
                    EnzPts[NumEnzPts].radius = 6;
                } else
                {   EnzPts[NumEnzPts].isActiveSite = 0;
                    EnzPts[NumEnzPts].col = 0x00475569; /* Dempet protein-bakgrunn */
                    EnzPts[NumEnzPts].radius = 4;
                }
                NumEnzPts++;
            }
        }
    }
    return (NumEnzPts > 0);
}

static void AddEnzPoint( double x, double y, double z, Pixel col, int isAct, int rad )
{
    if( NumEnzPts >= MAX_ENZ_PTS ) return;
    EnzPts[NumEnzPts].x = x;
    EnzPts[NumEnzPts].y = y;
    EnzPts[NumEnzPts].z = z;
    EnzPts[NumEnzPts].col = col;
    EnzPts[NumEnzPts].isActiveSite = isAct;
    EnzPts[NumEnzPts].radius = rad;
    NumEnzPts++;
}

static void BuildPresetEnzymePocket( int mode )
{
    int i, j, k;
    NumEnzPts = 0;
    ActiveSiteX = 0.0;
    ActiveSiteY = -12.0;
    ActiveSiteZ = 0.0;
    ApproachDirX = 0.0;
    ApproachDirY = -1.0;
    ApproachDirZ = 0.15;

    if( mode == 2 )
    {   /* Karbonanhydrase: Dyp kjegleformet trakt med Zn2+ og 3 His-koordinater i bunnen */
        for( i = 0; i < 14; i++ )
        {   double h = (double)i / 13.0; /* 0 (bunn) -> 1 (topp) */
            double py = 95.0 - h * 115.0;
            double ringR = 42.0 + h * 88.0;
            int nPts = 14 + i;
            for( j = 0; j < nPts; j++ )
            {   double a = (6.2831853 * j) / (double)nPts;
                /* Lag apning pa forsiden/toppen slik at vi ser rett inn pa Zn2+ */
                if( h > 0.35 && sin(a) < -0.35 ) continue;
                int inSite = (h < 0.38);
                AddEnzPoint( cos(a) * ringR, py, sin(a) * ringR * 0.75,
                             inSite ? 0x00C084FC : 0x001E3A8A, inSite ? 1 : 0, inSite ? 8 : 10 );
            }
        }
        /* Sentralt Zn2+-ion i aktivt sete */
        AddEnzPoint( 0.0, 22.0, 0.0, 0x00E879F9, 2, 15 );
    } else if( mode == 3 )
    {   /* Katalase: Fire-lobet tetramer (kloverblad) med flat Heme-Fe3+ porfyrinring */
        double lobeX[4] = { -88.0,  88.0, -76.0,  76.0 };
        double lobeY[4] = { -18.0, -18.0,  86.0,  86.0 };
        double lobeR[4] = {  56.0,  56.0,  52.0,  52.0 };
        for( k = 0; k < 4; k++ )
        {   for( i = 0; i < 65; i++ )
            {   double phi = acos( 1.0 - 2.0 * ((i + 0.5) / 65.0) );
                double th  = 2.39996 * i;
                double px = lobeX[k] + sin(phi) * cos(th) * lobeR[k];
                double py = lobeY[k] + cos(phi) * lobeR[k];
                double pz = sin(phi) * sin(th) * lobeR[k] * 0.7;
                double dSite = sqrt( px * px + (py + 12.0) * (py + 12.0) );
                int inSite = (dSite < 52.0);
                AddEnzPoint( px, py, pz, inSite ? 0x00FB923C : 0x007F1D1D, inSite ? 1 : 0, inSite ? 8 : 10 );
            }
        }
        /* Plan Heme-ring + sentralt Fe3+-ion */
        for( j = 0; j < 12; j++ )
        {   double a = (6.2831853 * j) / 12.0;
            AddEnzPoint( cos(a) * 28.0, 16.0, sin(a) * 28.0, 0x00F97316, 1, 6 );
        }
        AddEnzPoint( 0.0, 16.0, 0.0, 0x00EF4444, 2, 15 );
    } else if( mode == 4 )
    {   /* Syntase: Solid base med to lange, leddelte klypearmer som lukker seg innover */
        for( i = 0; i < 120; i++ )
        {   double u = -1.0 + (2.0 * i) / 119.0;
            double zOff = ((i % 7) - 3) * 14.0;
            AddEnzPoint( u * 95.0, 95.0 + fabs(u) * 18.0, zOff, 0x00064E3B, 0, 11 );
        }
        /* Venstre og hoyre klypearm */
        for( k = 0; k < 2; k++ )
        {   double side = (k == 0) ? -1.0 : 1.0;
            for( i = 0; i < 16; i++ )
            {   double t = (double)i / 15.0; /* 0 (base) -> 1 (klypespiss) */
                double px = side * (95.0 - sin(t * 2.2) * 52.0);
                double py = 95.0 - t * 148.0;
                for( j = -2; j <= 2; j++ )
                {   int inTip = (t > 0.55);
                    AddEnzPoint( px, py, j * 14.0, inTip ? 0x0034D399 : 0x00047857, inTip ? 1 : 0, inTip ? 9 : 11 );
                }
            }
        }
    } else if( mode == 5 )
    {   /* Kompetitiv hemmer: Skarp V-formet reseptorkloft med rode laseankre */
        for( i = 0; i < 24; i++ )
        {   double u = -1.0 + (2.0 * i) / 23.0;
            double px = u * 135.0;
            double py = 105.0 - fabs(u) * 145.0;
            for( j = -3; j <= 3; j++ )
            {   int inCleft = (fabs(u) < 0.42);
                AddEnzPoint( px, py, j * 15.0, inCleft ? 0x00F43F5E : 0x003B2F4A, inCleft ? 1 : 0, inCleft ? 9 : 11 );
            }
        }
    } else
    {   /* Sukrase (mode 1): To tydelig adskilte kuleformede domener (bilobed hydrolase) */
        double domX[2] = { -74.0, 74.0 };
        for( k = 0; k < 2; k++ )
        {   for( i = 0; i < 110; i++ )
            {   double phi = acos( 1.0 - 2.0 * ((i + 0.5) / 110.0) );
                double th  = 2.39996 * i;
                double px = domX[k] + sin(phi) * cos(th) * 66.0;
                double py = 18.0 + cos(phi) * 76.0;
                double pz = sin(phi) * sin(th) * 58.0;
                int inCleft = (fabs(px) < 42.0 && py < 30.0);
                AddEnzPoint( px, py, pz, inCleft ? 0x00F59E0B : 0x001E3A4C, inCleft ? 1 : 0, inCleft ? 9 : 11 );
            }
        }
        /* Hengselbro nederst mellom domenene */
        for( i = -6; i <= 6; i++ )
            for( j = -2; j <= 2; j++ )
                AddEnzPoint( i * 8.0, 86.0, j * 12.0, 0x000F172A, 0, 10 );
    }
}

int StartEnzymeSimulation( const char *arg )
{
    char clean[128] = "";
    int i, j = 0;
    if( arg )
    {   for( i = 0; arg[i] && j < 120; i++ )
            if( !isspace((unsigned char)arg[i]) )
                clean[j++] = (char)tolower((unsigned char)arg[i]);
    }
    clean[j] = '\0';

    if( !strcmp(clean, "current") || !strcmp(clean, "pdb") || !strcmp(clean, "cif") )
    {   if( ExtractActiveSiteFromDatabase() )
        {   EnzymeMode = 0;
            snprintf( EnzymeTitle, sizeof(EnzymeTitle), "PDB/CIF Enzyme: %s",
                      DataFileName[0] ? DataFileName : "Loaded Structure" );
        } else
        {   EnzymeMode = 1;
            BuildPresetEnzymePocket( 1 );
            snprintf( EnzymeTitle, sizeof(EnzymeTitle), "%s", TR(126) );
        }
    } else if( strstr(clean, "carb") || !strcmp(clean, "2") )
    {   EnzymeMode = 2;
        BuildPresetEnzymePocket( 2 );
        snprintf( EnzymeTitle, sizeof(EnzymeTitle), "%s", TR(127) );
    } else if( strstr(clean, "cata") || !strcmp(clean, "3") )
    {   EnzymeMode = 3;
        BuildPresetEnzymePocket( 3 );
        snprintf( EnzymeTitle, sizeof(EnzymeTitle), "%s", TR(128) );
    } else if( strstr(clean, "synt") || !strcmp(clean, "4") )
    {   EnzymeMode = 4;
        BuildPresetEnzymePocket( 4 );
        snprintf( EnzymeTitle, sizeof(EnzymeTitle), "Synthase (A + B -> A-B + H2O)" );
    } else if( strstr(clean, "inhib") || !strcmp(clean, "5") )
    {   EnzymeMode = 5;
        BuildPresetEnzymePocket( 5 );
        snprintf( EnzymeTitle, sizeof(EnzymeTitle), "%s", TR(124) );
    } else
    {   EnzymeMode = 1;
        BuildPresetEnzymePocket( 1 );
        snprintf( EnzymeTitle, sizeof(EnzymeTitle), "%s", TR(126) );
    }

    EnzymePhase = 0.0;
    EnzymeZoom = 1.0;
    EnzymeRotX = 0.24;
    EnzymeRotY = 0.0;
    EnzymePaused = 0;
    ReactionViewActive = 0;
    NucleusViewActive = 0;
    AtomViewActive = 0;
    EnzymeViewActive = 1;
    ActiveMenu = -1;

    snprintf( CmdStatus, sizeof(CmdStatus), "%s: %s", TR(117), EnzymeTitle );
    return 1;
}

void OpenEnzymeDialog(void)
{
    FILE *fp = NULL;
    char scriptPath[600];
    char choice[128] = "";
    char cmd[800];
    const char *lf = (NumLangFiles > 0) ? LangFileNames[CurrentLangIdx] : "english.lang";

    GetHelpScriptPath( scriptPath, sizeof(scriptPath) );
#ifdef _WIN32
    snprintf( cmd, sizeof(cmd), "python \"%s\" --enzyme-builder --lang \"%s\"", scriptPath, lf );
#else
    snprintf( cmd, sizeof(cmd), "python3 \"%s\" --enzyme-builder --lang \"%s\"", scriptPath, lf );
#endif

    fp = popen( cmd, "r" );
    if( fp )
    {   if( fgets(choice, sizeof(choice), fp) )
        {   size_t l = strlen(choice);
            while( l > 0 && (choice[l-1] == '\n' || choice[l-1] == '\r') )
                choice[--l] = '\0';
        }
        pclose( fp );
    }

    if( GuiWindow )
        SDL_RaiseWindow( GuiWindow );

    if( choice[0] != '\0' )
    {   StartEnzymeSimulation( choice );
        TransferImage();
    }
}

static void ProjectEnz3D( double x, double y, double z, int cx, int cy, double scale,
                          int *sx, int *sy, double *depth )
{
    double cy_rot = cos(EnzymeRotY), sy_rot = sin(EnzymeRotY);
    double cx_rot = cos(EnzymeRotX), sx_rot = sin(EnzymeRotX);
    double x1 = x * cy_rot + z * sy_rot;
    double z1 = -x * sy_rot + z * cy_rot;
    double y2 = y * cx_rot - z1 * sx_rot;
    double z2 = y * sx_rot + z1 * cx_rot;
    double persp = 680.0 / (680.0 + z2);

    *sx = cx + (int)(x1 * scale * persp);
    *sy = cy + (int)(y2 * scale * persp);
    *depth = z2;
}

static void DrawEnzSphere( int cx, int cy, int rad, Pixel baseCol )
{
    int dy, dx;
    int br = (baseCol >> 16) & 0xFF;
    int bg = (baseCol >> 8)  & 0xFF;
    int bb =  baseCol        & 0xFF;
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int r2 = rad * rad;

    if( rad < 2 ) rad = 2;
    for( dy = -rad; dy <= rad; dy++ )
    {   int py = cy + dy;
        Pixel *row;
        if( py < topY || py >= botY ) continue;
        row = FBuffer + (Long)py * XRange;
        for( dx = -rad; dx <= rad; dx++ )
        {   int px = cx + dx;
            int d2 = dx * dx + dy * dy;
            double nx, ny, nz, diff, spec;
            int r, g, b;
            if( px < 0 || px >= XRange || d2 > r2 ) continue;
            nx = (double)dx / (double)rad;
            ny = (double)dy / (double)rad;
            nz = sqrt( fmax(0.0, 1.0 - (nx * nx + ny * ny)) );
            diff = fmax( 0.20, -0.45 * nx - 0.55 * ny + 0.70 * nz );
            spec = pow( fmax(0.0, -0.40 * nx - 0.50 * ny + 0.77 * nz), 16.0 );
            r = (int)fmin( 255.0, br * diff + 190.0 * spec );
            g = (int)fmin( 255.0, bg * diff + 190.0 * spec );
            b = (int)fmin( 255.0, bb * diff + 190.0 * spec );
            row[px] = ((Pixel)r << 16) | ((Pixel)g << 8) | (Pixel)b;
        }
    }
}

static void DrawBondSegment( int x1, int y1, int x2, int y2, Pixel col, int dashed )
{
    int s;
    for( s = 0; s <= 28; s++ )
    {   double f = (double)s / 28.0;
        int px, py;
        if( dashed && (s % 4) >= 2 ) continue;
        px = x1 + (int)((x2 - x1) * f);
        py = y1 + (int)((y2 - y1) * f);
        FillRectBuffer( px - 1, py - 1, 3, 3, col );
    }
}


/* Tegner et atom med kjerne (protoner/noytroner), skallring og roterende valenselektroner */
static void DrawEnzAtomDetail( double wx, double wy, double wz, int cx, int cy, double scale,
                               int protons, int neutrons, int valence, double radiusScale,
                               Pixel shellTint, const char *label )
{
    int sx, sy, a, j;
    double depth;
    int nucR = (int)((6.0 + sqrt((double)protons) * 2.6) * scale * radiusScale);
    int shellR = (int)((22.0 + (protons > 2 ? 10.0 : 0.0)) * scale * radiusScale);
    int totNuc = protons + neutrons;

    ProjectEnz3D( wx, wy, wz, cx, cy, scale, &sx, &sy, &depth );

    /* Elektronskall-ring */
    for( a = 0; a < 48; a++ )
    {   double ang = (6.2831853 * a) / 48.0;
        int ex = sx + (int)(cos(ang) * shellR);
        int ey = sy + (int)(sin(ang) * shellR * 0.85);
        FillRectBuffer( ex, ey, 1, 1, shellTint );
    }

    /* Atomkjerne (protoner i rodt, noytroner i blatt) */
    if( totNuc > 16 ) totNuc = 16;
    for( j = 0; j < totNuc; j++ )
    {   double phi = j * 2.39996 + EnzymePhase * 0.8;
        double rr = (totNuc == 1) ? 0.0 : (nucR * 0.45 * sqrt((double)j / (double)totNuc));
        int nx = sx + (int)(cos(phi) * rr);
        int ny = sy + (int)(sin(phi) * rr);
        Pixel ncol = (j % 2 == 0) ? 0x00EF4444 : 0x003B82F6;
        DrawEnzSphere( nx, ny, (int)fmax(2.5, nucR * 0.42), ncol );
    }

    /* Roterende valenselektroner */
    for( j = 0; j < valence; j++ )
    {   double orbAng = EnzymePhase * 2.8 + (6.2831853 * j) / (double)valence;
        double ex = wx + cos(orbAng) * 26.0 * radiusScale;
        double ey = wy + sin(orbAng) * 22.0 * radiusScale;
        double ez = wz + sin(orbAng * 1.4) * 16.0 * radiusScale;
        int esx, esy;
        double ed;
        ProjectEnz3D( ex, ey, ez, cx, cy, scale, &esx, &esy, &ed );
        DrawEnzSphere( esx, esy, (int)fmax(2.5, 3.3 * scale * radiusScale), 0x0038BDF8 );
    }

    if( label && label[0] )
    {   SetFontSize( 10 );
        DrawBoldText( sx - 12, sy - shellR - 14, label, 4 );
    }
}

/* Tegner delte/reagerende katalytiske elektroner i 8-tallsbane mellom to 3D-punkter */
static void DrawCatalyticElectronPair( double x1, double y1, double z1,
                                       double x2, double y2, double z2,
                                       int cx, int cy, double scale, double strength )
{
    int pair;
    double mx = (x1 + x2) * 0.5;
    double my = (y1 + y2) * 0.5;
    double mz = (z1 + z2) * 0.5;
    double dx = x2 - x1;
    double dy = y2 - y1;
    double dz = z2 - z1;

    if( strength <= 0.05 ) return;
    for( pair = 0; pair < 2; pair++ )
    {   double ph = EnzymePhase * 3.6 + pair * 3.14159265;
        double along = sin(ph) * 0.48 * strength;
        double perp  = sin(2.0 * ph) * 15.0 * strength;
        double ex = mx + dx * along;
        double ey = my + dy * along + perp;
        double ez = mz + dz * along + cos(ph) * 12.0 * strength;
        int esx, esy;
        double ed;
        ProjectEnz3D( ex, ey, ez, cx, cy, scale, &esx, &esy, &ed );
        DrawEnzSphere( esx, esy, (int)fmax(3.0, 4.2 * scale), 0x00FACC15 );
    }
}

void DrawEnzymeSimulator(void)
{
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int cx = XRange / 2;
    int cy = (topY + botY) / 2 + 10;
    double scale = (fmin(XRange, botY - topY) / 460.0) * EnzymeZoom;
    double cyc = fmod( EnzymePhase, 20.0 ) / 20.0;
    int phaseIdx;
    double fitClamp = 0.0;
    double subDist = 0.0;
    double splitSep = 0.0;
    int converted = 0;
    int i;

    FillRectBuffer( 0, topY, XRange, botY - topY, 0x00080F1E );

    if( cyc < 0.28 )
    {   double u = cyc / 0.28;
        u = u * u * (3.0 - 2.0 * u);
        phaseIdx = 1;
        subDist = 175.0 * (1.0 - u);
        fitClamp = 0.0;
        splitSep = 0.0;
        converted = 0;
    } else if( cyc < 0.54 )
    {   double u = (cyc - 0.28) / 0.26;
        phaseIdx = 2;
        subDist = 0.0;
        fitClamp = sin( u * 3.14159265 );
        splitSep = u * 8.0;
        converted = (u > 0.65) ? 1 : 0;
    } else if( cyc < 0.76 )
    {   double u = (cyc - 0.54) / 0.22;
        phaseIdx = 3;
        subDist = 0.0;
        fitClamp = (1.0 - u) * 0.45;
        splitSep = 8.0 + u * 26.0;
        converted = 1;
    } else
    {   double u = (cyc - 0.76) / 0.24;
        u = u * u;
        phaseIdx = 4;
        subDist = u * 185.0;
        fitClamp = 0.0;
        splitSep = 34.0 + u * 85.0;
        converted = 1;
    }

    for( i = 0; i < NumEnzPts; i++ )
    {   double px = EnzPts[i].x;
        double py = EnzPts[i].y;
        double pz = EnzPts[i].z;
        int sx, sy, rad;
        double depth;

        if( EnzPts[i].isActiveSite == 1 && fitClamp > 0.01 )
        {   px += (ActiveSiteX - px) * (0.20 * fitClamp);
            py += (ActiveSiteY - py) * (0.20 * fitClamp);
            pz += (ActiveSiteZ - pz) * (0.20 * fitClamp);
        }

        ProjectEnz3D( px, py, pz, cx, cy, scale, &sx, &sy, &depth );
        rad = (int)(EnzPts[i].radius * scale * (680.0 / (680.0 + depth)));
        DrawEnzSphere( sx, sy, rad, EnzPts[i].col );
    }
    {   double bx = ActiveSiteX + ApproachDirX * subDist;
        double by = ActiveSiteY + ApproachDirY * subDist;
        double bz = ActiveSiteZ + ApproachDirZ * subDist;

        double perpX = 1.0, perpY = 0.0, perpZ = 0.0;
        if( fabs(ApproachDirX) > 0.8 ) { perpX = 0.0; perpY = 1.0; }

        double c1x = ActiveSiteX - perpX * 26.0 + (bx - ActiveSiteX) * 0.12 * fitClamp;
        double c1y = ActiveSiteY + 14.0 - (10.0 * fitClamp);
        double c1z = ActiveSiteZ - perpZ * 26.0;

        double c2x = ActiveSiteX + perpX * 26.0 + (bx - ActiveSiteX) * 0.12 * fitClamp;
        double c2y = ActiveSiteY + 14.0 - (10.0 * fitClamp);
        double c2z = ActiveSiteZ + perpZ * 26.0;

        const char *cat1Lbl = (EnzymeMode == 2) ? "His94" : (EnzymeMode == 3) ? "His75" : "Asp/Cat1";
        const char *cat2Lbl = (EnzymeMode == 2) ? "Zn2+"  : (EnzymeMode == 3) ? "Fe3+"  : "Glu/Cat2";
        int cat2Z = (EnzymeMode == 2) ? 30 : (EnzymeMode == 3) ? 26 : 8;
        int cat2N = (EnzymeMode == 2) ? 35 : (EnzymeMode == 3) ? 30 : 8;

        DrawEnzAtomDetail( c1x, c1y, c1z, cx, cy, scale, 7, 7, 5, 0.70, 0x0078350F, cat1Lbl );
        DrawEnzAtomDetail( c2x, c2y, c2z, cx, cy, scale, cat2Z, cat2N, 6, 0.74, 0x0078350F, cat2Lbl );

        if( EnzymeMode == 5 )
        {   double inhDist = (cyc < 0.70) ? (120.0 * fmax(0.0, 1.0 - cyc * 4.0)) : ((cyc - 0.70) * 400.0);
            double ix = ActiveSiteX + ApproachDirX * inhDist;
            double iy = ActiveSiteY + ApproachDirY * inhDist;
            double iz = ActiveSiteZ + ApproachDirZ * inhDist;
            double lockStrength = (inhDist < 28.0) ? 1.0 : 0.0;
            double bounce = 64.0 + fabs(sin(cyc * 9.42)) * 85.0;
            double sx1 = ActiveSiteX + ApproachDirX * bounce + 18.0;
            double sy1 = ActiveSiteY + ApproachDirY * bounce;
            double sz1 = ActiveSiteZ + ApproachDirZ * bounce;

            DrawEnzAtomDetail( ix - perpX * 14.0, iy, iz, cx, cy, scale, 6, 6, 4, 0.85, 0x00991B1B, "Inh(C)" );
            DrawEnzAtomDetail( ix + perpX * 14.0, iy, iz, cx, cy, scale, 17, 18, 7, 0.85, 0x00991B1B, "Inh(Cl)" );
            DrawCatalyticElectronPair( c1x, c1y, c1z, ix - perpX * 14.0, iy, iz, cx, cy, scale, lockStrength );
            DrawCatalyticElectronPair( c2x, c2y, c2z, ix + perpX * 14.0, iy, iz, cx, cy, scale, lockStrength );
            DrawEnzAtomDetail( sx1 - 12.0, sy1, sz1, cx, cy, scale, 6, 6, 4, 0.80, 0x001E3A8A, "Sub(C)" );
            DrawEnzAtomDetail( sx1 + 12.0, sy1, sz1, cx, cy, scale, 8, 8, 6, 0.80, 0x001E3A8A, "Sub(O)" );
        } else if( EnzymeMode == 2 )
        {   double p1x = bx - perpX * (18.0 + splitSep * 0.55);
            double p1y = by - perpY * (18.0 + splitSep * 0.55);
            double p1z = bz - perpZ * (18.0 + splitSep * 0.55);
            double p2x = bx + perpX * (22.0 + splitSep * 0.65);
            double p2y = by + perpY * (22.0 + splitSep * 0.65);
            double p2z = bz + perpZ * (22.0 + splitSep * 0.65);
            double catReact = (phaseIdx == 2) ? 1.0 : (phaseIdx == 3) ? 0.55 : 0.0;

            DrawCatalyticElectronPair( c2x, c2y, c2z, p1x, p1y, p1z, cx, cy, scale, catReact );
            DrawCatalyticElectronPair( c1x, c1y, c1z, p2x, p2y, p2z, cx, cy, scale, catReact );

            if( !converted )
            {   DrawEnzAtomDetail( p1x, p1y, p1z, cx, cy, scale, 6, 6, 4, 0.88, 0x001D4ED8, "CO2" );
                DrawEnzAtomDetail( p1x - 13.0, p1y - 8.0, p1z, cx, cy, scale, 8, 8, 6, 0.58, 0x001D4ED8, "O" );
                DrawEnzAtomDetail( p1x + 13.0, p1y - 8.0, p1z, cx, cy, scale, 8, 8, 6, 0.58, 0x001D4ED8, "O" );
                DrawEnzAtomDetail( p2x, p2y, p2z, cx, cy, scale, 8, 8, 6, 0.78, 0x000284C7, "H2O" );
                DrawEnzAtomDetail( p2x - 10.0, p2y + 8.0, p2z, cx, cy, scale, 1, 0, 1, 0.45, 0x000284C7, "H" );
                DrawEnzAtomDetail( p2x + 10.0, p2y + 8.0, p2z, cx, cy, scale, 1, 0, 1, 0.45, 0x000284C7, "H" );
            } else
            {   DrawEnzAtomDetail( p1x, p1y, p1z, cx, cy, scale, 6, 6, 4, 0.90, 0x006D28D9, "HCO3-" );
                DrawEnzAtomDetail( p1x - 13.0, p1y - 8.0, p1z, cx, cy, scale, 8, 8, 6, 0.58, 0x006D28D9, "O" );
                DrawEnzAtomDetail( p1x + 13.0, p1y - 8.0, p1z, cx, cy, scale, 8, 8, 6, 0.58, 0x006D28D9, "OH" );
                DrawEnzAtomDetail( p2x, p2y, p2z, cx, cy, scale, 1, 0, 1, 0.65, 0x00DB2777, "H+" );
            }
        } else if( EnzymeMode == 3 )
        {   double p1x = bx - perpX * (20.0 + splitSep * 0.58);
            double p1y = by - perpY * (20.0 + splitSep * 0.58);
            double p1z = bz - perpZ * (20.0 + splitSep * 0.58);
            double p2x = bx + perpX * (20.0 + splitSep * 0.58);
            double p2y = by + perpY * (20.0 + splitSep * 0.58);
            double p2z = bz + perpZ * (20.0 + splitSep * 0.58);
            double catReact = (phaseIdx == 2) ? 1.0 : (phaseIdx == 3) ? 0.55 : 0.0;

            DrawCatalyticElectronPair( c2x, c2y, c2z, p1x, p1y, p1z, cx, cy, scale, catReact );
            DrawCatalyticElectronPair( c1x, c1y, c1z, p2x, p2y, p2z, cx, cy, scale, catReact );

            if( !converted )
            {   DrawEnzAtomDetail( p1x, p1y, p1z, cx, cy, scale, 8, 8, 6, 0.80, 0x00B91C1C, "H2O2" );
                DrawEnzAtomDetail( p1x + 13.0, p1y, p1z, cx, cy, scale, 8, 8, 6, 0.80, 0x00B91C1C, "" );
                DrawEnzAtomDetail( p2x, p2y, p2z, cx, cy, scale, 8, 8, 6, 0.80, 0x00B91C1C, "H2O2" );
                DrawEnzAtomDetail( p2x + 13.0, p2y, p2z, cx, cy, scale, 8, 8, 6, 0.80, 0x00B91C1C, "" );
            } else
            {   DrawEnzAtomDetail( p1x, p1y, p1z, cx, cy, scale, 8, 8, 6, 0.85, 0x000284C7, "2 H2O" );
                DrawEnzAtomDetail( p1x - 10.0, p1y + 8.0, p1z, cx, cy, scale, 1, 0, 1, 0.45, 0x000284C7, "H" );
                DrawEnzAtomDetail( p2x, p2y, p2z, cx, cy, scale, 8, 8, 6, 0.85, 0x00DC2626, "O2" );
                DrawEnzAtomDetail( p2x + 14.0, p2y, p2z, cx, cy, scale, 8, 8, 6, 0.85, 0x00DC2626, "O" );
            }
        } else if( EnzymeMode == 4 )
        {   double sep = converted ? 14.0 : (36.0 - 22.0 * fitClamp);
            double p1x = bx - perpX * sep;
            double p1y = by - perpY * sep;
            double p1z = bz - perpZ * sep;
            double p2x = bx + perpX * sep;
            double p2y = by + perpY * sep;
            double p2z = bz + perpZ * sep;
            int x1, y1, x2, y2;
            double d1, d2;
            double catReact = (phaseIdx == 2) ? 1.0 : (phaseIdx == 3) ? 0.55 : 0.0;

            ProjectEnz3D( p1x, p1y, p1z, cx, cy, scale, &x1, &y1, &d1 );
            ProjectEnz3D( p2x, p2y, p2z, cx, cy, scale, &x2, &y2, &d2 );
            DrawCatalyticElectronPair( c1x, c1y, c1z, bx, by, bz, cx, cy, scale, catReact );

            if( converted )
                DrawBondSegment( x1, y1, x2, y2, 0x00FACC15, 0 );

            DrawEnzAtomDetail( p1x, p1y, p1z, cx, cy, scale, 6, 6, 4, 0.88, 0x00047857, converted ? "A-B" : "Monomer A" );
            DrawEnzAtomDetail( p2x, p2y, p2z, cx, cy, scale, 7, 7, 5, 0.88, 0x000F766E, converted ? "" : "Monomer B" );
        } else
        {   double p1x = bx - perpX * (18.0 + splitSep * 0.58);
            double p1y = by - perpY * (18.0 + splitSep * 0.58);
            double p1z = bz - perpZ * (18.0 + splitSep * 0.58);
            double p2x = bx + perpX * (18.0 + splitSep * 0.58);
            double p2y = by + perpY * (18.0 + splitSep * 0.58);
            double p2z = bz + perpZ * (18.0 + splitSep * 0.58);
            int x1, y1, x2, y2;
            double d1, d2;
            double catReact = (phaseIdx == 2) ? 1.0 : (phaseIdx == 3) ? 0.55 : 0.0;

            ProjectEnz3D( p1x, p1y, p1z, cx, cy, scale, &x1, &y1, &d1 );
            ProjectEnz3D( p2x, p2y, p2z, cx, cy, scale, &x2, &y2, &d2 );

            DrawCatalyticElectronPair( c1x, c1y, c1z, p1x, p1y, p1z, cx, cy, scale, catReact );
            DrawCatalyticElectronPair( c2x, c2y, c2z, p2x, p2y, p2z, cx, cy, scale, catReact );

            if( !converted )
            {   DrawBondSegment( x1, y1, x2, y2, 0x00E2E8F0, (phaseIdx == 2) );
                DrawEnzAtomDetail( p1x, p1y, p1z, cx, cy, scale, 6, 6, 4, 0.90, 0x001D4ED8, (EnzymeMode == 0) ? "Sub-A" : "Glc(C)" );
                DrawEnzAtomDetail( p2x, p2y, p2z, cx, cy, scale, 8, 8, 6, 0.90, 0x00065F46, (EnzymeMode == 0) ? "Sub-B" : "Fru(O)" );

                {   double wDist = subDist * 1.12 + 22.0;
                    double wx = ActiveSiteX + ApproachDirX * wDist + 34.0;
                    double wy = ActiveSiteY + ApproachDirY * wDist - 14.0;
                    double wz = ActiveSiteZ + ApproachDirZ * wDist + 16.0;
                    DrawEnzAtomDetail( wx, wy, wz, cx, cy, scale, 8, 8, 6, 0.65, 0x001E40AF, "H2O" );
                    DrawEnzAtomDetail( wx - 11.0, wy + 9.0, wz, cx, cy, scale, 1, 0, 1, 0.45, 0x001E40AF, "" );
                    DrawEnzAtomDetail( wx + 11.0, wy + 9.0, wz, cx, cy, scale, 1, 0, 1, 0.45, 0x001E40AF, "" );
                    DrawCatalyticElectronPair( wx, wy, wz, bx, by, bz, cx, cy, scale, catReact );
                }
            } else
            {   DrawEnzAtomDetail( p1x, p1y, p1z, cx, cy, scale, 6, 6, 4, 0.88, 0x00831843, (EnzymeMode == 0) ? "Prod-1" : "Glucose" );
                DrawEnzAtomDetail( p1x - perpX * 14.0, p1y - 10.0, p1z, cx, cy, scale, 1, 0, 1, 0.48, 0x00831843, "H" );
                DrawEnzAtomDetail( p2x, p2y, p2z, cx, cy, scale, 8, 8, 6, 0.88, 0x004C1D95, (EnzymeMode == 0) ? "Prod-2" : "Fructose" );
                DrawEnzAtomDetail( p2x + perpX * 14.0, p2y - 10.0, p2z, cx, cy, scale, 1, 0, 1, 0.48, 0x004C1D95, "OH" );
            }
        }
    }

    SetFontSize( 12 );
    {   const char *pStr = (EnzymeMode == 5) ? TR(124) :
                           (phaseIdx == 1)   ? TR(120) :
                           (phaseIdx == 2)   ? TR(121) :
                           (phaseIdx == 3)   ? TR(122) : TR(123);
DrawBoldText( 16, topY + 14, pStr, 4 );
}
SetFontSize( 13 );
DrawBoldText( 16, botY - 42, EnzymeTitle, 4 );
SetFontSize( 10 );
    /* 5. Fargeforklaring (Legend) nederst til hoyre i 3D-vinduet */
    {   int boxW = 205;
        int boxH = 110;
        int bx = XRange - boxW - 14;
        int by = botY - boxH - 12;
        Pixel cols[5] = { 0x00EF4444, 0x003B82F6, 0x0038BDF8, 0x00FACC15, 0x00F59E0B };
        int trIdx[5]  = { 129, 130, 131, 132, 133 };
        int k;

        if( bx > 200 )
        {   FillRectBuffer( bx, by, boxW, boxH, 0x000F172A );
            FillRectBuffer( bx, by, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by + boxH - 1, boxW, 1, 0x00334155 );
            FillRectBuffer( bx, by, 1, boxH, 0x00334155 );
            FillRectBuffer( bx + boxW - 1, by, 1, boxH, 0x00334155 );

            SetFontSize( 10 );
            for( k = 0; k < 5; k++ )
            {   int iy = by + 13 + k * 19;
                DrawEnzSphere( bx + 14, iy, 5, cols[k] );
                DrawBoldText( bx + 26, iy - 5, TR(trIdx[k]), 4 );
            }
        }
    }

    DrawBoldText( 16, botY - 20, TR(112), 4 );
}
