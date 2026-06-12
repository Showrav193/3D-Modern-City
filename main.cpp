

#ifdef _WIN32
#include <windows.h>
#endif
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <vector>
#include <algorithm>

// ─────────────────────────────────────────────────────────────
//  GLOBALS
// ─────────────────────────────────────────────────────────────
float camX=0,camY=3.5f,camZ=22;
float camAngleY=0,camAngleX=-12,camSpeed=0.35f;
bool  nightMode=false,fogEnabled=false;
int   winW=1280,winH=720;
float carOffsetNS=0,carOffsetEW=0,tlTimer=0;
float waterAnim=0.0f;   
float cableCarAnim=0.0f; // NEW: Cable car animation timer
float coasterAnim=0.0f;  // NEW: Roller coaster animation timer
const float PI=3.14159265f;

// Texture IDs
enum TexID {
    TEX_ROAD=0, TEX_SIDEWALK, TEX_GRASS,
    TEX_CONCRETE, TEX_GLASS, TEX_BRICK,
    TEX_ROOF, TEX_BARK, TEX_ASPHALT_LIGHT,
    TEX_WINDOW_NIGHT,
    TEX_METAL,      
    TEX_PAVEMENT,   
    TEX_WATER,      
    TEX_COUNT
};
GLuint texIDs[TEX_COUNT];

// ─────────────────────────────────────────────────────────────
//  TEXTURE GENERATION  (all procedural, 64x64 pixels)
// ─────────────────────────────────────────────────────────────
static unsigned char texBuf[64*64*3];

static float hash(int x,int y){ return fmodf(sinf(x*127.1f+y*311.7f)*43758.5f,1.0f); }

static unsigned char clampByte(float v){
    if(v<0)v=0; if(v>255)v=255;
    return (unsigned char)v;
}

static GLuint makeTexture(int id)
{
    GLuint t; glGenTextures(1,&t); glBindTexture(GL_TEXTURE_2D,t);
    int S=64;
    for(int y=0;y<S;y++) for(int x=0;x<S;x++){
        unsigned char r,g,b;
        float n = hash(x,y);
        switch(id){
        case TEX_ROAD:{
            float v=0.18f+0.06f*n;
            r=(unsigned char)(v*255); g=r; b=(unsigned char)((v+0.01f)*255);
        }break;
        case TEX_SIDEWALK:{
            bool line=(x%8==0||y%8==0);
            float v=line?0.50f:(0.74f+0.06f*n);
            r=(unsigned char)(v*255); g=r; b=(unsigned char)((v-0.02f)*255);
        }break;
        case TEX_GRASS:{
            float v=0.28f+0.14f*n;
            r=(unsigned char)((v*0.5f)*255);
            g=(unsigned char)((v*1.0f)*255);
            b=(unsigned char)((v*0.3f)*255);
        }break;
        case TEX_CONCRETE:{
            float v=0.55f+0.08f*n;
            if(y%12==0) v*=0.80f;
            r=(unsigned char)(v*255); g=r; b=(unsigned char)((v+0.02f)*255);
        }break;
        case TEX_GLASS:{
            bool hline=(y%10<2), vline=(x%8<2);
            float base=0.50f+0.08f*n;
            float v=( hline||vline)?(base*0.55f):(base);
            r=(unsigned char)(v*0.70f*255);
            g=(unsigned char)(v*0.85f*255);
            b=(unsigned char)(v*255);
        }break;
        case TEX_BRICK:{
            int row=y/6; int bx=(row%2==0)?x:(x+8);
            bool mortar=(y%6==0)||(bx%16==0);
            float bv=mortar?(0.65f+0.04f*n):(0.72f+0.15f*hash(x/16,y/6));
            r=(unsigned char)(bv*255);
            g=(unsigned char)(bv*0.45f*255);
            b=(unsigned char)(bv*0.35f*255);
        }break;
        case TEX_ROOF:{
            float v=0.22f+0.12f*n;
            r=(unsigned char)(v*255); g=r; b=r;
        }break;
        case TEX_BARK:{
            float v=0.35f+0.15f*n;
            bool stripe=(x%6<3);
            if(stripe) v*=0.75f;
            r=(unsigned char)(v*255);
            g=(unsigned char)(v*0.60f*255);
            b=(unsigned char)(v*0.35f*255);
        }break;
        case TEX_ASPHALT_LIGHT:{
            float v=0.28f+0.06f*n;
            r=(unsigned char)(v*255); g=r; b=(unsigned char)((v+0.02f)*255);
        }break;
        case TEX_WINDOW_NIGHT:{
            float lit=hash(x/8,y/8);
            if(lit>0.6f){ r=255; g=240; b=120; }
            else         { r=10;  g=12;  b=18;  }
        }break;
        case TEX_METAL:{
            bool hline  = (y%4==0);
            float v     = 0.60f+0.18f*n;
            if(hline) v *= 0.72f;
            float shine = (x%16<2) ? 1.30f : 1.0f;
            r = clampByte(v*shine*255.0f);
            g = clampByte(v*shine*0.97f*255.0f);
            b = clampByte(v*shine*0.92f*255.0f);
        }break;
        case TEX_PAVEMENT:{
            bool mortar = (x%10==0 || y%10==0);
            int  cx     = x/10, cy = y/10;
            float stone = 0.42f+0.22f*hash(cx,cy); 
            float noise = 0.04f*n;                 
            float v     = mortar ? 0.28f : (stone+noise);
            r = (unsigned char)(v*255);
            g = (unsigned char)(v*0.96f*255);
            b = (unsigned char)(v*0.90f*255);
        }break;
        case TEX_WATER:{
            float wave = 0.50f
                       + 0.22f*sinf((x+y)*0.40f)
                       + 0.10f*sinf((x-y)*0.30f+1.5f)
                       + 0.06f*n;
            r = clampByte(wave*0.22f*255.0f);
            g = clampByte(wave*0.62f*255.0f);
            b = clampByte(wave*1.00f*255.0f);
        }break;
        default: r=g=b=128;
        }
        texBuf[(y*S+x)*3+0]=r;
        texBuf[(y*S+x)*3+1]=g;
        texBuf[(y*S+x)*3+2]=b;
    }
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,S,S,0,GL_RGB,GL_UNSIGNED_BYTE,texBuf);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    return t;
}

void initTextures()
{
    glEnable(GL_TEXTURE_2D);
    for(int i=0;i<TEX_COUNT;i++) texIDs[i]=makeTexture(i);
}

static void bindTex(int id){ glBindTexture(GL_TEXTURE_2D,texIDs[id]); glColor3f(1,1,1); }
static void noTex()        { glBindTexture(GL_TEXTURE_2D,0); }

// ─────────────────────────────────────────────────────────────
//  PRIMITIVES  (with UV coords)
// ─────────────────────────────────────────────────────────────
static void col(float r,float g,float b){ glColor3f(r,g,b); }

