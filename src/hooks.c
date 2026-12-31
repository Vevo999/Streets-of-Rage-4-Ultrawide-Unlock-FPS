/* Camera and gameplay hooks. All of them run inside .NET code as leaf calls:
   they only read game memory and never call back into the game. */
#include "uw.h"
#include <math.h>
typedef struct{float x,y;}V2; typedef struct{float x,y,z;}V3; typedef struct{float x0,y0,x1,y1;}Rect;
int uw_extra, uw_narrow_gameplay, f_scene, f_clear, f_cut, f_bg, f_world, f_hud, f_video; float f_gl=-1e9f, f_gr=1e9f;
static float g_dx; static V3*g_pos; static float g_halfh;

int uw_wide(void){
#ifdef FPS_ONLY
  return 0;
#endif
  return uw_on && scrH>0 && (long long)scrW*9>(long long)scrH*16+scrH/8; }
static float ratio(void){ return uw_wide()?(float)scrW/scrH:16.f/9; }

/* ---- limits of the camera zone of the level (polygon edges, world units) ---- */
typedef struct{float x0,y0,x1,y1;}Edge;
static Edge edges[256]; static int nedges;
static void h_reset(Regs*r){ nedges=0; }
static void h_shape(Regs*r){ /* rcx = shape; first field = array of fixed 16.16 points */
  if(!r->rcx)return; unsigned char*a=*(unsigned char**)r->rcx; if(!a)return;
  int n=*(int*)(a+8),i; int*p=(int*)(a+16); if(n<3||n>256)return;
  for(i=0;i<n&&nedges<256;i++){ int j=(i+1)%n; Edge e={p[2*i]/65536.f,p[2*i+1]/65536.f,p[2*j]/65536.f,p[2*j+1]/65536.f};
    if(fabsf(e.x1-e.x0)<.5f*fabsf(e.y1-e.y0)) edges[nedges++]=e; } /* walls only */
}
/* Horizontal limits around a camera position. A wall that the camera is only starting to
   reach vertically counts gradually, so the view never jumps. */
static int limits(float x,float y,float h,float hw,float*L,float*R){
  float y0=y-h/2,y1=y+h/2,l=-1e6f,r=1e6f; int i;
  for(i=0;i<nedges;i++){ Edge*e=&edges[i]; float a=fminf(e->y0,e->y1),b=fmaxf(e->y0,e->y1);
    a=fmaxf(a,y0); b=fminf(b,y1); float ov=b-a; if(ov<=0)continue;
    float t=((a+b)/2-e->y0)/(e->y1-e->y0), wx=e->x0+t*(e->x1-e->x0), s=1-fminf(ov/3,1); 
    if(wx<x) l=fmaxf(l,wx-s*hw); else r=fminf(r,wx+s*hw); }
  *L=l;*R=r; if(l<=-1e6f||r>=1e6f) return 0; /* not inside a known zone: ignore */
  return r-l>8;
}
/* Center of the wide view: moved so that it does not look past the end of the level. */
static float view_x(float x,float y,float h,float*L,float*R){
  float hw=h*ratio()/2; *L=-1e6f;*R=1e6f;
  if(!limits(x,y,h,hw,L,R)){*L=-1e6f;*R=1e6f;return x;}
  if(*R-*L<=2*hw) return (*L+*R)/2;
  return fminf(fmaxf(x,*L+hw),*R-hw);
}
/* replaces the game's "rectangle from center and size" */
static Rect*mk(Rect*o,V2 c,V2 s){ o->x0=c.x-s.x/2;o->y0=c.y-s.y/2;o->x1=c.x+s.x/2;o->y1=c.y+s.y/2;return o; }
static int g_leftw; /* 2 x distance from the camera to the left edge of the picture, 16.16 */
static Rect*r_bounds(Rect*o,V2 c,V2 s,char*sp){ /* CamerasBounds: where enemies enter, players stop, hits count */
  mk(o,c,s); g_leftw=(int)(s.x*65536); uw_extra=0; if(!uw_wide()||uw_narrow_gameplay)return o;
  static ULONG_PTR base; if(!base)base=(ULONG_PTR)GetModuleHandleA(0);
  float L,R,v=view_x(c.x,c.y,s.y,&L,&R),hw=s.y*ratio()/2,a=v-hw,b=v+hw;
  if(a>o->x0)a=o->x0; if(b<o->x1)b=o->x1;
  g_leftw=(int)(2*(c.x-a)*65536); uw_extra=(int)((2*hw-s.x)*65536);
  if(sp&&*(ULONG_PTR*)(sp+0x140)==base+0x43ce4d){ /* enemy entry points stay inside the level */
    if(a<L)a=fminf(L,o->x0); if(b>R)b=fmaxf(R,o->x1); }
  o->x0=a;o->x1=b; return o;
}
void uw_cam_get(int*a,int*b){*a=g_leftw;*b=uw_extra;} void uw_cam_set(int a,int b){g_leftw=a;uw_extra=b;}
/* width used to push players who are left behind: follow the real edge of the picture */
static int r_leftw(int h){ return g_leftw?g_leftw:(int)((long long)h*16/9); }
/* The menus live in the largest 16:9 area of the picture. The game takes that ratio from two numbers in its data,
   which "ultrawide hex edits" change too; this version of the game's function always uses 16:9. */
