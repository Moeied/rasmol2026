#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include "rasmol.h"
#include "sdl_gui.h"
#include "transfor.h"

extern int NativeDialogActive;
extern int AtomViewActive, NucleusViewActive, ReactionViewActive, EnzymeViewActive;
extern int OrbitalViewActive, ElectroViewActive, CrystalViewActive, TitrationViewActive;
extern int IRSpecViewActive, NMRViewActive, MSViewActive, ConformViewActive;
extern int PhaseViewActive, DecayViewActive, VseprViewActive;

typedef GLuint (APIENTRY *PFNGLCREATESHADERPROC_R)(GLenum);
typedef void   (APIENTRY *PFNGLSHADERSOURCEPROC_R)(GLuint, GLsizei, const GLchar *const*, const GLint*);
typedef void   (APIENTRY *PFNGLCOMPILESHADERPROC_R)(GLuint);
typedef void   (APIENTRY *PFNGLGETSHADERIVPROC_R)(GLuint, GLenum, GLint*);
typedef GLuint (APIENTRY *PFNGLCREATEPROGRAMPROC_R)(void);
typedef void   (APIENTRY *PFNGLATTACHSHADERPROC_R)(GLuint, GLuint);
typedef void   (APIENTRY *PFNGLLINKPROGRAMPROC_R)(GLuint);
typedef void   (APIENTRY *PFNGLUSEPROGRAMPROC_R)(GLuint);
typedef void   (APIENTRY *PFNGLDELETESHADERPROC_R)(GLuint);
typedef void   (APIENTRY *PFNGLDELETEPROGRAMPROC_R)(GLuint);
typedef void   (APIENTRY *PFNGLGENVERTEXARRAYSPROC_R)(GLsizei, GLuint*);
typedef void   (APIENTRY *PFNGLBINDVERTEXARRAYPROC_R)(GLuint);
typedef void   (APIENTRY *PFNGLDELETEVERTEXARRAYSPROC_R)(GLsizei, const GLuint*);
typedef void   (APIENTRY *PFNGLGENBUFFERSPROC_R)(GLsizei, GLuint*);
typedef void   (APIENTRY *PFNGLBINDBUFFERPROC_R)(GLenum, GLuint);
typedef void   (APIENTRY *PFNGLBUFFERDATAPROC_R)(GLenum, GLsizeiptr, const void*, GLenum);
typedef void   (APIENTRY *PFNGLDELETEBUFFERSPROC_R)(GLsizei, const GLuint*);
typedef void   (APIENTRY *PFNGLVERTEXATTRIBPOINTERPROC_R)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
typedef void   (APIENTRY *PFNGLENABLEVERTEXATTRIBARRAYPROC_R)(GLuint);
typedef GLint  (APIENTRY *PFNGLGETUNIFORMLOCATIONPROC_R)(GLuint, const GLchar*);
typedef void   (APIENTRY *PFNGLUNIFORM1IPROC_R)(GLint, GLint);
typedef void   (APIENTRY *PFNGLUNIFORM2FPROC_R)(GLint, GLfloat, GLfloat);

