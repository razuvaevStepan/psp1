#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <psppower.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include "core.h"
#include "gfx.h"
#include "audio.h"
PSP_MODULE_INFO("PulseShift",0,1,0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(4096);
#define WHITE RGB(231,241,255)
#define DIM RGB(125,151,183)
#define CYAN RGB(44,238,230)
#define PINK RGB(255,73,137)
#define GOLD RGB(255,206,77)
#define BG RGB(11,17,34)
#define PANEL RGB(24,36,60)
enum {MENU,SELECT_LEVEL,PLAY,PAUSE,RESULT,EDITOR,EDIT_OPTIONS,SETTINGS,EXIT_CONFIRM};
static Level levels[LEVELS];static Progress progress;static Runner run,checkpoints[24];
static int screen=MENU,selection,level_id,practice,playtest,attempt,cp_count,last_cp,death_frames,editor_col=4,editor_row,brush=SPIKE,editor_offset,dirty,notice_frames,save_dirty;
static int clock_tick,clock_audio,clock_last,jump_latch;static uint64_t clock_time,last_frame,clock_progress_time;static float fps=60,frame_ms;static char notice[80];static volatile int exit_requested;
static unsigned previous_buttons;
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
static void toast(const char*s){snprintf(notice,sizeof notice,"%s",s);notice_frames=150;}
static int exit_cb(int a,int b,void*c){(void)a;(void)b;(void)c;exit_requested=1;return 0;}
static int callbacks(SceSize a,void*b){(void)a;(void)b;int cb=sceKernelCreateCallback("exit",exit_cb,0);if(cb>=0)sceKernelRegisterExitCallback(cb);sceKernelSleepThreadCB();return 0;}
static void setup_callbacks(void){int t=sceKernelCreateThread("callbacks",callbacks,0x11,0x1000,PSP_THREAD_ATTR_USER,0);if(t>=0)sceKernelStartThread(t,0,0);}
static void change(int s){screen=s;selection=0;}
static void save_progress(void){if(save_dirty){if(progress_save(&progress,"progress.dat"))save_dirty=0;else toast("SAVE FAILED - CHECK MEMORY STICK");}}
static void update_progress(void){if(practice||playtest||(level_id==3&&dirty))return;int p=runner_percent(&levels[level_id],&run);if(p>progress.best[level_id]){progress.best[level_id]=p;save_dirty=1;}if(run.status==WON&&!progress.wins[level_id]){progress.wins[level_id]=1;save_dirty=1;}}
static void start_clock(void){clock_tick=run.tick;clock_time=sceKernelGetSystemTimeWide();clock_progress_time=clock_time;clock_last=run.tick;jump_latch=0;clock_audio=audio_available(levels[level_id].track);audio_play(levels[level_id].track,run.tick*TICK_SAMPLES,progress.volume);}
static int target_tick(uint64_t now){if(clock_audio){int p=audio_position();if(p>=0){int t=p/TICK_SAMPLES+progress.offset;int next=clamp(t,clock_last,run.tick+120);if(next>clock_last){clock_progress_time=now;clock_last=next;}if(now-clock_progress_time<500000)return clock_last;}if(p==-1&&now-clock_time<500000)return run.tick;clock_audio=0;audio_stop();clock_tick=run.tick;clock_time=now;toast("AUDIO UNAVAILABLE - TIMER MODE");}return clock_tick+(int)((now-clock_time)*60/1000000);}
static void begin_run(int id,int ispractice,int test){level_id=id;practice=ispractice;playtest=test;attempt=1;cp_count=0;last_cp=0;death_frames=0;runner_reset(&run);screen=PLAY;start_clock();}
static void restart(int use_checkpoint){++attempt;death_frames=0;if(use_checkpoint&&cp_count){run=checkpoints[cp_count-1];last_cp=run.tick;}else{runner_reset(&run);cp_count=0;last_cp=0;}start_clock();}
static void pause_game(void){audio_stop();change(PAUSE);}
static void leave_run(void){audio_stop();update_progress();save_progress();change(playtest?EDITOR:SELECT_LEVEL);if(!playtest)selection=level_id;}
static int checkpoint_safe(void){if(!run.grounded||run.status!=RUNNING)return 0;Runner copy=run;for(int i=0;i<5;i++){runner_step(&levels[level_id],&copy,0);if(copy.status!=RUNNING)return 0;}return 1;}
static void checkpoint_add(void){if(!checkpoint_safe()||run.tick<=last_cp)return;if(cp_count==24){memmove(checkpoints,checkpoints+1,23*sizeof(Runner));cp_count=23;}checkpoints[cp_count++]=run;last_cp=run.tick;toast("CHECKPOINT SAVED");}
static void nav(unsigned hit,int count){if(hit&PSP_CTRL_UP)selection=(selection+count-1)%count;if(hit&PSP_CTRL_DOWN)selection=(selection+1)%count;}
static void save_custom(void){if(level_save(&levels[3],"custom.lvl")){if(dirty){progress.best[3]=progress.wins[3]=0;save_dirty=1;save_progress();}dirty=0;toast("CUSTOM LEVEL SAVED");}else toast("LEVEL SAVE FAILED");}
static void edit_move(unsigned hit,unsigned held){static int repeat;unsigned arrows=held&(PSP_CTRL_UP|PSP_CTRL_DOWN|PSP_CTRL_LEFT|PSP_CTRL_RIGHT);if(arrows){++repeat;if(repeat==1|| (repeat>15&&repeat%4==0))hit|=arrows;}else repeat=0;Level*l=&levels[3];if(hit&PSP_CTRL_LEFT)--editor_col;if(hit&PSP_CTRL_RIGHT)++editor_col;if(hit&PSP_CTRL_UP)++editor_row;if(hit&PSP_CTRL_DOWN)--editor_row;editor_col=clamp(editor_col,4,l->cols-1);editor_row=clamp(editor_row,0,ROWS-1);if(editor_col<editor_offset+2)editor_offset=editor_col-2;if(editor_col>=editor_offset+17)editor_offset=editor_col-16;editor_offset=clamp(editor_offset,0,l->cols-20);}
static void input(unsigned hit,unsigned held,uint64_t now,int gap){
 switch(screen){
 case MENU:nav(hit,5);if(hit&PSP_CTRL_CROSS){switch(selection){case 0:practice=0;change(SELECT_LEVEL);break;case 1:practice=1;change(SELECT_LEVEL);break;case 2:change(EDITOR);break;case 3:change(SETTINGS);break;case 4:change(EXIT_CONFIRM);break;}}break;
 case SELECT_LEVEL:nav(hit,LEVELS);if(hit&PSP_CTRL_CIRCLE)change(MENU);else if(hit&PSP_CTRL_CROSS)begin_run(selection,practice,0);break;
 case PLAY:{if(hit&PSP_CTRL_START||gap){pause_game();break;}if(hit&PSP_CTRL_SELECT){restart(0);break;}if(run.status==DEAD){if(++death_frames>=32||(hit&PSP_CTRL_CROSS))restart(practice);break;}
 if(practice&&(hit&PSP_CTRL_SQUARE))checkpoint_add();
 if(practice&&(hit&PSP_CTRL_TRIANGLE)&&cp_count){--cp_count;last_cp=cp_count?checkpoints[cp_count-1].tick:0;toast("CHECKPOINT REMOVED");}
 if(hit&(PSP_CTRL_CROSS|PSP_CTRL_UP))jump_latch=1;
 int target=target_tick(now);if(target-run.tick>18){pause_game();toast("FRAME STALL - RESUME TO SYNC");break;}
 while(run.tick<target&&run.status==RUNNING){int jump=jump_latch||(held&(PSP_CTRL_CROSS|PSP_CTRL_UP));int was_grounded=run.grounded;runner_step(&levels[level_id],&run,jump);if(was_grounded&&jump&&run.vy<0)audio_fx(0,progress.volume);jump_latch=0;if(practice&&run.tick-last_cp>=240)checkpoint_add();}
 if(run.status!=RUNNING){audio_stop();audio_fx(run.status==WON?2:1,progress.volume);update_progress();if(run.status==WON){save_progress();change(RESULT);}else death_frames=0;}
 break;}
 case PAUSE:nav(hit,3);if(hit&PSP_CTRL_CIRCLE||((hit&PSP_CTRL_CROSS)&&selection==0)){screen=PLAY;if(run.status==RUNNING)start_clock();}else if(hit&PSP_CTRL_CROSS){if(selection==1){screen=PLAY;restart(0);}else leave_run();}break;
 case RESULT:nav(hit,2);if(hit&PSP_CTRL_CIRCLE)leave_run();else if(hit&PSP_CTRL_CROSS){if(selection==0){screen=PLAY;restart(0);}else leave_run();}break;
 case EDITOR:{Level*l=&levels[3];edit_move(hit,held);if(hit&PSP_CTRL_LTRIGGER)brush=brush==1?3:brush-1;if(hit&PSP_CTRL_RTRIGGER)brush=brush==3?1:brush+1;
 if(hit&PSP_CTRL_CROSS){if(brush==PAD&&editor_row!=0)toast("PADS MUST BE ON THE GROUND");else {l->cells[editor_col][editor_row]=brush;dirty=1;}}
 if(hit&PSP_CTRL_CIRCLE){l->cells[editor_col][editor_row]=0;dirty=1;}
 if(hit&PSP_CTRL_TRIANGLE)save_custom();
 if(hit&PSP_CTRL_START)begin_run(3,0,1);else if(hit&PSP_CTRL_SELECT)change(EDIT_OPTIONS);break;}
 case EDIT_OPTIONS:{nav(hit,5);Level*l=&levels[3];int delta=(hit&PSP_CTRL_RIGHT)?1:(hit&PSP_CTRL_LEFT)?-1:0;if(selection==0&&delta){l->track=(l->track+TRACKS+delta)%TRACKS;dirty=1;}if(selection==1&&delta){int n=clamp(l->cols+delta*16,64,COLS);if(n<l->cols)memset(l->cells+n,0,(COLS-n)*ROWS);l->cols=n;editor_col=clamp(editor_col,4,n-1);editor_offset=clamp(editor_offset,0,n-20);dirty=1;}if(hit&PSP_CTRL_CIRCLE)change(EDITOR);else if(hit&PSP_CTRL_CROSS){if(selection==2)save_custom();if(selection==3)change(EDITOR);if(selection==4){if(dirty)toast("UNSAVED EDITS KEPT UNTIL EXIT");change(MENU);}}break;}
 case SETTINGS:{nav(hit,4);int d=(hit&PSP_CTRL_RIGHT)?1:(hit&PSP_CTRL_LEFT)?-1:0;if(selection==0&&d){progress.volume=clamp(progress.volume+d*5,0,100);save_dirty=1;}if(selection==1&&d){progress.offset=clamp(progress.offset+d,-8,8);save_dirty=1;}if(selection==2&&(d||hit&PSP_CTRL_CROSS)){progress.debug=!progress.debug;save_dirty=1;}if(hit&PSP_CTRL_CIRCLE||((hit&PSP_CTRL_CROSS)&&selection==3)){save_progress();change(MENU);}break;}
 case EXIT_CONFIRM:nav(hit,2);if(hit&PSP_CTRL_CIRCLE)change(MENU);else if(hit&PSP_CTRL_CROSS){if(selection==0)change(MENU);else exit_requested=1;}break;
 }
}
static uint32_t theme(int id){return id==0?CYAN:id==1?RGB(169,115,255):PINK;}
static void background(float phase,uint32_t accent){int pulse=(int)(phase*16);rect(0,0,480,272,RGB(12+pulse/3,19+pulse/2,36+pulse));for(int i=0;i<10;i++){int x=i*58;tri(x,212,x+50,72+(i%3)*21,x+98,212,RGB(20+pulse/3,30+pulse/3,51+pulse/2));}rect(0,215,480,57,RGB(17,26,44));rect(0,215,480,2,accent);}
static void cell(float x,float y,int t,uint32_t c){switch(t){case SPIKE:tri(x+1,y+24,x+12,y+1,x+23,y+24,PINK);tri(x+6,y+22,x+12,y+8,x+18,y+22,RGB(98,36,74));break;case BLOCK:rect(x+1,y+1,22,22,RGB(33,49,77));outline(x+1,y+1,22,22,c);outline(x+5,y+5,14,14,RGB(80,108,151));break;case PAD:rect(x+2,y+18,20,5,GOLD);tri(x+5,y+17,x+12,y+10,x+19,y+17,GOLD);break;}}
static void heading(const char*title,const char*sub){background(0,CYAN);rect(0,0,480,58,BG);label(16,12,3,WHITE,title);label(17,39,1,DIM,sub);rect(16,52,448,1,CYAN);}
static void menu_item(int i,int y,const char*s){int active=i==selection;rect(48,y,384,25,active?RGB(33,60,78):PANEL);if(active)rect(48,y,3,25,CYAN);label(61,y+6,2,active?CYAN:WHITE,s);}
static void footer(const char*s){rect(0,245,480,27,BG);centered(255,1,DIM,s);}
static void draw_game(void){Level*l=&levels[level_id];uint32_t c=theme(l->track);float x=runner_x(l,run.tick),cam=x-100;float beat=(x-48)/96;float pulse=1-(beat-floorf(beat));background(pulse,c);
 for(int col=clamp((int)(cam/TILE),0,l->cols);col<l->cols&&col*TILE-cam<480;col++){float sx=col*TILE-cam;if(col%4==2)rect(sx,64,1,151,RGB(33,52,76));rect(sx,217,1,30,RGB(37,49,70));for(int row=0;row<ROWS;row++)cell(sx,GROUND-(row+1)*TILE,l->cells[col][row],c);}
 float finish=l->cols*TILE-cam;if(finish>=0&&finish<480){rect(finish,60,3,156,GOLD);label((int)finish-24,45,1,GOLD,"FINISH");}
 for(int i=0;i<cp_count;i++){float sx=runner_x(l,checkpoints[i].tick)-cam;if(sx>=0&&sx<480){rect(sx,checkpoints[i].y-12,2,12,GOLD);rect(sx,checkpoints[i].y-12,9,5,GOLD);}}
 if(run.status!=DEAD)cube(100,run.y,run.grounded?0:run.tick*.18f,c);else for(int i=0;i<10;i++){float a=i*.6283f,rad=death_frames*1.9f;rect(108+cosf(a)*rad,run.y+8+sinf(a)*rad,4,4,c);}
 rect(0,0,480,35,BG);label(12,7,1,WHITE,level_names[level_id]);char tmp[96];snprintf(tmp,sizeof tmp,"ATTEMPT %d  %s",attempt,practice?"PRACTICE":playtest?"TEST":"NORMAL");label(12,19,1,DIM,tmp);int p=runner_percent(l,&run);rect(269,8,157,8,PANEL);rect(269,8,157*p/100.0f,8,c);snprintf(tmp,sizeof tmp,"%d%%",p);label(433,8,1,WHITE,tmp);label(269,20,1,DIM,clock_audio?"AUDIO SYNC":"TIMER MODE");
 footer(practice?"X JUMP   SQUARE CHECKPOINT   TRIANGLE REMOVE   START PAUSE":"X / UP JUMP     SELECT RESTART     START PAUSE");if(run.status==DEAD){rect(162,90,156,40,BG);centered(100,2,PINK,"TRY AGAIN");}
}
static void draw_editor(void){Level*l=&levels[3];uint32_t c=theme(l->track);rect(0,0,480,272,BG);for(int col=editor_offset;col<editor_offset+20&&col<l->cols;col++){int x=(col-editor_offset)*24;for(int row=0;row<ROWS;row++){int y=GROUND-(row+1)*24;outline(x,y,24,24,col%4==0?RGB(64,91,120):RGB(33,48,70));cell(x,y,l->cells[col][row],c);}if(col<4)rect(x,24,24,192,RGB(48,50,70));}int x=(editor_col-editor_offset)*24,y=GROUND-(editor_row+1)*24;outline(x,y,24,24,GOLD);outline(x+1,y+1,22,22,GOLD);rect(0,0,480,23,PANEL);char s[80];const char*names[]={"NONE","SPIKE","BLOCK","PAD"};snprintf(s,sizeof s,"EDITOR  %s  BEAT %d.%d  ROW %d   %s",names[brush],editor_col/4,editor_col%4,editor_row,dirty?"UNSAVED":"SAVED");label(6,7,1,WHITE,s);rect(0,217,480,55,BG);label(8,223,1,DIM,"D-PAD MOVE   L/R BRUSH   X PLACE   O ERASE");label(8,236,1,DIM,"TRIANGLE SAVE   START TEST   SELECT OPTIONS");rect(8,251,464,5,PANEL);rect(8+464*editor_offset/l->cols,251,464*20/l->cols,5,CYAN);}
static void draw(void){char s[128];gfx_begin(BG);switch(screen){
 case MENU:heading("PULSE//SHIFT","NATIVE RHYTHM PLATFORMER  /  PSP EDITION");menu_item(0,68,"PLAY LEVELS");menu_item(1,99,"PRACTICE MODE");menu_item(2,130,"LEVEL EDITOR");menu_item(3,161,"SETTINGS");menu_item(4,192,"EXIT GAME");footer("D-PAD NAVIGATE     X CONFIRM");break;
 case SELECT_LEVEL:heading(practice?"PRACTICE":"SELECT LEVEL",practice?"AUTO AND MANUAL CHECKPOINTS":"THREE ORIGINAL TRACKS + YOUR LEVEL");for(int i=0;i<LEVELS;i++){int y=66+i*42;rect(25,y,430,36,i==selection?RGB(35,59,80):PANEL);rect(25,y,3,36,i==selection?CYAN:theme(levels[i].track));label(36,y+5,2,WHITE,level_names[i]);snprintf(s,sizeof s,"%d BPM   %d BEATS   BEST %d%%  %s",bpms[levels[i].track],levels[i].cols/4,progress.best[i],progress.wins[i]?"CLEAR":"");label(37,y+23,1,DIM,s);}footer("X PLAY    O BACK");break;
 case PLAY:draw_game();break;
 case PAUSE:draw_game();rect(43,65,394,161,BG);outline(43,65,394,161,CYAN);centered(77,2,WHITE,"PAUSED");menu_item(0,100,"RESUME");menu_item(1,135,"RESTART LEVEL");menu_item(2,170,"LEAVE LEVEL");break;
 case RESULT:heading("LEVEL CLEAR!",practice?"PRACTICE COMPLETE":playtest?"PLAYTEST COMPLETE":"PROGRESS SAVED");centered(73,3,GOLD,"100%");snprintf(s,sizeof s,"ATTEMPTS: %d",attempt);centered(106,2,WHITE,s);menu_item(0,139,"PLAY AGAIN");menu_item(1,175,"BACK");footer("X CONFIRM    O BACK");break;
 case EDITOR:draw_editor();break;
 case EDIT_OPTIONS:heading("EDITOR OPTIONS","LEFT / RIGHT TO CHANGE - SHRINKING DELETES END TILES");snprintf(s,sizeof s,"TRACK: %d BPM",bpms[levels[3].track]);menu_item(0,64,s);snprintf(s,sizeof s,"LENGTH: %d BEATS",levels[3].cols/4);menu_item(1,95,s);menu_item(2,126,"SAVE CUSTOM LEVEL");menu_item(3,157,"RETURN TO EDITOR");menu_item(4,188,"MAIN MENU");footer("X CONFIRM    O BACK");break;
 case SETTINGS:heading("SETTINGS","LEFT / RIGHT TO ADJUST");snprintf(s,sizeof s,"MUSIC VOLUME: %d%%",progress.volume);menu_item(0,72,s);snprintf(s,sizeof s,"SYNC OFFSET: %d MS",progress.offset*1000/60);menu_item(1,107,s);snprintf(s,sizeof s,"DEBUG OVERLAY: %s",progress.debug?"ON":"OFF");menu_item(2,142,s);menu_item(3,177,"SAVE AND BACK");footer("X CONFIRM   O SAVE AND BACK");break;
 case EXIT_CONFIRM:heading("EXIT GAME",dirty?"UNSAVED LEVEL CHANGES WILL BE LOST":"RETURN TO THE PSP HOME MENU");menu_item(0,100,"KEEP PLAYING");menu_item(1,137,"EXIT TO XMB");footer("X CONFIRM    O CANCEL");break;
 }
 if(notice_frames){rect(10,226,460,16,BG);centered(230,1,GOLD,notice);--notice_frames;}
 if(progress.debug){int verts=gfx_vertices();snprintf(s,sizeof s,"FPS %.1f  MS %.1f  V %d  T %d",fps,frame_ms,verts,run.tick);rect(0,0,480,12,BG);label(2,2,1,GOLD,s);}
 gfx_end();}
int main(int argc,char**argv){if(argc>0&&argv&&argv[0]){char path[256];size_t n=strlen(argv[0]);if(n<sizeof path){memcpy(path,argv[0],n+1);char*p=strrchr(path,'/');if(p){*p=0;chdir(path);}}}setup_callbacks();scePowerSetClockFrequency(333,333,166);sceCtrlSetSamplingCycle(0);sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);for(int i=0;i<LEVELS;i++)level_init(&levels[i],i);progress_default(&progress);progress_load(&progress,"progress.dat");level_load(&levels[3],"custom.lvl");gfx_init();audio_init();last_frame=sceKernelGetSystemTimeWide();while(!exit_requested){uint64_t now=sceKernelGetSystemTimeWide();uint64_t dt=now-last_frame;last_frame=now;frame_ms=(float)dt/1000;fps=fps*.95f+(dt?1000000.0f/dt:60)*.05f;SceCtrlData pad;memset(&pad,0,sizeof pad);sceCtrlPeekBufferPositive(&pad,1);unsigned held=pad.Buttons,hit=held&~previous_buttons;previous_buttons=held;input(hit,held,now,dt>250000);draw();}audio_stop();update_progress();save_progress();audio_end();gfx_shutdown();sceKernelExitGame();return 0;}