static Rect*r_fit(Rect*o,V2 s,float ratio_of_the_game){ const float k=16.f/9; float t=s.y*k,b=s.x/k; (void)ratio_of_the_game;
  if((int)s.y==(int)b||(int)s.x==(int)t){o->x0=o->y0=0;o->x1=s.x;o->y1=s.y;}
  else if(s.x>t){o->x0=(s.x-t)*.5f;o->y0=0;o->x1=t+o->x0;o->y1=s.y;}
  else {o->x0=0;o->y0=(s.y-b)*.5f;o->x1=s.x;o->y1=b+o->y0;}
  return o; }
/* ---- HUD in levels ----
   The game draws it on a 1920x1080 canvas and enlarges that canvas by "picture width / 1920". In a wide picture this
   makes it too big (twice on 32:9) and pushes the bottom off the screen. Here the canvas follows the height, each part
   keeps to its side of the screen, and the player chooses size and place (hud_size.txt, written by "HUD Size.exe"). */
int hud_size=100, hud_place=100;                /* percent; place: 0 = parts stay in the central 16:9 area, 100 = at the screen edges */
#define MARK 9.5367431640625e-7f               /* 2^-20: position given to the root, so that its direct children are recognized */
typedef struct{float x,y,sx,sy;}Tr;            /* start of the game's drawing state */
static float hw,hh; static int hud_on,hud_list; static float list_x;
static void hud_dims(float w){ hw=w; hh=w/ratio(); }
static void hud_area(float*l,float*r){ float w16=hh*16/9,w=w16+(hw-w16)*hud_place/100; if(w>hw||w16>hw)w=hw; *l=(hw-w)/2; *r=(hw+w)/2; }
/* screen = C + s * canvas, for a part whose place on the canvas is p */
static void hud_place_of(float px,float py,float s,float*cx,float*cy){ float l,r; hud_area(&l,&r);
  *cx=px<640?l:px>1280?r-1920*s:(hw-1920*s)/2; *cy=py<360?0:py>720?hh-1080*s:(hh-1080*s)/2; }
static int is(const unsigned char*str,const char*n){ int i,c; if(!str)return 0; c=*(const int*)(str+8); /* .NET string starts with n */
  for(i=0;n[i];i++)if(i>=c||((const unsigned short*)(str+12))[i]!=(unsigned char)n[i])return 0; return 1; }