static PFNGLCREATESHADERPROC_R            rglCreateShader;
static PFNGLSHADERSOURCEPROC_R            rglShaderSource;
static PFNGLCOMPILESHADERPROC_R           rglCompileShader;
static PFNGLGETSHADERIVPROC_R             rglGetShaderiv;
static PFNGLCREATEPROGRAMPROC_R           rglCreateProgram;
static PFNGLATTACHSHADERPROC_R            rglAttachShader;
static PFNGLLINKPROGRAMPROC_R             rglLinkProgram;
static PFNGLUSEPROGRAMPROC_R              rglUseProgram;
static PFNGLDELETESHADERPROC_R            rglDeleteShader;
static PFNGLDELETEPROGRAMPROC_R           rglDeleteProgram;
static PFNGLGENVERTEXARRAYSPROC_R         rglGenVertexArrays;
static PFNGLBINDVERTEXARRAYPROC_R         rglBindVertexArray;
static PFNGLDELETEVERTEXARRAYSPROC_R      rglDeleteVertexArrays;
static PFNGLGENBUFFERSPROC_R              rglGenBuffers;
static PFNGLBINDBUFFERPROC_R              rglBindBuffer;
static PFNGLBUFFERDATAPROC_R              rglBufferData;
static PFNGLDELETEBUFFERSPROC_R           rglDeleteBuffers;
static PFNGLVERTEXATTRIBPOINTERPROC_R     rglVertexAttribPointer;
static PFNGLENABLEVERTEXATTRIBARRAYPROC_R rglEnableVertexAttribArray;
static PFNGLGETUNIFORMLOCATIONPROC_R      rglGetUniformLocation;
static PFNGLUNIFORM1IPROC_R               rglUniform1i;
static PFNGLUNIFORM2FPROC_R               rglUniform2f;

int GL33Active = 0;
int GL33AtomShaderMode = 0;

static SDL_GLContext GLContext = NULL;
static GLuint QuadProgram = 0, QuadVAO = 0, QuadVBO = 0;
static GLuint SphereProgram = 0, SphereVAO = 0, SphereVBO = 0;
static GLuint BondProgram = 0, BondVAO = 0, BondVBO = 0;
static GLuint ScreenTex = 0;
static int TexAllocW = 0, TexAllocH = 0;

static float *AtomStreamBuf = NULL;
static int AtomStreamCap = 0;
static float *BondStreamBuf = NULL;
static int BondStreamCap = 0;

static const char *QuadVS =
    "#version 330 core\n"
    "layout(location = 0) in vec2 aPos;\n"
    "layout(location = 1) in vec2 aUV;\n"
    "out vec2 vUV;\n"
    "void main() {\n"
    "    vUV = aUV;\n"
    "    gl_Position = vec4(aPos, 0.995, 1.0);\n"
    "}\n";

static const char *QuadFS =
    "#version 330 core\n"
    "in vec2 vUV;\n"
    "out vec4 FragColor;\n"
    "uniform sampler2D uTex;\n"
    "uniform vec2 uUVScale;\n"
    "void main() {\n"
    "    vec4 c = texture(uTex, vUV * uUVScale);\n"
    "    FragColor = vec4(c.b, c.g, c.r, 1.0);\n"
    "}\n";

static const char *SphereVS =
    "#version 330 core\n"
    "layout(location = 0) in vec2 aCorner;\n"
    "layout(location = 1) in vec3 aCenter;\n"
    "layout(location = 2) in float aRadius;\n"
    "layout(location = 3) in vec3 aColor;\n"
    "uniform vec2 uScreen;\n"
    "out vec2 vLocal;\n"
    "out vec3 vColor;\n"
    "void main() {\n"
    "    vLocal = aCorner;\n"
    "    vColor = aColor;\n"
    "    vec2 px = aCenter.xy + aCorner * aRadius;\n"
    "    vec2 ndc = vec2((px.x / uScreen.x) * 2.0 - 1.0, 1.0 - (px.y / uScreen.y) * 2.0);\n"
    "    gl_Position = vec4(ndc, clamp(aCenter.z, -0.95, 0.95), 1.0);\n"
    "}\n";

static const char *SphereFS =
    "#version 330 core\n"
    "in vec2 vLocal;\n"
    "in vec3 vColor;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    "    float r2 = dot(vLocal, vLocal);\n"
    "    if( r2 > 1.0 ) discard;\n"
    "    float nz = sqrt(1.0 - r2);\n"
    "    vec3 N = vec3(vLocal.x, -vLocal.y, nz);\n"
    "    vec3 L = normalize(vec3(-0.45, 0.55, 0.70));\n"
    "    vec3 H = normalize(L + vec3(0.0, 0.0, 1.0));\n"
    "    float diff = max(0.20, dot(N, L));\n"
    "    float spec = pow(max(0.0, dot(N, H)), 36.0);\n"
    "    float rim = pow(1.0 - nz, 2.5) * 0.25;\n"
    "    vec3 col = vColor * diff + vec3(0.90) * spec + vColor * rim;\n"
    "    FragColor = vec4(clamp(col, 0.0, 1.0), 1.0);\n"
    "}\n";