static void drawBoxTex(float hx,float hy,float hz,float uvScale=1.0f)
{
    float u=hx*2*uvScale, v=hy*2*uvScale, w=hz*2*uvScale;
    glBegin(GL_QUADS);
    glNormal3f(0,0,1);
    glTexCoord2f(0,0);glVertex3f(-hx,-hy,hz); glTexCoord2f(u,0);glVertex3f( hx,-hy,hz);
    glTexCoord2f(u,v);glVertex3f( hx, hy,hz); glTexCoord2f(0,v);glVertex3f(-hx, hy,hz);
    glNormal3f(0,0,-1);
    glTexCoord2f(0,0);glVertex3f( hx,-hy,-hz); glTexCoord2f(u,0);glVertex3f(-hx,-hy,-hz);
    glTexCoord2f(u,v);glVertex3f(-hx, hy,-hz); glTexCoord2f(0,v);glVertex3f( hx, hy,-hz);
    glNormal3f(-1,0,0);
    glTexCoord2f(0,0);glVertex3f(-hx,-hy,-hz); glTexCoord2f(w,0);glVertex3f(-hx,-hy, hz);
    glTexCoord2f(w,v);glVertex3f(-hx, hy, hz); glTexCoord2f(0,v);glVertex3f(-hx, hy,-hz);
    glNormal3f(1,0,0);
    glTexCoord2f(0,0);glVertex3f(hx,-hy, hz);  glTexCoord2f(w,0);glVertex3f(hx,-hy,-hz);
    glTexCoord2f(w,v);glVertex3f(hx, hy,-hz);  glTexCoord2f(0,v);glVertex3f(hx, hy, hz);
    glNormal3f(0,1,0);
    glTexCoord2f(0,0);glVertex3f(-hx,hy, hz);  glTexCoord2f(u,0);glVertex3f( hx,hy, hz);
    glTexCoord2f(u,w);glVertex3f( hx,hy,-hz);  glTexCoord2f(0,w);glVertex3f(-hx,hy,-hz);
    glNormal3f(0,-1,0);
    glTexCoord2f(0,0);glVertex3f(-hx,-hy,-hz); glTexCoord2f(u,0);glVertex3f( hx,-hy,-hz);
    glTexCoord2f(u,w);glVertex3f( hx,-hy, hz); glTexCoord2f(0,w);glVertex3f(-hx,-hy, hz);
    glEnd();
}

static void drawBox(float hx,float hy,float hz)
{
    glBegin(GL_QUADS);
    glNormal3f(0,0,1); glVertex3f(-hx,-hy,hz);glVertex3f(hx,-hy,hz);glVertex3f(hx,hy,hz);glVertex3f(-hx,hy,hz);
    glNormal3f(0,0,-1); glVertex3f(hx,-hy,-hz);glVertex3f(-hx,-hy,-hz);glVertex3f(-hx,hy,-hz);glVertex3f(hx,hy,-hz);
    glNormal3f(-1,0,0); glVertex3f(-hx,-hy,-hz);glVertex3f(-hx,-hy,hz);glVertex3f(-hx,hy,hz);glVertex3f(-hx,hy,-hz);
    glNormal3f(1,0,0); glVertex3f(hx,-hy,hz);glVertex3f(hx,-hy,-hz);glVertex3f(hx,hy,-hz);glVertex3f(hx,hy,hz);
    glNormal3f(0,1,0); glVertex3f(-hx,hy,hz);glVertex3f(hx,hy,hz);glVertex3f(hx,hy,-hz);glVertex3f(-hx,hy,-hz);
    glNormal3f(0,-1,0); glVertex3f(-hx,-hy,-hz);glVertex3f(hx,-hy,-hz);glVertex3f(hx,-hy,hz);glVertex3f(-hx,-hy,hz);
    glEnd();
}

static void drawFlatTexQuad(float x0,float z0,float x1,float z1,float y,float uvs)
{
    float du=(x1-x0)*uvs, dv=(z1-z0)*uvs;
    glBegin(GL_QUADS);
    glNormal3f(0,1,0);
    glTexCoord2f(0,0);   glVertex3f(x0,y,z0);
    glTexCoord2f(du,0);  glVertex3f(x1,y,z0);
    glTexCoord2f(du,dv); glVertex3f(x1,y,z1);
    glTexCoord2f(0,dv);  glVertex3f(x0,y,z1);
    glEnd();
}

static void drawWaterTexQuad(float x0,float z0,float x1,float z1,float y,float uvs)
{
    float du=(x1-x0)*uvs, dv=(z1-z0)*uvs;
    float ao=waterAnim*0.3f;   
    glBegin(GL_QUADS);
    glNormal3f(0,1,0);
    glTexCoord2f(ao,    ao);    glVertex3f(x0,y,z0);
    glTexCoord2f(du+ao, ao);    glVertex3f(x1,y,z0);
    glTexCoord2f(du+ao, dv+ao); glVertex3f(x1,y,z1);
    glTexCoord2f(ao,    dv+ao); glVertex3f(x0,y,z1);
    glEnd();
}

static void drawFlatQuad(float x0,float z0,float x1,float z1,float y=0)
{
    glBegin(GL_QUADS);
    glNormal3f(0,1,0);
    glVertex3f(x0,y,z0);glVertex3f(x1,y,z0);glVertex3f(x1,y,z1);glVertex3f(x0,y,z1);
    glEnd();
}

static void drawCylY(float r,float h,int sl=14)
{
    GLUquadric*q=gluNewQuadric();
    gluQuadricTexture(q,GL_TRUE);
    glPushMatrix();glTranslatef(0,-h/2,0);
    gluCylinder(q,r,r,h,sl,1);
    glPopMatrix();gluDeleteQuadric(q);
}

static void drawDisk(float r,int sl=16)
{
    GLUquadric*q=gluNewQuadric();
    gluQuadricTexture(q,GL_TRUE);
    gluDisk(q,0,r,sl,1);
    gluDeleteQuadric(q);
}

// ─────────────────────────────────────────────────────────────
//  SKY
// ─────────────────────────────────────────────────────────────
void drawSky()
{
    noTex();
    if(nightMode) col(0.02f,0.03f,0.10f);
    else          col(0.50f,0.76f,0.96f);
    glCullFace(GL_FRONT); glutSolidSphere(90,32,16); glCullFace(GL_BACK);

    if(nightMode){
        glPointSize(2.2f); glBegin(GL_POINTS);
        srand(123);
        for(int i=0;i<350;i++){
            float ph=((float)rand()/RAND_MAX)*PI*2;
            float th=((float)rand()/RAND_MAX)*PI*0.48f;
            glColor3f(0.85f+0.15f*((float)rand()/RAND_MAX),0.85f,1);
            glVertex3f(80*cosf(th)*cosf(ph),80*sinf(th)+18,80*cosf(th)*sinf(ph));
        }
        glEnd(); glPointSize(1);
        col(0.92f,0.92f,0.85f);
        glPushMatrix();glTranslatef(-30,50,-65);glutSolidSphere(3.5,20,20);glPopMatrix();
    } else {
        col(1.0f,0.95f,0.55f);
        glPushMatrix();glTranslatef(35,42,-65);glutSolidSphere(4.5,20,20);glPopMatrix();
        col(1.0f,0.90f,0.4f);
        glPushMatrix();glTranslatef(35,42,-65);glutSolidSphere(5.5,20,20);glPopMatrix();
        col(1,1,1);
        float cp[][3]={{-25,35,-60},{10,38,-65},{40,33,-58},{-45,36,-55}};
        for(auto&c:cp){
            glPushMatrix();glTranslatef(c[0],c[1],c[2]);drawBox(5,1.2f,2);glPopMatrix();
            glPushMatrix();glTranslatef(c[0]+2,c[1]+1,c[2]);drawBox(3,1.0f,2);glPopMatrix();
        }
    }
}

