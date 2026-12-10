#ifndef AUDIO_H
#define AUDIO_H
void audio_fx(int type,int volume);
int audio_init(void);void audio_end(void);void audio_play(int track,int sample,int volume);void audio_stop(void);int audio_position(void);int audio_available(int track);
#endif
