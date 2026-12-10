#include "audio.h"
#include "core.h"
#include <pspkernel.h>
#include <pspaudio.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#define CHUNK 512
#define MAX_LOOP (SAMPLE_RATE*4)
static short tracks[TRACKS][MAX_LOOP] __attribute__((aligned(64)));
static int fx_channel=-1;
#define FX_LEN 4096
static short effects[3][FX_LEN*2] __attribute__((aligned(64)));
static int lengths[TRACKS];static short buffers[2][CHUNK*2] __attribute__((aligned(64)));
static int channel=-1,thread=-1,lock=-1,quit,failed,gen,ack=-1,active=-1,start,volume,queued;
static void enter(void){sceKernelWaitSema(lock,1,0);}static void leave(void){sceKernelSignalSema(lock,1);}
static int worker(SceSize size,void*arg){(void)size;(void)arg;int local=-1,pos=0,index=0;while(1){enter();int done=quit,g=gen,t=active,vol=volume;if(g!=local){local=g;pos=start;}leave();if(done)break;
 if(t<0){sceKernelDelayThread(2000);continue;}
 short*b=buffers[index];for(int i=0;i<CHUNK;i++){short s=tracks[t][(pos+i)%lengths[t]];b[i*2]=s;b[i*2+1]=s;}
 sceKernelDcacheWritebackRange(b,sizeof buffers[0]);int result=sceAudioOutputBlocking(channel,vol,b);
 enter();if(result<0){failed=1;leave();break;}pos+=CHUNK;if(gen==local){queued=pos;ack=local;}leave();index^=1;
 }return 0;}
static void init_fx(void){fx_channel=sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,FX_LEN,PSP_AUDIO_FORMAT_STEREO);if(fx_channel<0)return;for(int e=0;e<3;e++)for(int i=0;i<FX_LEN;i++){float t=(float)i/SAMPLE_RATE,env=1.0f-(float)i/FX_LEN;float f=e==0?440+2500*t:e==1?190-900*t:660+3600*t;short v=(short)(sinf(6.2831853f*f*t)*env*env*10000);effects[e][i*2]=effects[e][i*2+1]=v;}sceKernelDcacheWritebackRange(effects,sizeof effects);}
void audio_fx(int type,int vol){if(fx_channel>=0&&type>=0&&type<3&&sceAudioGetChannelRestLen(fx_channel)==0)sceAudioOutput(fx_channel,vol*PSP_AUDIO_VOLUME_MAX/100,effects[type]);}
int audio_init(void){for(int i=0;i<TRACKS;i++){char path[48];snprintf(path,sizeof path,"assets/music/track%d.pcm",i);FILE*f=fopen(path,"rb");int n=SAMPLE_RATE*60/bpms[i]*8;if(f){if(fread(tracks[i],sizeof(short),n,f)==(size_t)n&&fgetc(f)==EOF&&!ferror(f))lengths[i]=n;fclose(f);}}
channel=sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,CHUNK,PSP_AUDIO_FORMAT_STEREO);channel=sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,CHUNK,PSP_AUDIO_FORMAT_STEREO);if(channel<0)return 0;lock=sceKernelCreateSema("pulseAudioLock",0,1,1,0);if(lock<0){sceAudioChRelease(channel);channel=-1;return 0;}thread=sceKernelCreateThread("pulseAudio",worker,0x12,0x4000,PSP_THREAD_ATTR_USER,0);if(thread<0||sceKernelStartThread(thread,0,0)<0){if(thread>=0)sceKernelDeleteThread(thread);sceKernelDeleteSema(lock);sceAudioChRelease(channel);thread=lock=channel=-1;return 0;}init_fx();return 1;}
int audio_available(int t){if(lock<0||t<0||t>=TRACKS||!lengths[t])return 0;enter();int ok=!failed;leave();return ok;}
void audio_play(int t,int sample,int vol){if(lock<0)return;enter();active=t>=0&&t<TRACKS&&lengths[t]?t:-1;start=sample<0?0:sample;queued=start;volume=vol*PSP_AUDIO_VOLUME_MAX/100;++gen;leave();}
void audio_stop(void){if(lock<0)return;enter();active=-1;++gen;leave();}
/* Queued frames minus hardware-reported unplayed frames. -1 = awaiting first block, -2 = unavailable. */
int audio_position(void){if(lock<0)return -2;enter();int p=-1;if(failed||active<0)p=-2;else if(ack==gen){int remain=sceAudioGetChannelRestLen(channel);if(remain<0)p=-2;else{p=queued-remain;if(p<start)p=start;}}leave();return p;}
void audio_end(void){if(lock<0)return;enter();quit=1;leave();sceKernelWaitThreadEnd(thread,0);sceKernelDeleteThread(thread);sceAudioChRelease(channel);if(fx_channel>=0){sceAudioChRelease(fx_channel);fx_channel=-1;}sceKernelDeleteSema(lock);lock=channel=thread=-1;}