// ─────────────────────────────────────────────────────────────
//  GROUND & ROADS
// ─────────────────────────────────────────────────────────────
void drawGround()
{
    glEnable(GL_TEXTURE_2D);
    if(nightMode){ bindTex(TEX_GRASS); glColor3f(0.3f,0.4f,0.3f); }
    else          bindTex(TEX_GRASS);
    drawFlatTexQuad(-60,-60,60,60,0,  0.25f);

    if(nightMode){ bindTex(TEX_ROAD); glColor3f(0.6f,0.6f,0.6f); }
    else          bindTex(TEX_ROAD);
    drawFlatTexQuad(-5,-60,5,60,  0.01f, 0.5f);  // N-S
    drawFlatTexQuad(-60,-5,60,5,  0.01f, 0.5f);  // E-W

    if(nightMode){ bindTex(TEX_PAVEMENT); glColor3f(0.55f,0.55f,0.55f); }
    else          bindTex(TEX_PAVEMENT);
    drawFlatTexQuad( 5.0f,-60, 7.0f,60, 0.008f, 0.6f);
    drawFlatTexQuad(-7.0f,-60,-5.0f,60, 0.008f, 0.6f);
    drawFlatTexQuad(-60, 5.0f,60, 7.0f, 0.008f, 0.6f);
    drawFlatTexQuad(-60,-7.0f,60,-5.0f, 0.008f, 0.6f);

    noTex();

    col(0.52f,0.52f,0.55f);
    drawFlatQuad( 5.0f,-60, 5.15f,60, 0.03f);
    drawFlatQuad(-5.15f,-60,-5.0f,60, 0.03f);
    drawFlatQuad(-60, 5.0f,60,5.15f,  0.03f);
    drawFlatQuad(-60,-5.15f,60,-5.0f, 0.03f);

    col(0.95f,0.95f,0.95f);
    drawFlatQuad(-5.0f,-60,-4.7f,60, 0.02f);
    drawFlatQuad( 4.7f,-60, 5.0f,60, 0.02f);
    drawFlatQuad(-60,-5.0f,60,-4.7f, 0.02f);
    drawFlatQuad(-60, 4.7f,60, 5.0f, 0.02f);

    col(0.95f,0.85f,0.05f);
    for(float z=-58;z<58;z+=3.8f) drawFlatQuad(-0.13f,z,0.13f,z+2.0f,0.025f);
    for(float x=-58;x<58;x+=3.8f) drawFlatQuad(x,-0.13f,x+2.0f,0.13f,0.025f);

    if(nightMode){ bindTex(TEX_ASPHALT_LIGHT); glColor3f(0.55f,0.55f,0.55f); }
    else          bindTex(TEX_ASPHALT_LIGHT);
    glEnable(GL_TEXTURE_2D);
    drawFlatTexQuad(-5,-5,5,5,0.015f,0.4f);
    noTex();

    col(0.92f,0.92f,0.92f);
    for(int i=0;i<5;i++){
        float xx=-4.0f+i*1.6f;
        drawFlatQuad(xx,5.0f,xx+0.9f,6.8f,0.03f);
        drawFlatQuad(xx,-6.8f,xx+0.9f,-5.0f,0.03f);
        drawFlatQuad(5.0f,xx,6.8f,xx+0.9f,0.03f);
        drawFlatQuad(-6.8f,xx,-5.0f,xx+0.9f,0.03f);
    }

    col(0.9f,0.8f,0.05f);
    for(float bz:{-18.0f,18.0f}){
        drawFlatQuad(7.2f,bz-2.8f,10.0f,bz+2.8f,0.035f);
        col(0,0,0);
        for(int h=0;h<6;h++)
            drawFlatQuad(7.25f+h*0.42f,bz-2.7f,7.38f+h*0.42f,bz+2.7f,0.04f);
        col(0.9f,0.8f,0.05f);
        drawFlatQuad(-10.0f,bz-2.8f,-7.2f,bz+2.8f,0.035f);
        col(0,0,0);
        for(int h=0;h<6;h++)
            drawFlatQuad(-10.0f+h*0.42f,bz-2.7f,-9.87f+h*0.42f,bz+2.7f,0.04f);
        col(0.9f,0.8f,0.05f);
    }
    glDisable(GL_TEXTURE_2D);
}

// ─────────────────────────────────────────────────────────────
//  BUILDINGS
// ─────────────────────────────────────────────────────────────
struct Building{ float x,z,w,d,h,r,g,b; int style; };
std::vector<Building> buildings;

void initBuildings()
{
    srand(42);
    auto rnd=[](float lo,float hi){ return lo+(hi-lo)*(float)rand()/RAND_MAX; };
    
    // Buildings positioned to leave large empty corners for amusement park
    float pos[][2]={
        {-11,-12}, {-16,-12}, {-11,-20}, {-16,-20},
        { 11,-12}, { 16,-12}, { 11,-20}, { 16,-20},
        {-11, 12}, {-16, 12}, {-11, 20}, {-16, 20}, 
        { 11, 12}, { 16, 12}, { 11, 20}, { 16, 20}
    };
    float pal[][3]={
        {0.38f,0.52f,0.72f},{0.70f,0.66f,0.58f},{0.52f,0.53f,0.56f},
        {0.40f,0.65f,0.62f},{0.75f,0.60f,0.50f}
    };
    for(auto&p:pos){
        Building b; b.x=p[0]; b.z=p[1];
        b.w=rnd(3,5); b.d=rnd(3,5); b.h=rnd(7,22);
        b.style=rand()%5;
        b.r=pal[b.style][0]; b.g=pal[b.style][1]; b.b=pal[b.style][2];
        buildings.push_back(b);
    }
    
    buildings.push_back({-12, 35, 5,5,26, 0.68f,0.62f,0.52f,1});
    buildings.push_back({ 12, 35, 5,5,20, 0.38f,0.55f,0.75f,0});
}

static void drawWallFace(float x0,float y0,float z0,
                          float x1,float y1,float z1,
                          float x2,float y2,float z2,
                          float x3,float y3,float z3,
                          float uMax,float vMax)
{
    glBegin(GL_QUADS);
    glTexCoord2f(0,0);    glVertex3f(x0,y0,z0);
    glTexCoord2f(uMax,0); glVertex3f(x1,y1,z1);
    glTexCoord2f(uMax,vMax);glVertex3f(x2,y2,z2);
    glTexCoord2f(0,vMax); glVertex3f(x3,y3,z3);
    glEnd();
}

