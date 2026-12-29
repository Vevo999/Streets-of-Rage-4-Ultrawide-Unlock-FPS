/* FPS-only build: the three FNA3D calls it needs. Everything else is forwarded untouched. */
#include "uw.h"
typedef struct{int w,h,fmt,msaa;void*win;unsigned char full;int depth,interval,orient,usage;}PP;
static HMODULE orig(void){static HMODULE m; if(!m)m=GetModuleHandleA("FNA3D_orig.dll"); if(!m)m=LoadLibraryA("FNA3D_orig.dll"); return m;}
#define FN(n) ({if(!n##_o)n##_o=(void*)GetProcAddress(orig(),#n);n##_o;})
#define X __declspec(dllexport)
static void*s_win; static int s_int,s_n;
static void pres(PP*p){if(p){scrW=p->w;scrH=p->h;s_win=p->win;s_int=p->interval;s_n=0;}}
X void*FNA3D_CreateDevice(PP*p,unsigned char dbg){static void*(*FNA3D_CreateDevice_o)(PP*,unsigned char);uw_quit=0;pres(p);return FN(FNA3D_CreateDevice)(p,dbg);}
X void FNA3D_DestroyDevice(void*d){static void(*FNA3D_DestroyDevice_o)(void*);uw_quit=1;FN(FNA3D_DestroyDevice)(d);}
X void FNA3D_ResetBackbuffer(void*d,PP*p){static void(*FNA3D_ResetBackbuffer_o)(void*,PP*);pres(p);FN(FNA3D_ResetBackbuffer)(d,p);}
X void FNA3D_SwapBuffers(void*d,void*a,void*b,void*w){static void(*FNA3D_SwapBuffers_o)(void*,void*,void*,void*);
  if(s_n++%60==2)fps_refresh(w?w:s_win); fps_wait(s_int==3); FN(FNA3D_SwapBuffers)(d,a,b,w); fps_shown();}