static void h_hud(Regs*r){ Tr*t=(Tr*)r->rdx; hud_on=hud_list=0; if(!(t->sx>0)||t->x!=0||t->y!=0)return; 
  hud_dims(t->sx*1920); if(!uw_wide()&&hud_size==100)return; t->x=MARK; hud_on=1; } /* rcx = root of the HUD */
static void h_hud_end(Regs*r){ hud_on=0; }
static void h_part(Regs*r){ Tr*t=(Tr*)r->rdx; if(!hud_on||t->x!=MARK)return; /* a part of the HUD: rcx = node, its data at +10h */
  t->x=0; hud_list=0; const unsigned char*d=*(unsigned char**)(r->rcx+0x10),*n=*(unsigned char**)(d+8); const float*p=(const float*)(d+0x20);
  float s0=hh/1080,k=hud_size/100.f,px=p[0],py=p[1],s;
  if(is(n,"PLAYER")){k=1;px=960;py=540;}                /* big messages over the whole screen */
  if(is(n,"Boss Bar"))k=fminf(k,hw/s0/1500);            /* must fit */
  s=s0*k; if(is(n,"Player Arrow")){t->sx=t->sy=s;return;} /* placed over the characters, see r_hud */
  hud_place_of(px,py,s,&t->x,&t->y); t->sx=t->sy=s;
  if(is(n,"Player HUD")){hud_list=1;list_x=t->x+px*s;}
}
static void h_player(Regs*r){ Tr*t=(Tr*)r->rdx; if(!hud_on||!hud_list)return; /* one player's panel, spread over 1776 units: spread over the area instead */
  const unsigned char*d=*(unsigned char**)(r->rcx+0x10); float l,e,s=t->sx,w=*(const float*)(d+0x40)**(const float*)(r->rcx+0x50),q=(1776-w)*s;
  if(!(w>0&&w<1700))return; hud_area(&l,&e); float f=(t->x-list_x)/q; if(f<=0||f>1.01f)return;
  t->x+=f*((e-126*s-list_x)-1776*s); }
/* the other pictures of a level that the game sizes by the width: central 16:9 area */
static void h_width(Regs*r){ Tr*t=(Tr*)r->rdx; if(!uw_wide()||!(t->sx>0))return; float w=t->sx*1920,s=w/ratio()/1080; t->x+=(w-1920*s)/2; t->sx=t->sy=s; }
/* arrows and the "go" sign that follow a place of the level: the game turns level units into canvas units with a
   "camera rectangle"; this one is chosen so that the final place on the screen is exact for our canvas */
static Rect*r_hud(Rect*o,V2 c,V2 s,ULONG_PTR*sp){ if(!uw_wide()&&hud_size==100)return mk(o,c,s);
  static ULONG_PTR base; if(!base)base=(ULONG_PTR)GetModuleHandleA(0);
  if(!(hw>0))hud_dims(scrW); float q=hh/1080*hud_size/100,ppu=hh/s.y,cx=0,cy=0,w=q*1920/ppu;
  if(sp[0]==base+0x3be974)hud_place_of(1712,430,q,&cx,&cy);
  o->x0=c.x+g_dx-hw/ppu/2+cx/ppu; o->y0=c.y-s.y/2+(hh-q*1080-cy)/ppu; o->x1=o->x0+w; o->y1=o->y0+s.y; return o; }