void drawBuilding(const Building&b)
{
    glPushMatrix();
    glTranslatef(b.x,b.h/2,b.z);
    glEnable(GL_TEXTURE_2D);

    float dim = nightMode ? 0.50f : 1.0f;
    int wallTex = (b.style==0) ? TEX_GLASS   :
                  (b.style==1) ? TEX_BRICK    :
                  (b.style==2) ? TEX_METAL    : TEX_CONCRETE;
    bindTex(wallTex);
    glColor3f(b.r*dim, b.g*dim, b.b*dim);

    float hx=b.w/2, hy=b.h/2, hz=b.d/2;
    float uW=b.w*0.5f, uD=b.d*0.5f, uH=b.h*0.35f;

    glNormal3f(0,0,1); drawWallFace(-hx,-hy,hz, hx,-hy,hz, hx,hy,hz, -hx,hy,hz, uW,uH);
    glNormal3f(0,0,-1);drawWallFace( hx,-hy,-hz,-hx,-hy,-hz,-hx,hy,-hz, hx,hy,-hz, uW,uH);
    glNormal3f(-1,0,0);drawWallFace(-hx,-hy,-hz,-hx,-hy,hz,-hx,hy,hz,-hx,hy,-hz, uD,uH);
    glNormal3f(1,0,0); drawWallFace(hx,-hy,hz,hx,-hy,-hz,hx,hy,-hz,hx,hy,hz, uD,uH);

    bindTex(TEX_ROOF);
    glColor3f(0.9f*dim,0.9f*dim,0.9f*dim);
    glNormal3f(0,1,0);
    glBegin(GL_QUADS);
    glTexCoord2f(0,0);   glVertex3f(-hx,hy, hz);  glTexCoord2f(uW,0);  glVertex3f( hx,hy, hz);
    glTexCoord2f(uW,uD); glVertex3f( hx,hy,-hz);  glTexCoord2f(0,uD);  glVertex3f(-hx,hy,-hz);
    glEnd();

    noTex(); glDisable(GL_TEXTURE_2D);

    int floorsN=std::max(2,(int)(b.h/1.6f));
    int wCols  =std::max(2,(int)(b.w/1.1f));
    float fh=b.h/floorsN, ww2=b.w/wCols;

    for(int row=1;row<floorsN;row++){
        for(int c2=0;c2<wCols;c2++){
            bool lit = nightMode?(rand()%3!=0):true;
            float wc = nightMode?(lit?0.98f:0.05f):(0.80f);
            float wcR=wc, wcG=wc*(nightMode?0.88f:0.92f), wcB=nightMode?(lit?0.55f:0.05f):wc;
            glColor3f(wcR,wcG,wcB);
            float xx=-hx+c2*ww2+ww2*0.18f;
            float yy=-hy+row*fh+fh*0.12f;
            float ww=ww2*0.62f, wh=fh*0.52f;
            float zf=hz+0.02f;
            glBegin(GL_QUADS);
            glVertex3f(xx,yy,zf);glVertex3f(xx+ww,yy,zf);glVertex3f(xx+ww,yy+wh,zf);glVertex3f(xx,yy+wh,zf);
            glEnd();
            glBegin(GL_QUADS);
            glVertex3f(xx,yy,-zf);glVertex3f(xx+ww,yy,-zf);glVertex3f(xx+ww,yy+wh,-zf);glVertex3f(xx,yy+wh,-zf);
            glEnd();
        }
    }

    float lc=nightMode?0.15f:0.55f;
    glColor3f(lc,lc+0.05f,lc+0.15f);
    float lobbyZ=hz+0.03f;
    glBegin(GL_QUADS);
    glVertex3f(-hx+0.1f,-hy,lobbyZ);glVertex3f(hx-0.1f,-hy,lobbyZ);
    glVertex3f(hx-0.1f,-hy+fh*0.9f,lobbyZ);glVertex3f(-hx+0.1f,-hy+fh*0.9f,lobbyZ);
    glEnd();

    glEnable(GL_TEXTURE_2D); bindTex(TEX_CONCRETE);
    glColor3f(0.45f*dim,0.45f*dim,0.48f*dim);
    glTranslatef(0,hy,0);
    drawBoxTex(hx*0.28f,0.9f,hz*0.28f,1.0f);
    glDisable(GL_TEXTURE_2D); noTex();

    col(0.6f,0.6f,0.65f);
    glPushMatrix();glTranslatef(0,1.5f,0);drawCylY(0.04f,3.0f);glPopMatrix();
    if(nightMode){
        col(1.0f,0.1f,0.1f);
        glPushMatrix();glTranslatef(0,3.1f,0);glutSolidSphere(0.14,8,8);glPopMatrix();
    }
    glPopMatrix();
}

// ─────────────────────────────────────────────────────────────
//  STREET LAMPS
// ─────────────────────────────────────────────────────────────
struct Lamp{float x,z,rot;};
std::vector<Lamp> lamps;

void initLamps()
{
    for(float z=-38;z<=38;z+=7){
        if(fabsf(z)<7.5f) continue;
        if(fabsf(z)>15.5f&&fabsf(z)<21.0f) continue;
        lamps.push_back({ 6.8f,z,  0});
        lamps.push_back({-6.8f,z,180});
    }
    for(float x=-38;x<=38;x+=7){
        if(fabsf(x)<7.5f) continue;
        if(fabsf(x)>15.5f&&fabsf(x)<21.0f) continue;
        lamps.push_back({x, 6.8f, 90});
        lamps.push_back({x,-6.8f,270});
    }
}

void drawLamp(float x,float z,float rot)
{
    glPushMatrix(); glTranslatef(x,0,z); glRotatef(rot,0,1,0);
    noTex(); glDisable(GL_TEXTURE_2D);
    col(0.50f,0.52f,0.55f);
    glPushMatrix();glTranslatef(0,3.5f,0);drawCylY(0.08f,7.0f);glPopMatrix();
    col(0.45f,0.47f,0.50f);
    glPushMatrix();glTranslatef(0,6.9f,0);glRotatef(-90,0,0,1);drawCylY(0.05f,1.0f);glPopMatrix();
    if(nightMode) col(1.0f,0.96f,0.72f); else col(0.80f,0.82f,0.85f);
    glPushMatrix();glTranslatef(0.5f,6.9f,0);drawBox(0.3f,0.1f,0.12f);glPopMatrix();
    if(nightMode){
        col(1.0f,0.95f,0.6f);
        glPushMatrix();glTranslatef(0.5f,6.7f,0);glutSolidSphere(0.22,10,10);glPopMatrix();
    }
    glPopMatrix();
}

// ─────────────────────────────────────────────────────────────
//  TREES
// ─────────────────────────────────────────────────────────────
struct Tree{float x,z,h;int type;};
std::vector<Tree> trees;

void initTrees()
{
    srand(77);
    auto rh=[](){ return 2.8f+1.4f*(float)rand()/RAND_MAX; };
    for(float z=-38;z<=38;z+=5){
        if(fabsf(z)<8.0f) continue;
        if(fabsf(z)>12.0f && fabsf(z)<17.0f) continue; 
        if(fabsf(z)>20.0f && fabsf(z)<24.0f) continue; 
        trees.push_back({ 9.5f,z,rh(),rand()%2});
        trees.push_back({-9.5f,z,rh(),rand()%2});
    }
    for(float x=-38;x<=38;x+=5){
        if(fabsf(x)<8.0f) continue;
        if(fabsf(x)>12.0f && fabsf(x)<18.0f) continue;
        trees.push_back({x, 9.5f,rh(),rand()%2});
        trees.push_back({x,-9.5f,rh(),rand()%2});
    }
}