static const char *BondVS =
    "#version 330 core\n"
    "layout(location = 0) in vec3 aPos;\n"
    "layout(location = 1) in float aAcross;\n"
    "layout(location = 2) in vec3 aColor;\n"
    "uniform vec2 uScreen;\n"
    "out float vAcross;\n"
    "out vec3 vColor;\n"
    "void main() {\n"
    "    vAcross = aAcross;\n"
    "    vColor = aColor;\n"
    "    vec2 ndc = vec2((aPos.x / uScreen.x) * 2.0 - 1.0, 1.0 - (aPos.y / uScreen.y) * 2.0);\n"
    "    gl_Position = vec4(ndc, clamp(aPos.z, -0.95, 0.95), 1.0);\n"
    "}\n";

static const char *BondFS =
    "#version 330 core\n"
    "in float vAcross;\n"
    "in vec3 vColor;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    "    float d = clamp(1.0 - vAcross * vAcross, 0.0, 1.0);\n"
    "    float shade = 0.35 + 0.65 * sqrt(d);\n"
    "    FragColor = vec4(vColor * shade, 1.0);\n"
    "}\n";

static void GetCPKColorRGB( int elemNo, float *r, float *g, float *b )
{
    switch( elemNo )
    {   case 1:  *r = 0.95f; *g = 0.96f; *b = 0.98f; break;
        case 6:  *r = 0.36f; *g = 0.40f; *b = 0.46f; break;
        case 7:  *r = 0.16f; *g = 0.42f; *b = 0.96f; break;
        case 8:  *r = 0.92f; *g = 0.18f; *b = 0.18f; break;
        case 9:  *r = 0.20f; *g = 0.85f; *b = 0.35f; break;
        case 11: case 19: *r = 0.65f; *g = 0.35f; *b = 0.95f; break;
        case 12: case 20: *r = 0.15f; *g = 0.65f; *b = 0.25f; break;
        case 15: *r = 0.96f; *g = 0.48f; *b = 0.10f; break;
        case 16: *r = 0.95f; *g = 0.80f; *b = 0.12f; break;
        case 17: *r = 0.12f; *g = 0.82f; *b = 0.25f; break;
        case 26: *r = 0.92f; *g = 0.56f; *b = 0.14f; break;
        case 29: *r = 0.80f; *g = 0.45f; *b = 0.22f; break;
        case 30: *r = 0.50f; *g = 0.55f; *b = 0.68f; break;
        case 35: *r = 0.65f; *g = 0.16f; *b = 0.16f; break;
        case 53: *r = 0.56f; *g = 0.12f; *b = 0.68f; break;
        default: *r = 0.78f; *g = 0.52f; *b = 0.88f; break;
    }
}

static GLuint CompileGL33Program( const char *vsSrc, const char *fsSrc )
{
    GLuint vs = rglCreateShader( GL_VERTEX_SHADER );
    GLuint fs = rglCreateShader( GL_FRAGMENT_SHADER );
    GLuint prog;
    GLint ok = 0;

    rglShaderSource( vs, 1, &vsSrc, NULL );
    rglCompileShader( vs );
    rglGetShaderiv( vs, GL_COMPILE_STATUS, &ok );
    if( !ok ) { rglDeleteShader(vs); rglDeleteShader(fs); return 0; }

    rglShaderSource( fs, 1, &fsSrc, NULL );
    rglCompileShader( fs );
    rglGetShaderiv( fs, GL_COMPILE_STATUS, &ok );
    if( !ok ) { rglDeleteShader(vs); rglDeleteShader(fs); return 0; }

    prog = rglCreateProgram();
    rglAttachShader( prog, vs );
    rglAttachShader( prog, fs );
    rglLinkProgram( prog );
    rglDeleteShader( vs );
    rglDeleteShader( fs );
    return prog;
}

