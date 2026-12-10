#include "core.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
const int bpms[TRACKS]={120,140,150};
const char *level_names[LEVELS]={"NEON AWAKENING","CIRCUIT BREAKER","HYPERDRIVE","CUSTOM LEVEL"};
static void put(Level*l,int c,int r,int t){if(c>=0&&c<l->cols&&r>=0&&r<ROWS)l->cells[c][r]=t;}
void level_init(Level*l,int id){
 memset(l,0,sizeof *l); l->track=id<3&&id>=0?id:0; l->cols=(id==0?32:id==1?40:id==2?48:32)*4;
 if(id<0||id>=3)return;
 /* Each phrase is original and placed on quarter-beat grid. */
 for(int b=4;b<l->cols/4-3;b+=4){int c=b*4; int phrase=(b/4-1)%4;
  if(id==0){put(l,c,0,SPIKE); if(phrase==2)put(l,c+1,0,SPIKE); if(phrase==3){put(l,c+8,0,BLOCK);put(l,c+9,0,BLOCK);}}
  if(id==1){put(l,c,0,SPIKE);put(l,c+1,0,SPIKE); if(phrase%2){put(l,c+8,0,BLOCK);put(l,c+9,0,BLOCK);}else{put(l,c+8,0,SPIKE);}}
  if(id==2){if(phrase==0){put(l,c,0,PAD);put(l,c+3,0,SPIKE);put(l,c+4,0,SPIKE);}else{put(l,c,0,SPIKE);put(l,c+1,0,SPIKE);if(phrase==2)put(l,c+2,0,SPIKE);}if(phrase==1){put(l,c+8,0,BLOCK);put(l,c+9,0,BLOCK);put(l,c+10,0,SPIKE);}else if(phrase==3){put(l,c+8,0,SPIKE);put(l,c+9,0,SPIKE);}}
 }
}
void runner_reset(Runner*r){*r=(Runner){.y=GROUND-SIZE,.grounded=1,.status=RUNNING};}
float runner_x(const Level*l,int tick){return 48.0f+tick*(96.0f*bpms[l->track]/3600.0f);}
int runner_percent(const Level*l,const Runner*r){int p=(int)((runner_x(l,r->tick)-48)*100/(l->cols*TILE-48));return p<0?0:p>100?100:p;}
static int overlap(float a,float b,float c,float d){return a<d&&b>c;}
void runner_step(const Level*l,Runner*r,int jump){
 if(r->status!=RUNNING)return;
 float oldx=runner_x(l,r->tick),oldy=r->y; ++r->tick; float x=runner_x(l,r->tick);
 if(jump&&r->grounded){r->vy=-9.5f;r->grounded=0;}
 r->vy+=0.48f; if(r->vy>12)r->vy=12; r->y+=r->vy; r->grounded=0;
 if(r->y+SIZE>=GROUND){r->y=GROUND-SIZE;r->vy=0;r->grounded=1;}
 int first=(int)(oldx/TILE)-1,last=(int)((x+SIZE)/TILE)+1;if(first<0)first=0;if(last>=l->cols)last=l->cols-1;
 // Resolve descending top contacts first, then side/underside and hazards.
 float landing=GROUND; int landed=0;
 for(int c=first;c<=last;c++)for(int row=0;row<ROWS;row++)if(l->cells[c][row]==BLOCK){float top=GROUND-(row+1)*TILE; if(overlap(x,x+SIZE,c*TILE,(c+1)*TILE)&&oldy+SIZE<=top+0.01f&&r->y+SIZE>=top&&r->vy>=0&&top<=landing){landing=top;landed=1;}}
 if(landed){r->y=landing-SIZE;r->vy=0;r->grounded=1;}
 for(int c=first;c<=last;c++)for(int row=0;row<ROWS;row++){
  int t=l->cells[c][row];float left=c*TILE,top=GROUND-(row+1)*TILE,bottom=top+TILE;
  if(t==BLOCK&&overlap(x,x+SIZE,left,left+TILE)&&overlap(r->y,r->y+SIZE,top,bottom)){r->status=DEAD;return;}
  if(t==SPIKE&&overlap(x+4,x+SIZE-4,left+5,left+TILE-5)&&overlap(r->y+4,r->y+SIZE-2,top+7,bottom)){r->status=DEAD;return;}
  if(t==PAD&&r->grounded&&overlap(x,x+SIZE,left+2,left+TILE-2)&&fabsf(r->y+SIZE-bottom)<1){r->vy=-12.0f;r->grounded=0;}
 }
 if(x>=l->cols*TILE){r->status=WON;}
}
int level_valid(const Level*l){if(l->cols<64||l->cols>COLS||l->cols%4||l->track<0||l->track>=TRACKS)return 0;for(int c=0;c<COLS;c++)for(int r=0;r<ROWS;r++)if(l->cells[c][r]>PAD||(c<4&&l->cells[c][r])||(c>=l->cols&&l->cells[c][r])||(r>0&&l->cells[c][r]==PAD))return 0;return 1;}
/* Versioned, fixed-width bytes. FNV-1a checksum protects against corruption. */
static uint32_t hash(const uint8_t*p,size_t n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
static void encode32(uint8_t*p,uint32_t v){for(int i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static uint32_t decode32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static int write_blob(const char*path,const uint8_t*p,size_t n){char tmp[256],bak[256];if(snprintf(tmp,sizeof tmp,"%s.tmp",path)>=(int)sizeof tmp||snprintf(bak,sizeof bak,"%s.bak",path)>=(int)sizeof bak)return 0;FILE*f=fopen(tmp,"wb");if(!f)return 0;int ok=fwrite(p,1,n,f)==n; if(fclose(f)!=0)ok=0;if(!ok){remove(tmp);return 0;}remove(bak);int had=rename(path,bak)==0;if(rename(tmp,path)!=0){if(had)rename(bak,path);remove(tmp);return 0;}return 1;}
static int read_blob(const char*path,uint8_t*p,size_t n){FILE*f=fopen(path,"rb");if(!f)return 0;int ok=fread(p,1,n,f)==n&&fgetc(f)==EOF&&!ferror(f);fclose(f);return ok;}
#define LB (12+COLS*ROWS)
int level_save(const Level*l,const char*path){if(!level_valid(l))return 0;uint8_t b[LB];memcpy(b,"PSL1",4);b[4]=l->cols&255;b[5]=l->cols>>8;b[6]=l->track;b[7]=0;memcpy(b+8,l->cells,COLS*ROWS);encode32(b+LB-4,hash(b,LB-4));return write_blob(path,b,LB);}
static int load_level_one(Level*l,const char*path){uint8_t b[LB];if(!read_blob(path,b,LB)||memcmp(b,"PSL1",4)||b[7]||decode32(b+LB-4)!=hash(b,LB-4))return 0;Level t; t.cols=b[4]+256*b[5];t.track=b[6];memcpy(t.cells,b+8,COLS*ROWS);if(!level_valid(&t))return 0;*l=t;return 1;}
int level_load(Level*l,const char*path){char bak[256];if(load_level_one(l,path))return 1;if(snprintf(bak,sizeof bak,"%s.bak",path)>=(int)sizeof bak)return 0;return load_level_one(l,bak);}
void progress_default(Progress*p){memset(p,0,sizeof *p);p->volume=80;}
#define PB 19
int progress_save(const Progress*p,const char*path){uint8_t b[PB]={0};memcpy(b,"PSS1",4);for(int i=0;i<LEVELS;i++){b[4+i]=p->best[i];b[8+i]=p->wins[i]?1:0;}b[12]=p->volume;b[13]=p->debug?1:0;b[14]=(uint8_t)(p->offset+8);encode32(b+15,hash(b,15));return write_blob(path,b,PB);}
static int load_progress_one(Progress*p,const char*path){uint8_t b[PB];if(!read_blob(path,b,PB)||memcmp(b,"PSS1",4)||decode32(b+15)!=hash(b,15)||b[12]>100||b[13]>1||b[14]>16)return 0;Progress t;progress_default(&t);for(int i=0;i<LEVELS;i++){if(b[4+i]>100||b[8+i]>1)return 0;t.best[i]=b[4+i];t.wins[i]=b[8+i];}t.volume=b[12];t.debug=b[13];t.offset=(int)b[14]-8;*p=t;return 1;}
int progress_load(Progress*p,const char*path){char bak[256];if(load_progress_one(p,path))return 1;if(snprintf(bak,sizeof bak,"%s.bak",path)>=(int)sizeof bak)return 0;return load_progress_one(p,bak);}