void drawTree(const Tree&t)
{
    glPushMatrix(); glTranslatef(t.x,0,t.z);
    glEnable(GL_TEXTURE_2D); bindTex(TEX_BARK);
    glColor3f(1,1,1);
    glPushMatrix();glTranslatef(0,t.h*0.3f,0);drawCylY(0.13f,t.h*0.6f);glPopMatrix();
    noTex(); glDisable(GL_TEXTURE_2D);

    if(t.type==0){
        for(int i=0;i<4;i++){
            float yy=t.h*0.45f+i*t.h*0.18f, rad=0.95f-i*0.20f;
            if(nightMode) col(0.04f,0.16f,0.04f);
            else col(0.12f+i*0.04f,0.48f-i*0.05f,0.08f);
            glPushMatrix();glTranslatef(0,yy,0);glRotatef(-90,1,0,0);
            GLUquadric*q=gluNewQuadric();gluCylinder(q,rad,0,t.h*0.40f,14,1);gluDeleteQuadric(q);
            glPopMatrix();
        }
    } else {
        float tops[][3]={{0,t.h*0.85f,0},{0.2f,t.h*0.78f,0.2f},{-0.15f,t.h*0.80f,-0.15f}};
        for(auto&c:tops){
            if(nightMode) col(0.04f,0.18f,0.04f);
            else col(0.15f,0.52f,0.10f);
            glPushMatrix();glTranslatef(c[0],c[1],c[2]);glutSolidSphere(t.h*0.28f,14,10);glPopMatrix();
        }
    }
    glPopMatrix();
}

// ─────────────────────────────────────────────────────────────
//  BENCH & SHELTER
// ─────────────────────────────────────────────────────────────
void drawBench(float x,float y,float z,float rotY)
{
    noTex(); glDisable(GL_TEXTURE_2D);
    glPushMatrix(); glTranslatef(x,y,z); glRotatef(rotY,0,1,0);
    glEnable(GL_TEXTURE_2D); bindTex(TEX_BARK);
    glColor3f(0.85f,0.72f,0.55f);
    glPushMatrix();glTranslatef(0,0.42f,0);drawBoxTex(0.70f,0.05f,0.25f,1);glPopMatrix();
    glPushMatrix();glTranslatef(0,0.72f,-0.22f);drawBoxTex(0.70f,0.16f,0.04f,1);glPopMatrix();
    noTex(); glDisable(GL_TEXTURE_2D);
    col(0.35f,0.35f,0.38f);
    for(int sx:{-1,1}) for(int sz:{-1,1}){
        glPushMatrix();glTranslatef(sx*0.55f,0.20f,sz*0.18f);drawCylY(0.04f,0.40f);glPopMatrix();
    }
    glPopMatrix();
}

void drawBusShelter(float x,float y,float z,float rotY)
{
    noTex(); glDisable(GL_TEXTURE_2D);
    glPushMatrix(); glTranslatef(x,y,z); glRotatef(rotY,0,1,0);

    glEnable(GL_TEXTURE_2D); bindTex(TEX_GLASS);
    glColor3f(0.65f,0.82f,0.95f);
    glPushMatrix();glTranslatef(0,1.1f,-0.05f);drawBoxTex(1.5f,1.1f,0.05f,0.5f);glPopMatrix();
    for(int sx:{-1,1}){
        glPushMatrix();glTranslatef(sx*1.5f,1.1f,0.5f);drawBoxTex(0.05f,1.1f,0.55f,0.5f);glPopMatrix();
    }

    bindTex(TEX_METAL);
    glColor3f(0.55f,0.57f,0.62f);
    glPushMatrix();glTranslatef(0,2.3f,0.5f);drawBoxTex(1.6f,0.06f,0.62f,1);glPopMatrix();

    noTex(); glDisable(GL_TEXTURE_2D);
    col(0.40f,0.42f,0.45f);
    for(int sx:{-1,1}){
        glPushMatrix();glTranslatef(sx*1.45f,1.1f,0);drawCylY(0.06f,2.2f);glPopMatrix();
    }
    col(0.9f,0.2f,0.2f);
    glPushMatrix();glTranslatef(0,2.45f,0);drawBox(0.4f,0.15f,0.08f);glPopMatrix();
    col(1,1,1);
    glPushMatrix();glTranslatef(0,2.45f,0.09f);drawBox(0.3f,0.08f,0.01f);glPopMatrix();

    drawBench(0,0,0.3f,0);
    glPopMatrix();
}

// ─────────────────────────────────────────────────────────────
//  PERSON
// ─────────────────────────────────────────────────────────────
struct PersonDef{float x,z,rot,sR,sG,sB,pR,pG,pB;bool sitting;};
std::vector<PersonDef> people;

void drawPerson(const PersonDef&p)
{
    noTex(); glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    float yB=p.sitting?0.42f:0;
    glTranslatef(p.x,yB,p.z); glRotatef(p.rot,0,1,0);
    float sc=p.sitting?0.85f:1.0f; glScalef(sc,sc,sc);
    
    col(p.pR,p.pG,p.pB);
    if(!p.sitting){ for(int lx:{-1,1}){ glPushMatrix();glTranslatef(lx*0.09f,0.45f,0);drawCylY(0.08f,0.90f);glPopMatrix(); } }
    else{ for(int lx:{-1,1}){ glPushMatrix();glTranslatef(lx*0.12f,0.04f,0.18f);drawBox(0.08f,0.07f,0.25f);glPopMatrix(); } }
    
    col(p.sR,p.sG,p.sB);
    glPushMatrix();glTranslatef(0,p.sitting?0.34f:0.95f,0);drawBox(0.18f,0.28f,0.12f);glPopMatrix();
    
    col(p.sR*0.85f,p.sG*0.85f,p.sB*0.85f);
    for(int ax:{-1,1}){ glPushMatrix();glTranslatef(ax*0.26f,p.sitting?0.34f:0.95f,0);drawCylY(0.06f,0.52f);glPopMatrix(); }
    
    col(0.85f,0.68f,0.52f);
    glPushMatrix();glTranslatef(0,p.sitting?0.78f:1.38f,0);glutSolidSphere(0.14,10,8);glPopMatrix();
    col(0.15f,0.10f,0.05f);
    glPushMatrix();glTranslatef(0,p.sitting?0.87f:1.47f,0);glutSolidSphere(0.10,10,8);glPopMatrix();
    glPopMatrix();
}

void initPeople()
{
    people.clear();
    people.push_back({ 7.2f, -15.0f, 270, 0.8f,0.3f,0.2f, 0.1f,0.1f,0.3f, true});
    people.push_back({ 7.2f,  15.0f, 270, 0.2f,0.4f,0.8f, 0.2f,0.2f,0.2f, true});
    people.push_back({-7.2f, -15.0f,  90, 0.3f,0.7f,0.3f, 0.2f,0.2f,0.3f, true});
    people.push_back({-7.2f,  15.0f,  90, 0.7f,0.5f,0.2f, 0.1f,0.1f,0.1f, true});
    people.push_back({ 7.0f, -22.0f, 270, 0.5f,0.2f,0.6f, 0.1f,0.1f,0.2f, true});
    people.push_back({-7.0f,  22.0f,  90, 0.9f,0.6f,0.3f, 0.2f,0.2f,0.1f, true});
    people.push_back({ 6.0f, -14.0f, 200, 0.9f,0.9f,0.2f, 0.3f,0.1f,0.1f, false});
    people.push_back({-6.0f,  16.0f,  45, 0.4f,0.4f,0.8f, 0.2f,0.15f,0.1f, false});
    people.push_back({ 6.5f,  21.0f, 310, 0.5f,0.5f,0.5f, 0.2f,0.2f,0.3f, false});
    people.push_back({-6.5f, -21.0f, 120, 0.8f,0.5f,0.6f, 0.15f,0.1f,0.3f, false});
}

