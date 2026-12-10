#include "gfx.h"
#include <pspgu.h>
#include <pspdisplay.h>
#include <math.h>
#include <string.h>
#define FB_BYTES (512*272*4)
#define LIMIT 24000
static unsigned int list[262144] __attribute__((aligned(16)));
typedef struct {uint32_t color;float x,y,z;} Vertex;
static Vertex *v;static int n;
void gfx_init(void){sceGuInit();sceGuStart(GU_DIRECT,list);sceGuDrawBuffer(GU_PSM_8888,(void*)0,512);sceGuDispBuffer(480,272,(void*)FB_BYTES,512);sceGuOffset(2048-240,2048-136);sceGuViewport(2048,2048,480,272);sceGuScissor(0,0,480,272);sceGuEnable(GU_SCISSOR_TEST);sceGuDisable(GU_DEPTH_TEST);sceGuDisable(GU_TEXTURE_2D);sceGuDisable(GU_CULL_FACE);sceGuDisable(GU_BLEND);sceGuShadeModel(GU_FLAT);sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuDisplay(GU_TRUE);}
void gfx_shutdown(void){sceGuDisplay(GU_FALSE);sceGuTerm();}
void gfx_begin(uint32_t bg){sceGuStart(GU_DIRECT,list);sceGuClearColor(bg);sceGuClear(GU_COLOR_BUFFER_BIT);v=sceGuGetMemory(LIMIT*sizeof(Vertex));n=0;}
void gfx_end(void){if(n)sceGuDrawArray(GU_TRIANGLES,GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D,n,0,v);sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuSwapBuffers();}
int gfx_vertices(void){return n;}
void tri(float x,float y,float a,float b,float d,float e,uint32_t c){if(n+3>LIMIT)return;v[n++]=(Vertex){c,x,y,0};v[n++]=(Vertex){c,a,b,0};v[n++]=(Vertex){c,d,e,0};}
void rect(float x,float y,float w,float h,uint32_t c){if(w<=0||h<=0||x+w<0||x>480||y+h<0||y>272)return;tri(x,y,x+w,y,x+w,y+h,c);tri(x,y,x+w,y+h,x,y+h,c);}
void outline(float x,float y,float w,float h,uint32_t c){rect(x,y,w,1,c);rect(x,y+h-1,w,1,c);rect(x,y,1,h,c);rect(x+w-1,y,1,h,c);}
/* 5x7 glyphs; rows encoded in five low bits. Original bitmap lettering. */
static const unsigned char glyph[37][7]={
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},{0,0,0,0,0,0,0}};
static int bits(char ch,int r){if(ch>='a'&&ch<='z')ch-=32;if(ch>='A'&&ch<='Z')return glyph[ch-'A'][r];if(ch>='0'&&ch<='9')return glyph[ch-'0'+26][r];switch(ch){case ' ':return 0;case '-':return r==3?14:0;case '+':return r==3?14:r>=1&&r<=5?4:0;case ':':return r==2||r==5?4:0;case '.':return r==6?4:0;case '/':return 1<<(r*4/6);case '%':{static const int p[]={25,26,2,4,8,11,19};return p[r];}case '<':return r<4?1<<(r):1<<(6-r);case '>':return r<4?16>>r:16>>(6-r);case '!':return r<5||r==6?4:0;default:return 0;}}
void label(int x,int y,int s,uint32_t c,const char*t){for(;*t;t++,x+=6*s)for(int r=0;r<7;r++){int p=bits(*t,r);for(int col=0;col<5;){if(!(p&(16>>col))){col++;continue;}int start=col;while(col<5&&(p&(16>>col)))col++;rect(x+start*s,y+r*s,(col-start)*s,s,c);}}}
void centered(int y,int s,uint32_t c,const char*t){label((480-(int)strlen(t)*6*s+s)/2,y,s,c,t);}
void cube(float x,float y,float a,uint32_t c){float cs=cosf(a),sn=sinf(a),px[4],py[4];for(int i=0;i<4;i++){float u=(i==0||i==3)?-10:10,w=i<2?-10:10;px[i]=x+10+u*cs-w*sn;py[i]=y+10+u*sn+w*cs;}tri(px[0],py[0],px[1],py[1],px[2],py[2],c);tri(px[0],py[0],px[2],py[2],px[3],py[3],c);for(int i=0;i<4;i++){px[i]=x+10+(px[i]-x-10)*.65f;py[i]=y+10+(py[i]-y-10)*.65f;}tri(px[0],py[0],px[1],py[1],px[2],py[2],RGB(17,26,49));tri(px[0],py[0],px[2],py[2],px[3],py[3],RGB(17,26,49));}
