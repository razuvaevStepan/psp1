#include "core.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
/* Exhaustive branching on grounded jump decisions. Distinct states retained
   at each tick; equivalent y/vy/status states have identical futures. */
#define CAP 4096
static Runner states[CAP],next[CAP];
static int solve(Level*l){int n=1;runner_reset(states);for(int tick=0;tick<6000&&n;tick++){int nn=0;for(int i=0;i<n;i++){for(int jump=0;jump<=(states[i].grounded!=0);jump++){Runner r=states[i];runner_step(l,&r,jump);if(r.status==WON)return r.tick;if(r.status==DEAD)continue;int dup=0;for(int j=0;j<nn;j++){if(r.grounded==next[j].grounded&&fabsf(r.y-next[j].y)<.0001f&&fabsf(r.vy-next[j].vy)<.0001f){dup=1;break;}}if(!dup){assert(nn<CAP);next[nn++]=r;}}}memcpy(states,next,nn*sizeof(Runner));n=nn;}return 0;}
int main(void){Level l,m;Runner r;Progress p,q;for(int i=0;i<3;i++){level_init(&l,i);assert(level_valid(&l));int ticks=solve(&l);printf("Level %d solvable in %d ticks\n",i+1,ticks);assert(ticks>0);}level_init(&l,3);runner_reset(&r);while(r.status==RUNNING)runner_step(&l,&r,0);assert(r.status==WON&&runner_percent(&l,&r)==100);runner_reset(&r);runner_step(&l,&r,1);assert(r.y<GROUND-SIZE&&!r.grounded);Runner checkpoint=r;for(int i=0;i<20;i++)runner_step(&l,&r,0);Runner restored=checkpoint;for(int i=0;i<20;i++)runner_step(&l,&restored,0);assert(r.y==restored.y&&r.tick==restored.tick&&r.vy==restored.vy);
 l.cells[5][0]=SPIKE;runner_reset(&r);while(r.status==RUNNING)runner_step(&l,&r,0);assert(r.status==DEAD);l.cells[5][0]=BLOCK;runner_reset(&r);while(r.status==RUNNING)runner_step(&l,&r,0);assert(r.status==DEAD);l.cells[5][0]=PAD;runner_reset(&r);int bounced=0;for(int i=0;i<50;i++){runner_step(&l,&r,0);if(r.vy<-10)bounced=1;}assert(bounced);
 l.cells[20][1]=BLOCK;assert(level_save(&l,"custom.lvl"));assert(level_load(&m,"custom.lvl"));assert(m.track==l.track&&m.cols==l.cols&&!memcmp(m.cells,l.cells,sizeof l.cells));l.cells[0][0]=SPIKE;assert(!level_save(&l,"custom.lvl"));l.cells[0][0]=0;assert(level_save(&l,"custom.lvl"));FILE*f=fopen("custom.lvl","wb");assert(f);fputs("bad",f);fclose(f);assert(level_load(&m,"custom.lvl"));
 progress_default(&p);p.best[1]=87;p.wins[2]=1;p.offset=-3;p.debug=1;assert(progress_save(&p,"progress.dat"));assert(progress_load(&q,"progress.dat"));assert(q.best[1]==87&&q.wins[2]==1&&q.offset==-3&&q.debug==1);assert(!progress_load(&q,"missing.dat"));puts("Physics, checkpoint replay, level validation, save roundtrip and backup recovery passed.");return 0;}