void drawWaitingZones()
{
    drawBusShelter( 7.5f, 0, -15, 270); 
    drawBusShelter( 7.5f, 0,  15, 270);
    drawBusShelter(-7.5f, 0, -15,  90); 
    drawBusShelter(-7.5f, 0,  15,  90);

    drawBench( 7.0f, 0, -22, 270); 
    drawBench( 7.0f, 0,  22, 270);
    drawBench(-7.0f, 0, -22,  90);  
    drawBench(-7.0f, 0,  22,  90);

    for(auto&p:people) drawPerson(p);
}

// ─────────────────────────────────────────────────────────────
//  NEW AMUSEMENT OBJECTS
// ─────────────────────────────────────────────────────────────

// 1. Rock Climbing Wall (Bottom-Left: -28, 0, 28)
void drawRockClimbingWall() 
{
    noTex(); glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glTranslatef(-28, 0, 28);
    glRotatef(45, 0, 1, 0); 
    
    // Support structure
    col(0.3f, 0.3f, 0.3f);
    glPushMatrix(); glTranslatef(0, 4.0f, -0.6f); drawBox(3.0f, 4.0f, 0.4f); glPopMatrix();
    
    // Slanted climbing face
    col(0.6f, 0.5f, 0.4f); 
    glPushMatrix();
    glTranslatef(0, 4.0f, 0);
    glRotatef(-10, 1, 0, 0); 
    drawBox(3.0f, 4.0f, 0.2f);
    
    // Colored holds using procedural hash (stable random positions)
    for(int i=0; i<45; i++) {
        float hx = -2.5f + 5.0f * hash(i, 10);
        float hy = -3.5f + 7.0f * hash(i, 20);
        col(hash(i,30), hash(i,40), hash(i,50));
        glPushMatrix(); 
        glTranslatef(hx, hy, 0.25f); 
        glutSolidSphere(0.12, 8, 8); 
        glPopMatrix();
    }
    glPopMatrix();
    glPopMatrix();
}

// 2. Cable Car (Top-Left: From (-35,0,-35) to (-15,0,-35))
void drawCableCar() 
{
    noTex(); glDisable(GL_TEXTURE_2D);
    
    // Towers
    col(0.4f, 0.4f, 0.45f);
    glPushMatrix(); glTranslatef(-35, 6, -35); drawBox(0.4f, 6.0f, 0.4f); glPopMatrix();
    glPushMatrix(); glTranslatef(-15, 6, -35); drawBox(0.4f, 6.0f, 0.4f); glPopMatrix();

    // Connecting Cable
    col(0.1f, 0.1f, 0.1f);
    glBegin(GL_LINES);
    glVertex3f(-35, 12, -35);
    glVertex3f(-15, 12, -35);
    glEnd();

    // Oscillating Cabin Position
    float t = (sinf(cableCarAnim) + 1.0f) / 2.0f; // Range 0 to 1
    float cx = -35 + t * 20;

    glPushMatrix();
    glTranslatef(cx, 12, -35);
    
    // Hanger pole
    col(0.2f, 0.2f, 0.2f);
    glBegin(GL_LINES); glVertex3f(0,0,0); glVertex3f(0,-2.0f,0); glEnd();
    
    // Cabin Body
    glTranslatef(0, -2.5f, 0);
    col(0.85f, 0.2f, 0.2f); 
    drawBox(1.2f, 0.8f, 0.8f);
    
    // Windows
    col(0.6f, 0.8f, 0.9f);
    glPushMatrix(); glTranslatef(0, 0.2f,  0.81f); drawBox(0.9f, 0.4f, 0.05f); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 0.2f, -0.81f); drawBox(0.9f, 0.4f, 0.05f); glPopMatrix();
    
    glPopMatrix();
}

// 3. Roller Coaster (Top-Right: Center 28, 0, -28)
void drawRollerCoaster() 
{
    noTex(); glDisable(GL_TEXTURE_2D);
    float cx = 28.0f, cz = -28.0f, R = 8.0f;

    // Track Pillars
    col(0.5f, 0.5f, 0.5f);
    for(int i=0; i<16; i++) {
        float a = i * PI / 8.0f;
        float px = cx + R * cosf(a);
        float pz = cz + R * sinf(a);
        float py = 6.0f + 3.0f * sinf(3.0f * a); // Wavy height
        glPushMatrix(); 
        glTranslatef(px, py/2.0f, pz); 
        drawBox(0.15f, py/2.0f, 0.15f); 
        glPopMatrix();
    }

    // Wavy Track Line
    col(0.7f, 0.1f, 0.1f);
    glBegin(GL_LINE_LOOP);
    for(int i=0; i<60; i++) {
        float a = i * PI / 30.0f;
        float px = cx + R * cosf(a);
        float pz = cz + R * sinf(a);
        float py = 6.0f + 3.0f * sinf(3.0f * a);
        glVertex3f(px, py, pz);
    }
    glEnd();

    // Moving Cart Position
    float a = fmodf(coasterAnim, 2.0f * PI);
    float px = cx + R * cosf(a);
    float pz = cz + R * sinf(a);
    float py = 6.0f + 3.0f * sinf(3.0f * a);

    // Calculate rotation angles (Tangent of the curve)
    float dx = -R * sinf(a);
    float dz = R * cosf(a);
    float dy = 9.0f * cosf(3.0f * a); // Derivative of 3*sin(3a)
    float angleY = atan2f(dx, dz) * 180.0f / PI; 
    float distXZ = sqrtf(dx*dx + dz*dz);
    float angleX = atan2f(dy, distXZ) * 180.0f / PI; 

    glPushMatrix();
    glTranslatef(px, py + 0.4f, pz);
    glRotatef(angleY, 0, 1, 0);
    glRotatef(-angleX, 1, 0, 0); 

    // Cart Body (Front)
    col(0.1f, 0.3f, 0.8f);
    drawBox(0.5f, 0.4f, 0.8f);
    // Cart Body (Back)
    glTranslatef(0, 0, -1.8f);
    col(0.2f, 0.4f, 0.9f);
    drawBox(0.5f, 0.4f, 0.8f);

    glPopMatrix();
}

// ─────────────────────────────────────────────────────────────
//  FOUNTAIN
// ─────────────────────────────────────────────────────────────
void drawFountain()
{
    noTex(); glDisable(GL_TEXTURE_2D);
    glPushMatrix(); glTranslatef(0,0,0); // Centralized for better visual

    col(0.65f,0.65f,0.68f);
    glPushMatrix();glTranslatef(0,0.30f,0);drawCylY(1.55f,0.60f,32);glPopMatrix();

    glEnable(GL_TEXTURE_2D);
    bindTex(TEX_WATER);
    if(nightMode) glColor3f(0.35f,0.60f,0.90f);
    else          glColor3f(0.55f,0.88f,1.00f);
    drawWaterTexQuad(-1.40f,-1.40f, 1.40f, 1.40f, 0.58f, 0.55f);
    noTex(); glDisable(GL_TEXTURE_2D);

    col(0.72f,0.72f,0.75f);
    glPushMatrix();glTranslatef(0,0.85f,0);drawCylY(0.14f,1.0f);glPopMatrix();
    glPushMatrix();glTranslatef(0,1.38f,0);drawDisk(0.40f,20);glPopMatrix();

    if(nightMode) col(0.4f,0.7f,1.0f); else col(0.5f,0.85f,1.0f);
    glPushMatrix();glTranslatef(0,1.55f,0);glutSolidSphere(0.25,16,12);glPopMatrix();

    glPopMatrix();
}