int InitOpenGL33Backend( SDL_Window *win )
{
    float quadVerts[] = {
        -1.0f,  1.0f,  0.0f, 0.0f,
        -1.0f, -1.0f,  0.0f, 1.0f,
         1.0f, -1.0f,  1.0f, 1.0f,
        -1.0f,  1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 1.0f,
         1.0f,  1.0f,  1.0f, 0.0f
    };

    GLContext = SDL_GL_CreateContext( win );
    if( !GLContext ) return 0;

    SDL_GL_MakeCurrent( win, GLContext );
    SDL_GL_SetSwapInterval( 1 );

    rglCreateShader            = (PFNGLCREATESHADERPROC_R)SDL_GL_GetProcAddress("glCreateShader");
    rglShaderSource            = (PFNGLSHADERSOURCEPROC_R)SDL_GL_GetProcAddress("glShaderSource");
    rglCompileShader           = (PFNGLCOMPILESHADERPROC_R)SDL_GL_GetProcAddress("glCompileShader");
    rglGetShaderiv             = (PFNGLGETSHADERIVPROC_R)SDL_GL_GetProcAddress("glGetShaderiv");
    rglCreateProgram           = (PFNGLCREATEPROGRAMPROC_R)SDL_GL_GetProcAddress("glCreateProgram");
    rglAttachShader            = (PFNGLATTACHSHADERPROC_R)SDL_GL_GetProcAddress("glAttachShader");
    rglLinkProgram             = (PFNGLLINKPROGRAMPROC_R)SDL_GL_GetProcAddress("glLinkProgram");
    rglUseProgram              = (PFNGLUSEPROGRAMPROC_R)SDL_GL_GetProcAddress("glUseProgram");
    rglDeleteShader            = (PFNGLDELETESHADERPROC_R)SDL_GL_GetProcAddress("glDeleteShader");
rglDeleteProgram           = (PFNGLDELETEPROGRAMPROC_R)SDL_GL_GetProcAddress("glDeleteProgram");
rglGenVertexArrays         = (PFNGLGENVERTEXARRAYSPROC_R)SDL_GL_GetProcAddress("glGenVertexArrays");
rglBindVertexArray         = (PFNGLBINDVERTEXARRAYPROC_R)SDL_GL_GetProcAddress("glBindVertexArray");
rglDeleteVertexArrays      = (PFNGLDELETEVERTEXARRAYSPROC_R)SDL_GL_GetProcAddress("glDeleteVertexArrays");
rglGenBuffers              = (PFNGLGENBUFFERSPROC_R)SDL_GL_GetProcAddress("glGenBuffers");
rglBindBuffer              = (PFNGLBINDBUFFERPROC_R)SDL_GL_GetProcAddress("glBindBuffer");
rglBufferData              = (PFNGLBUFFERDATAPROC_R)SDL_GL_GetProcAddress("glBufferData");
rglDeleteBuffers           = (PFNGLDELETEBUFFERSPROC_R)SDL_GL_GetProcAddress("glDeleteBuffers");
rglVertexAttribPointer     = (PFNGLVERTEXATTRIBPOINTERPROC_R)SDL_GL_GetProcAddress("glVertexAttribPointer");
rglEnableVertexAttribArray = (PFNGLENABLEVERTEXATTRIBARRAYPROC_R)SDL_GL_GetProcAddress("glEnableVertexAttribArray");
rglGetUniformLocation      = (PFNGLGETUNIFORMLOCATIONPROC_R)SDL_GL_GetProcAddress("glGetUniformLocation");
rglUniform1i               = (PFNGLUNIFORM1IPROC_R)SDL_GL_GetProcAddress("glUniform1i");
rglUniform2f               = (PFNGLUNIFORM2FPROC_R)SDL_GL_GetProcAddress("glUniform2f");
if( !rglCreateShader || !rglGenVertexArrays || !rglGenBuffers )
{   SDL_GL_DeleteContext( GLContext );
GLContext = NULL;
return 0;
}
QuadProgram   = CompileGL33Program( QuadVS, QuadFS );
SphereProgram = CompileGL33Program( SphereVS, SphereFS );
BondProgram   = CompileGL33Program( BondVS, BondFS );
if( !QuadProgram )
{   SDL_GL_DeleteContext( GLContext );
GLContext = NULL;
return 0;
}
rglGenVertexArrays( 1, &QuadVAO );
rglGenBuffers( 1, &QuadVBO );
rglBindVertexArray( QuadVAO );
rglBindBuffer( GL_ARRAY_BUFFER, QuadVBO );
rglBufferData( GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW );
rglVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0 );
rglEnableVertexAttribArray( 0 );
rglVertexAttribPointer( 1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)) );
rglEnableVertexAttribArray( 1 );
rglGenVertexArrays( 1, &SphereVAO );
rglGenBuffers( 1, &SphereVBO );
rglBindVertexArray( SphereVAO );
rglBindBuffer( GL_ARRAY_BUFFER, SphereVBO );
rglVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)0 );
rglEnableVertexAttribArray( 0 );
rglVertexAttribPointer( 1, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(2 * sizeof(float)) );
rglEnableVertexAttribArray( 1 );
rglVertexAttribPointer( 2, 1, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(5 * sizeof(float)) );
rglEnableVertexAttribArray( 2 );
rglVertexAttribPointer( 3, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(6 * sizeof(float)) );
rglEnableVertexAttribArray( 3 );
rglGenVertexArrays( 1, &BondVAO );
rglGenBuffers( 1, &BondVBO );
rglBindVertexArray( BondVAO );
rglBindBuffer( GL_ARRAY_BUFFER, BondVBO );
rglVertexAttribPointer( 0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0 );
rglEnableVertexAttribArray( 0 );
rglVertexAttribPointer( 1, 1, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3 * sizeof(float)) );
rglEnableVertexAttribArray( 1 );
rglVertexAttribPointer( 2, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(4 * sizeof(float)) );
rglEnableVertexAttribArray( 2 );
glGenTextures( 1, &ScreenTex );
glBindTexture( GL_TEXTURE_2D, ScreenTex );
glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
GL33Active = 1;
return 1;
}