/* ---- drawing ---- */
static void h_view(Regs*r){ /* rdx = camera position used for drawing */
  V3*p=(V3*)r->rdx; f_scene=1; f_hud=0; g_dx=0; g_pos=0; if(!uw_wide()||!p||!(p->z>0))return;
  float h=2*p->z*.41421356f,L,R,v=view_x(p->x,p->y,h,&L,&R); g_dx=v-p->x; p->x=v; g_halfh=h/2;
}
static void h_view_done(Regs*r){ /* camera shake is applied now; same local variable of the caller */
  V3*p=(V3*)((char*)(&r->ret+1)+0x20); float L,R; f_gl=-1e9f;f_gr=1e9f; if(!uw_wide()||!(p->z>0))return;
  float h=2*p->z*.41421356f, ppu=scrH/h; view_x(p->x-g_dx,p->y,h,&L,&R);
  if(L>-1e5f)f_gl=scrW*.5f+(L-p->x)*ppu; if(R<1e5f)f_gr=scrW*.5f+(R-p->x)*ppu;
}
static void h_clear(Regs*r){ f_clear=1; f_world=1; f_scene=1; f_hud=0; }
static void h_bg(Regs*r){ f_bg=1; }  /* background drawn, characters not yet */
static void h_cut(Regs*r){ f_cut=1; } /* scene drawn, HUD not yet */
static void h_video(Regs*r){ f_video=1; uw_step="drawing a video"; }
static const Hook H[]={
#ifndef FPS_ONLY
  {0x186cd0,0x52ba40,0,r_hud},{0x3be96f,0x52ba40,0,r_hud},{0x3d4c5c,0x52ba40,0,r_bounds},
  {0x3d64a2,0x3d4710,h_reset,0},{0x3d6a5c,0x5729a0,h_shape,0},
  {0x366a53,0x3b71b0,h_view,0},{0x366a58,0x422cf0,h_view_done,0},
  {0x3c1ddb,0x51f350,h_clear,0},{0x3c4187,0x0d5e60,h_cut,0},{0x3c2b5b,0x8c7600,h_bg,0},{0x44a929,0x3d3ef0,0,r_leftw},{0x5792cd,0x52e770,h_video,0},
  {0x5a7483,0x53d6d0,0,r_fit},{0x5a7530,0x53d6d0,0,r_fit},
  {0x3bf5df,0x291670,h_hud,0},{0x3bf5ed,0x52d9d0,h_hud_end,0},{0x24e0b2,0x291670,h_part,0},{0x186b26,0x291670,h_player,0},
  {0x3c43f5,0x291670,h_width,0},{0x3c45f8,0x291670,h_width,0},{0x3c5c1a,0x291670,h_width,0},
#endif
  {0x2eafff,0x5ab5f0,(void*)fps_tick,0},{0x2e035a,0x366930,fps_draw,0},{0x2e0370,0x2fa4f0,(void*)fps_drawn,0},{0x2e037a,0x2de860,(void*)fps_drawn_level,0}};
const unsigned uw_walls[]={0x386df0,0x426da4,0x426db7,0x4279ab,0x4279bf,0x4279e4,0x44a94a,0x4762c2,0x4a7861,0x4bcb44};
#ifdef FPS_ONLY
const int uw_nwalls=0;
#else
const int uw_nwalls=sizeof uw_walls/sizeof uw_walls[0];
#endif
const Hook*uw_hooks(int*n){*n=sizeof H/sizeof H[0];return H;}
#ifdef UW_TEST
__declspec(dllexport) void uwt_hud(int a,int b){hud_size=a;hud_place=b;}
__declspec(dllexport) void uwt_rhud(float*o,float cx,float cy,float h,float dx,int go){ V2 c={cx,cy},s={h*16/9,h}; ULONG_PTR sp=(ULONG_PTR)GetModuleHandleA(0)+(go?0x3be974:0x186cd5); hw=0;hud_on=0; g_dx=dx; r_hud((Rect*)o,c,s,&sp); }
__declspec(dllexport) void uwt_poly(int*arr){ void*sh=arr; Regs r={0}; r.rcx=(ULONG_PTR)&sh; h_reset(0); h_shape(&r); }
__declspec(dllexport) void uwt_size(int w,int h){scrW=w;scrH=h;uw_on=1;}
__declspec(dllexport) float uwt_view(float x,float y,float h,float*b){ Rect o; V2 c={x,y},s={h*16/9,h}; r_bounds(&o,c,s,0); b[0]=o.x0;b[1]=o.x1; return view_x(x,y,h,b+2,b+3); }
#endif
