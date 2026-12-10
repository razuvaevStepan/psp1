#ifndef CORE_H
#define CORE_H
#include <stdint.h>
#define COLS 384
#define ROWS 8
#define TILE 24
#define GROUND 216
#define SIZE 20
#define TRACKS 3
#define SAMPLE_RATE 44100
#define TICK_SAMPLES 735
#define MAX_BEATS 96
#define LEVELS 4
enum {EMPTY,SPIKE,BLOCK,PAD};
enum {RUNNING,DEAD,WON};
typedef struct { uint8_t cells[COLS][ROWS]; int cols,track; } Level;
typedef struct { int tick, grounded, status; float y,vy; } Runner;
typedef struct { int best[LEVELS], wins[LEVELS], volume, debug, offset; } Progress;
extern const int bpms[TRACKS];
extern const char *level_names[LEVELS];
void level_init(Level *l,int id);
void runner_reset(Runner *r);
float runner_x(const Level *l,int tick);
int runner_percent(const Level *l,const Runner *r);
void runner_step(const Level *l,Runner *r,int jump);
int level_valid(const Level *l);
int level_save(const Level *l,const char *path);
int level_load(Level *l,const char *path);
void progress_default(Progress *p);
int progress_save(const Progress *p,const char *path);
int progress_load(Progress *p,const char *path);
#endif