static void RenderBondsAndAtomsGL33( int winW, int winH )
{
    Chain __far *ch;
    Group __far *gr;
    Atom __far *ap;
    Bond __far *bp;
    int topY = MENU_H;
    int botY = ShowConsole ? (YRange - CMD_H) : YRange;
    int maxAtoms = 65536;
    int maxBonds = 65536;
    int atomCount = 0, bondCount = 0;
    float zNormScale = (Scale > 0.0) ? (float)(1.0 / (22000.0 * Scale)) : 0.0001f;
    const float corners[6][2] = {
        {-1.0f,-1.0f}, { 1.0f,-1.0f}, { 1.0f, 1.0f},
        {-1.0f,-1.0f}, { 1.0f, 1.0f}, {-1.0f, 1.0f}
    };

    if( !Database || !SphereProgram || !BondProgram ) return;

    if( AtomStreamCap < maxAtoms )
    {   float *nb = (float*)realloc( AtomStreamBuf, (size_t)maxAtoms * 6 * 9 * sizeof(float) );
        if( !nb ) return;
        AtomStreamBuf = nb;
        AtomStreamCap = maxAtoms;
    }
    if( BondStreamCap < maxBonds )
    {   float *nb = (float*)realloc( BondStreamBuf, (size_t)maxBonds * 6 * 7 * sizeof(float) );
        if( !nb ) return;
        BondStreamBuf = nb;
        BondStreamCap = maxBonds;
    }

    for( bp = Database->blist; bp && bondCount < maxBonds; bp = bp->bnext )
    {   Atom __far *a1 = bp->srcatom;
        Atom __far *a2 = bp->dstatom;
        float x1, y1, z1, x2, y2, z2, dx, dy, len, nx, ny, halfW;
        float r1, g1, b1, r2, g2, b2;
        int off;
        if( !a1 || !a2 ) continue;
        x1 = (float)a1->x; y1 = (float)a1->y; z1 = -(float)a1->z * zNormScale;
        x2 = (float)a2->x; y2 = (float)a2->y; z2 = -(float)a2->z * zNormScale;
        dx = x2 - x1; dy = y2 - y1;
        len = sqrtf( dx * dx + dy * dy );
        if( len < 0.5f ) continue;
        nx = -dy / len; ny = dx / len;
        halfW = (float)(32.0 * Scale);
        if( halfW < 1.5f ) halfW = 1.5f;
        if( halfW > 5.0f ) halfW = 5.0f;

        GetCPKColorRGB( a1->elemno, &r1, &g1, &b1 );
        GetCPKColorRGB( a2->elemno, &r2, &g2, &b2 );

        off = bondCount * 6 * 7;
        BondStreamBuf[off+0]=x1+nx*halfW; BondStreamBuf[off+1]=y1+ny*halfW; BondStreamBuf[off+2]=z1; BondStreamBuf[off+3]=-1.0f; BondStreamBuf[off+4]=r1; BondStreamBuf[off+5]=g1; BondStreamBuf[off+6]=b1;
        BondStreamBuf[off+7]=x1-nx*halfW; BondStreamBuf[off+8]=y1-ny*halfW; BondStreamBuf[off+9]=z1; BondStreamBuf[off+10]=1.0f; BondStreamBuf[off+11]=r1; BondStreamBuf[off+12]=g1; BondStreamBuf[off+13]=b1;
        BondStreamBuf[off+14]=x2-nx*halfW; BondStreamBuf[off+15]=y2-ny*halfW; BondStreamBuf[off+16]=z2; BondStreamBuf[off+17]=1.0f; BondStreamBuf[off+18]=r2; BondStreamBuf[off+19]=g2; BondStreamBuf[off+20]=b2;

        BondStreamBuf[off+21]=x1+nx*halfW; BondStreamBuf[off+22]=y1+ny*halfW; BondStreamBuf[off+23]=z1; BondStreamBuf[off+24]=-1.0f; BondStreamBuf[off+25]=r1; BondStreamBuf[off+26]=g1; BondStreamBuf[off+27]=b1;
        BondStreamBuf[off+28]=x2-nx*halfW; BondStreamBuf[off+29]=y2-ny*halfW; BondStreamBuf[off+30]=z2; BondStreamBuf[off+31]=1.0f; BondStreamBuf[off+32]=r2; BondStreamBuf[off+33]=g2; BondStreamBuf[off+34]=b2;
        BondStreamBuf[off+35]=x2+nx*halfW; BondStreamBuf[off+36]=y2+ny*halfW; BondStreamBuf[off+37]=z2; BondStreamBuf[off+38]=-1.0f; BondStreamBuf[off+39]=r2; BondStreamBuf[off+40]=g2; BondStreamBuf[off+41]=b2;
        bondCount++;
    }

    for( ch = Database->clist; ch && atomCount < maxAtoms; ch = ch->cnext )
        for( gr = ch->glist; gr && atomCount < maxAtoms; gr = gr->gnext )
            for( ap = gr->alist; ap && atomCount < maxAtoms; ap = ap->anext )
            {   float rad = (ap->flag & SphereFlag) ? (float)ap->irad : (float)(78.0 * Scale);
                float cr, cg, cb;
                float cx = (float)ap->x;
                float cy = (float)ap->y;
                float cz = -(float)ap->z * zNormScale;
                int c;

                if( rad < 2.6f ) rad = 2.6f;
                if( ap->elemno == 26 && rad < 5.5f ) rad = 5.5f;
                GetCPKColorRGB( ap->elemno, &cr, &cg, &cb );

                for( c = 0; c < 6; c++ )
                {   int off = (atomCount * 6 + c) * 9;
                    AtomStreamBuf[off + 0] = corners[c][0];
                    AtomStreamBuf[off + 1] = corners[c][1];
                    AtomStreamBuf[off + 2] = cx;
                    AtomStreamBuf[off + 3] = cy;
                    AtomStreamBuf[off + 4] = cz;
                    AtomStreamBuf[off + 5] = rad;
                    AtomStreamBuf[off + 6] = cr;
                    AtomStreamBuf[off + 7] = cg;
                    AtomStreamBuf[off + 8] = cb;
                }
                atomCount++;
            }

    glEnable( GL_SCISSOR_TEST );
    glScissor( 0, winH - botY, winW, botY - topY );
    glClearColor( 0.025f, 0.045f, 0.085f, 1.0f );
    glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
    glEnable( GL_DEPTH_TEST );
    glDepthFunc( GL_LESS );

    if( bondCount > 0 )
    {   rglUseProgram( BondProgram );
        rglUniform2f( rglGetUniformLocation(BondProgram, "uScreen"), (float)winW, (float)winH );
        rglBindVertexArray( BondVAO );
        rglBindBuffer( GL_ARRAY_BUFFER, BondVBO );
        rglBufferData( GL_ARRAY_BUFFER, (GLsizeiptr)(bondCount * 6 * 7 * sizeof(float)), BondStreamBuf, GL_STREAM_DRAW );
        glDrawArrays( GL_TRIANGLES, 0, bondCount * 6 );
    }

    if( atomCount > 0 )
    {   rglUseProgram( SphereProgram );
        rglUniform2f( rglGetUniformLocation(SphereProgram, "uScreen"), (float)winW, (float)winH );
        rglBindVertexArray( SphereVAO );
        rglBindBuffer( GL_ARRAY_BUFFER, SphereVBO );
        rglBufferData( GL_ARRAY_BUFFER, (GLsizeiptr)(atomCount * 6 * 9 * sizeof(float)), AtomStreamBuf, GL_STREAM_DRAW );
        glDrawArrays( GL_TRIANGLES, 0, atomCount * 6 );
    }

    glDisable( GL_DEPTH_TEST );
    glDisable( GL_SCISSOR_TEST );
}