// ─────────────────────────────────────────────────────────────
//  CARS
// ─────────────────────────────────────────────────────────────
void drawCar(float x,float y,float z,float rotY,float cr,float cg,float cb)
{
    noTex(); glDisable(GL_TEXTURE_2D);
    glPushMatrix(); glTranslatef(x,y,z); glRotatef(rotY,0,1,0);

    col(cr,cg,cb);
    drawBox(0.75f,0.30f,1.50f);

    col(cr*0.78f,cg*0.78f,cb*0.78f);
    glPushMatrix();glTranslatef(0,0.47f,0.05f);drawBox(0.58f,0.24f,0.80f);glPopMatrix();

    col(0.15f,0.22f,0.35f);
    glPushMatrix();glTranslatef(0,0.47f,-0.72f);drawBox(0.52f,0.22f,0.02f);glPopMatrix();
    glPushMatrix();glTranslatef(0,0.47f, 0.82f);drawBox(0.52f,0.22f,0.02f);glPopMatrix();

    col(0.18f,0.25f,0.38f);
    for(int sx:{-1,1}){
        glPushMatrix();glTranslatef(sx*0.76f,0.47f,0.05f);drawBox(0.02f,0.20f,0.55f);glPopMatrix();
    }

    col(0.08f,0.08f,0.08f);
    for(int sx:{-1,1}) for(int sz:{-1,1}){
        glPushMatrix();glTranslatef(sx*0.68f,-0.22f,sz*0.95f);
        glRotatef(90,0,0,1);
        GLUquadric*q=gluNewQuadric();
        gluCylinder(q,0.24f,0.24f,0.16f,14,1);
        col(0.55f,0.55f,0.58f); gluDisk(q,0,0.12f,14,1);
        col(0.08f,0.08f,0.08f); gluDisk(q,0,0.24f,14,1);
        gluDeleteQuadric(q);
        glPopMatrix();
    }

    if(nightMode){ col(1,1,0.85f); } else { col(0.92f,0.92f,0.92f); }
    glPushMatrix();glTranslatef(-0.40f,-0.02f,-1.53f);glutSolidSphere(0.09,8,8);glPopMatrix();
    glPushMatrix();glTranslatef( 0.40f,-0.02f,-1.53f);glutSolidSphere(0.09,8,8);glPopMatrix();
    col(0.9f,0.1f,0.1f);
    glPushMatrix();glTranslatef(-0.40f,-0.02f, 1.53f);glutSolidSphere(0.07,8,8);glPopMatrix();
    glPushMatrix();glTranslatef( 0.40f,-0.02f, 1.53f);glutSolidSphere(0.07,8,8);glPopMatrix();

    glPopMatrix();
}

void drawParkedCars()
{
    drawCar( 8.6f,0.52f,-18,  0, 0.7f,0.1f,0.1f);
    drawCar( 8.6f,0.52f, 18,  0, 0.1f,0.3f,0.8f);
    drawCar(-8.6f,0.52f,-18,180, 0.2f,0.7f,0.2f);
    drawCar(-8.6f,0.52f, 18,180, 0.8f,0.6f,0.1f);
}

void drawTraffic()
{
    float yy=0.52f, wZ=70;
    drawCar(-2.0f,yy,fmod(carOffsetNS,   wZ)-35,  0,  0.85f,0.15f,0.15f);
    drawCar(-2.0f,yy,fmod(carOffsetNS+18,wZ)-35,  0,  0.15f,0.4f, 0.9f);
    drawCar(-2.0f,yy,fmod(carOffsetNS+34,wZ)-35,  0,  0.9f, 0.7f, 0.1f);
    drawCar( 2.0f,yy,fmod(-carOffsetNS+35,wZ)-35,180, 0.2f, 0.75f,0.2f);
    drawCar( 2.0f,yy,fmod(-carOffsetNS+17,wZ)-35,180, 0.7f, 0.2f, 0.7f);
    drawCar(fmod(carOffsetEW,   wZ)-35,yy,-2.0f, 90, 0.55f,0.25f,0.85f);
    drawCar(fmod(carOffsetEW+20,wZ)-35,yy,-2.0f, 90, 0.9f, 0.4f, 0.1f);
    drawCar(fmod(-carOffsetEW+35,wZ)-35,yy, 2.0f,270, 0.2f, 0.8f, 0.6f);
    drawCar(fmod(-carOffsetEW+18,wZ)-35,yy, 2.0f,270, 0.5f, 0.5f, 0.9f);
}

// ─────────────────────────────────────────────────────────────
//  TRAFFIC LIGHT
// ─────────────────────────────────────────────────────────────
void drawTrafficLight(float x,float z,float rotY)
{
    noTex(); glDisable(GL_TEXTURE_2D);
    glPushMatrix(); glTranslatef(x,0,z); glRotatef(rotY,0,1,0);
    col(0.35f,0.35f,0.38f);
    glPushMatrix();glTranslatef(0,2.5f,0);drawCylY(0.07f,5.0f);glPopMatrix();
    col(0.15f,0.15f,0.18f);
    glPushMatrix();glTranslatef(0,5.2f,0);drawBox(0.22f,0.55f,0.18f);glPopMatrix();
    bool isRed=(fmod(tlTimer,6.0f)<3.0f);
    col(isRed?1.0f:0.25f,0.05f,0.05f);
    glPushMatrix();glTranslatef(0,5.62f,0.20f);glutSolidSphere(0.10,10,8);glPopMatrix();
    col((!isRed&&fmod(tlTimer,6.0f)<4.2f)?0.0f:0.9f,0.7f,0.0f);
    glPushMatrix();glTranslatef(0,5.22f,0.20f);glutSolidSphere(0.10,10,8);glPopMatrix();
    col(0.05f,isRed?0.15f:0.9f,0.05f);
    glPushMatrix();glTranslatef(0,4.82f,0.20f);glutSolidSphere(0.10,10,8);glPopMatrix();
    glPopMatrix();
}

// ─────────────────────────────────────────────────────────────
//  LIGHTING
// ─────────────────────────────────────────────────────────────
void setupLighting()
{
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0);
    if(nightMode){
        GLfloat a[]={0.04f,0.04f,0.10f,1},d[]={0.12f,0.12f,0.28f,1},
                s[]={0.08f,0.08f,0.18f,1},p[]={-25,65,-25,1};
        glLightfv(GL_LIGHT0,GL_AMBIENT,a); glLightfv(GL_LIGHT0,GL_DIFFUSE,d);
        glLightfv(GL_LIGHT0,GL_SPECULAR,s); glLightfv(GL_LIGHT0,GL_POSITION,p);
        glEnable(GL_LIGHT1);
        GLfloat la[]={0.28f,0.26f,0.14f,1},ld[]={0.75f,0.70f,0.38f,1},lp[]={0,7,0,1};
        glLightfv(GL_LIGHT1,GL_AMBIENT,la); glLightfv(GL_LIGHT1,GL_DIFFUSE,ld);
        glLightfv(GL_LIGHT1,GL_POSITION,lp);
        glLightf(GL_LIGHT1,GL_CONSTANT_ATTENUATION,1);
        glLightf(GL_LIGHT1,GL_LINEAR_ATTENUATION,0.04f);
        glLightf(GL_LIGHT1,GL_QUADRATIC_ATTENUATION,0.008f);
    } else {
        GLfloat a[]={0.32f,0.32f,0.32f,1},d[]={1.0f,0.96f,0.86f,1},
                s[]={0.75f,0.75f,0.75f,1},p[]={35,65,-65,1};
        glLightfv(GL_LIGHT0,GL_AMBIENT,a); glLightfv(GL_LIGHT0,GL_DIFFUSE,d);
        glLightfv(GL_LIGHT0,GL_SPECULAR,s); glLightfv(GL_LIGHT0,GL_POSITION,p);
        glDisable(GL_LIGHT1);
    }
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT,GL_AMBIENT_AND_DIFFUSE);
}

