#pragma once
#include <windows.h>
typedef struct { ULONG_PTR rbp,rcx,rdx,r8,r9,r10,r11,rax,ret; } Regs; /* as pushed by stub_pre; &ret+1 = caller's rsp */
typedef struct { unsigned site,target; void(*pre)(Regs*); void*rep; } Hook; /* rva of a call instruction and its target */
const Hook*uw_hooks(int*n);
/* loads of the level's left wall ("mov reg,[rax+0F0h]"), widened by uw_extra */
extern const unsigned uw_walls[]; extern const int uw_nwalls; extern int uw_extra;
extern int uw_on, uw_narrow_gameplay, scrW, scrH;
void uw_log(const char*);
int uw_marker(const char*);
/* crash.c */
void crash_init(unsigned char*base,DWORD size,HMODULE self); extern const char*volatile uw_step; int uw_main_thread(void);
extern int uw_level, uw_closing, uw_quit; void uw_failed(void); /* safe start */
/* frame state written by hooks.c, consumed by fill.c */
extern int f_scene, f_clear, f_cut, f_bg, f_world, f_hud, f_video;
extern float f_gl, f_gr;            /* scenery limits of this frame in pixels */
extern int hud_size, hud_place; void hud_read(void); /* HUD chosen by the player */
int uw_wide(void);                   /* window wider than 16:9 */
/* fps.c */
extern int fps_on; extern volatile int fps_skip;
void fps_refresh(void*win); void fps_wait(int vsync_off); void fps_shown(void);
int fps_limit(long long*); void fps_tick(Regs*,ULONG_PTR,unsigned char*); void fps_draw(Regs*); void fps_drawn(Regs*,ULONG_PTR,unsigned char*); void fps_drawn_level(Regs*,ULONG_PTR,unsigned char*);
int fps_zone_end(unsigned char*); void fps_zone_fill(unsigned char*);
void uw_cam_get(int*,int*); void uw_cam_set(int,int);
