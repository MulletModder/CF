#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef struct { float x,y,z,u,v; uint8_t r,g,b,a; } Vtx;
typedef struct { float m[4][4]; } M4;             // rows, column vectors
enum { F_BLEND=1, F_NOWRITE=2, F_NOTEST=4, F_ADD=8, F_CULL=16 };
int  gfx_tex(const char*name,int mip);   // mip 1: small copies for far away, 2: the same with see-through parts
int  gfx_vbuf(const Vtx*v,int n);
int  gfx_vfile(const char*name,void**head); // models packed by tools/merge.py; head: the number of models, triangles and where each one starts
void gfx_draw(int vb,int first,int n,int tex,const M4*model,const float*tint,float du,float dv,int flags);
void gfx_dyn(const Vtx*v,int n,int tex,const float*tint,int flags);   // world space, or pixels in 2D
void gfx_camera(const M4*view,float fovy);
void gfx_2d(void);
// platform
void *plat_load(const char*name,int*size);
void plat_play(int snd,float vol,float pan,float pitch);
void plat_music(bool on);
void plat_save(const void*d,int n); bool plat_load_save(void*d,int n);
bool plat_name(char*buf,int max);
bool plat_new3ds(void);
typedef struct { float cx,cy,sx,sy,gx,gy; uint32_t held,down; bool touch,touchDown; int tx,ty; } Pad;
enum { K_A=1,K_B=2,K_SELECT=4,K_START=8,K_RIGHT=16,K_LEFT=32,K_UP=64,K_DOWN=128,K_R=256,K_L=512,K_X=1024,K_Y=2048,K_ZL=1<<14,K_ZR=1<<15 };
void app_init(void); bool app_update(const Pad*p,float dt); void app_top(float eye); void app_bottom(void);
extern float app_depth;
extern float gfx_far;   // how far one can see: farther on the big map