// ─────────────────────────────────────────────────────────────
//  FOG
// ─────────────────────────────────────────────────────────────
void setupFog()
{
    if(fogEnabled){
        glEnable(GL_FOG);
        GLfloat fc[4];
        if(nightMode){fc[0]=0.04f;fc[1]=0.04f;fc[2]=0.14f;fc[3]=1;}
        else         {fc[0]=0.78f;fc[1]=0.84f;fc[2]=0.92f;fc[3]=1;}
        glFogfv(GL_FOG_COLOR,fc);
        glFogi(GL_FOG_MODE,GL_LINEAR);
        glFogf(GL_FOG_START,18); glFogf(GL_FOG_END,60);
    } else glDisable(GL_FOG);
}

// ─────────────────────────────────────────────────────────────
//  HUD
// ─────────────────────────────────────────────────────────────
void drawText2D(float x,float y,const char*s,void*font=GLUT_BITMAP_9_BY_15)
{ glRasterPos2f(x,y); while(*s) glutBitmapCharacter(font,*s++); }

void drawHUD()
{
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_TEXTURE_2D);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
    gluOrtho2D(0,winW,0,winH);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();

    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0,0,0,0.50f);
    glBegin(GL_QUADS);
    glVertex2f(0,winH);glVertex2f(winW,winH);glVertex2f(winW,winH-68);glVertex2f(0,winH-68);
    glEnd();
    glDisable(GL_BLEND);

    glColor3f(1.0f,0.85f,0.0f);
    drawText2D(12,winH-22,"3D Modern City + Amusement Objects | OpenGL");
    glColor3f(0.85f,0.85f,0.85f);
    drawText2D(12,winH-42,"W/S: Move   A/D: Strafe   Arrow Keys: Look Around");
    drawText2D(12,winH-60,"N: Night   M: Day   F: Fog   R: Reset   ESC: Quit");

    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0,0,0,0.45f);
    glBegin(GL_QUADS);glVertex2f(0,0);glVertex2f(380,0);glVertex2f(380,22);glVertex2f(0,22);glEnd();
    glDisable(GL_BLEND);
    char buf[120];
    sprintf(buf,"Mode: %s   Fog: %s", nightMode?"NIGHT":"DAY", fogEnabled?"ON":"OFF");
    glColor3f(0.4f,1.0f,0.4f); drawText2D(10,6,buf);

    glMatrixMode(GL_PROJECTION);glPopMatrix();
    glMatrixMode(GL_MODELVIEW);glPopMatrix();
    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
}

// ─────────────────────────────────────────────────────────────
//  DISPLAY
// ─────────────────────────────────────────────────────────────
void display()
{
    if(nightMode) glClearColor(0.02f,0.03f,0.10f,1);
    else          glClearColor(0.50f,0.76f,0.96f,1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    float rY=camAngleY*PI/180,rX=camAngleX*PI/180;
    float lx=sinf(rY)*cosf(rX),ly=sinf(rX),lz=-cosf(rY)*cosf(rX);
    gluLookAt(camX,camY,camZ,camX+lx,camY+ly,camZ+lz,0,1,0);

    setupLighting(); setupFog();
    glEnable(GL_TEXTURE_2D);

    drawSky();
    drawGround();

    for(auto&b:buildings) drawBuilding(b);
    for(auto&l:lamps)     drawLamp(l.x,l.z,l.rot);
    for(auto&t:trees)     drawTree(t);

    drawFountain();
    drawWaitingZones();
    
    // NEW AMUSEMENT CALLS
    drawRockClimbingWall();
    drawCableCar();
    drawRollerCoaster();

    drawTrafficLight( 5.5f, 5.5f, 45);
    drawTrafficLight(-5.5f, 5.5f,135);
    drawTrafficLight( 5.5f,-5.5f,315);
    drawTrafficLight(-5.5f,-5.5f,225);

    drawParkedCars();
    drawTraffic();

    glDisable(GL_TEXTURE_2D);
    drawHUD();
    glutSwapBuffers();
}

void reshape(int w,int h)
{
    winW=w;winH=h;
    glViewport(0,0,w,h);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();
    gluPerspective(58.0,(double)w/h,0.1,220.0);
    glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key,int,int)
{
    float ry=camAngleY*PI/180,dx=sinf(ry),dz=-cosf(ry);
    switch(key){
    case'w':case'W':camX+=dx*camSpeed;camZ+=dz*camSpeed;break;
    case's':case'S':camX-=dx*camSpeed;camZ-=dz*camSpeed;break;
    case'a':case'A':camX-=dz*camSpeed;camZ+=dx*camSpeed;break;
    case'd':case'D':camX+=dz*camSpeed;camZ-=dx*camSpeed;break;
    case'n':case'N':nightMode=true; break;
    case'm':case'M':nightMode=false;break;
    case'f':case'F':fogEnabled=!fogEnabled;break;
    case'r':case'R':camX=0;camY=3.5f;camZ=22;camAngleY=0;camAngleX=-12;break;
    case 27:exit(0);
    }
    glutPostRedisplay();
}

void specialKeys(int key,int,int)
{
    switch(key){
    case GLUT_KEY_LEFT: camAngleY-=3;break;
    case GLUT_KEY_RIGHT:camAngleY+=3;break;
    case GLUT_KEY_UP:   camAngleX+=2;if(camAngleX>85)camAngleX=85;break;
    case GLUT_KEY_DOWN: camAngleX-=2;if(camAngleX<-85)camAngleX=-85;break;
    }
    glutPostRedisplay();
}

void timer(int)
{
    carOffsetNS  += 0.14f;
    carOffsetEW  += 0.16f;
    tlTimer      += 0.016f;
    waterAnim    += 0.012f;   
    cableCarAnim += 0.02f;   // NEW: Animate cable car
    coasterAnim  += 0.04f;   // NEW: Animate roller coaster cart

    if(waterAnim > 100.0f) waterAnim = 0.0f;  
    
    glutPostRedisplay();
    glutTimerFunc(16,timer,0);
}

int main(int argc,char**argv)
{
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH);
    glutInitWindowSize(winW,winH);
    glutInitWindowPosition(60,40);
    glutCreateWindow("3D Modern City Environment - OpenGL [v4.1]");
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);
    initTextures();
    initBuildings(); initLamps(); initTrees(); initPeople();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutTimerFunc(16,timer,0);
    glutMainLoop();
    return 0;
}