void PresentOpenGL33Frame( SDL_Window *win, int copyW, int copyH )
{
    int winW = copyW, winH = copyH;
    int isSpecialView = (NativeDialogActive ||
        AtomViewActive || NucleusViewActive || ReactionViewActive || EnzymeViewActive ||
        OrbitalViewActive || ElectroViewActive || CrystalViewActive || TitrationViewActive ||
        IRSpecViewActive || NMRViewActive || MSViewActive || ConformViewActive ||
        PhaseViewActive || DecayViewActive || VseprViewActive);

    SDL_GL_GetDrawableSize( win, &winW, &winH );
    glViewport( 0, 0, winW, winH );
    glClearColor( 0.027f, 0.051f, 0.098f, 1.0f );
    glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );

    glBindTexture( GL_TEXTURE_2D, ScreenTex );
    if( copyW > TexAllocW || copyH > TexAllocH )
    {   TexAllocW = (copyW > 3840) ? 3840 : copyW;
        TexAllocH = (copyH > 2160) ? 2160 : copyH;
        glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, TexAllocW, TexAllocH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
    }
    glPixelStorei( GL_UNPACK_ROW_LENGTH, XRange );
    glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, copyW, copyH, GL_RGBA, GL_UNSIGNED_BYTE, FBuffer );
    glPixelStorei( GL_UNPACK_ROW_LENGTH, 0 );

    rglUseProgram( QuadProgram );
    rglUniform1i( rglGetUniformLocation(QuadProgram, "uTex"), 0 );
    rglUniform2f( rglGetUniformLocation(QuadProgram, "uUVScale"),
                  (float)copyW / (float)TexAllocW, (float)copyH / (float)TexAllocH );
    rglBindVertexArray( QuadVAO );
    glDrawArrays( GL_TRIANGLES, 0, 6 );

    if( GL33AtomShaderMode && !isSpecialView )
    {   RenderBondsAndAtomsGL33( copyW, copyH );

        /* Hvis en nedtrekksmeny er apen, tegn menyboksen fra ScreenTex oppa 3D-scenen */
        if( ActiveMenu >= 0 && ActiveMenu < NUM_MENUS )
        {   const MenuCategory *m = &Menus[ActiveMenu];
            int dropW = m->w + 30;
            int j, dropH, dropX, scX, scY;
            for( j = 0; j < m->count; j++ )
            {   int lw = (int)strlen( m->items[j].label ) * 12 + 34;
                if( lw > dropW ) dropW = lw;
            }
            dropH = m->count * 26 + 4;
            dropX = m->x;
            if( dropX + dropW > copyW - 4 ) dropX = copyW - dropW - 4;
            if( dropX < 2 ) dropX = 2;

            scX = (int)((float)dropX * (float)winW / (float)copyW);
            scY = winH - (int)((float)(MENU_H + dropH) * (float)winH / (float)copyH);

            glEnable( GL_SCISSOR_TEST );
            glScissor( scX, scY,
                       (int)((float)(dropW + 4) * (float)winW / (float)copyW),
                       (int)((float)(dropH + 4) * (float)winH / (float)copyH) );
            rglUseProgram( QuadProgram );
            glBindTexture( GL_TEXTURE_2D, ScreenTex );
            rglBindVertexArray( QuadVAO );
            glDrawArrays( GL_TRIANGLES, 0, 6 );
            glDisable( GL_SCISSOR_TEST );
        }
    }

    SDL_GL_SwapWindow( win );
}

