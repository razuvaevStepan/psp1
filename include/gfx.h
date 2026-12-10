#ifndef GFX_H
#define GFX_H
#include <stdint.h>
#define RGB(r,g,b) (0xff000000u|((uint32_t)(b)<<16)|((uint32_t)(g)<<8)|(uint32_t)(r))
void gfx_init(void);void gfx_shutdown(void);void gfx_begin(uint32_t bg);void gfx_end(void);
void rect(float x,float y,float w,float h,uint32_t c);void tri(float x,float y,float a,float b,float d,float e,uint32_t c);void outline(float x,float y,float w,float h,uint32_t c);void label(int x,int y,int scale,uint32_t c,const char*s);void centered(int y,int scale,uint32_t c,const char*s);void cube(float x,float y,float angle,uint32_t color);int gfx_vertices(void);
#endif