void ShutdownOpenGL33Backend(void)
{
    if( AtomStreamBuf ) { free(AtomStreamBuf); AtomStreamBuf = NULL; AtomStreamCap = 0; }
    if( BondStreamBuf ) { free(BondStreamBuf); BondStreamBuf = NULL; BondStreamCap = 0; }
    if( ScreenTex ) { glDeleteTextures(1, &ScreenTex); ScreenTex = 0; }
    if( QuadVBO ) { rglDeleteBuffers(1, &QuadVBO); QuadVBO = 0; }
    if( QuadVAO ) { rglDeleteVertexArrays(1, &QuadVAO); QuadVAO = 0; }
    if( SphereVBO ) { rglDeleteBuffers(1, &SphereVBO); SphereVBO = 0; }
    if( SphereVAO ) { rglDeleteVertexArrays(1, &SphereVAO); SphereVAO = 0; }
    if( BondVBO ) { rglDeleteBuffers(1, &BondVBO); BondVBO = 0; }
    if( BondVAO ) { rglDeleteVertexArrays(1, &BondVAO); BondVAO = 0; }
    if( QuadProgram ) { rglDeleteProgram(QuadProgram); QuadProgram = 0; }
    if( SphereProgram ) { rglDeleteProgram(SphereProgram); SphereProgram = 0; }
    if( BondProgram ) { rglDeleteProgram(BondProgram); BondProgram = 0; }
    if( GLContext ) { SDL_GL_DeleteContext(GLContext); GLContext = NULL; }
    GL33Active = 0;
}
