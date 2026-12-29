/* One picture per monitor refresh (screens above 60 Hz).
   The game logic (combat, physics, online) is built on fixed steps of 1/60 s and stays that way,
   so the speed never changes. The game normally waits for the next step before showing a picture.
   Here it does not wait: extra pictures are drawn, and in every picture the characters, enemies,
   objects and the camera are placed between the last two steps (interpolation).
   The exact positions are put back right after drawing, so the logic never sees the drawn ones.
   Everything runs as leaf calls inside .NET code: game memory only, no calls into the game. */
#include "uw.h"
#include <math.h>
#include <stdlib.h>
typedef long long ll; typedef unsigned char u8;
int fps_on; static int f_cap,f_mode=1; /* f_mode: 0 original 60, 1 unlocked and smoothed; F8 changes it */
static int play,play_new,ticked=1; /* the last picture was the level itself (no menu open, not a menu screen) */
volatile int fps_skip; int fps_hz; unsigned fps_ticks, fps_draws; /* fps_skip: effects that count pictures wait for the next step */
static ll q_freq,q_shown,q_prev,q_next,l_base,l_per; static int off=-1;
#ifdef UW_TEST
static unsigned char*t_base;
#endif
static ll now(void){LARGE_INTEGER l;QueryPerformanceCounter(&l);return l.QuadPart;}

/* The interface animations add a constant 1/60 s each time they are drawn. The constant is 0 for the
   extra pictures, so they keep their normal speed. Each address is read by one instruction only. */
static const unsigned kr[4]={0xfdb384,0xfdb74c,0xfdb750,0xfdb754}; static volatile float*kp[4]; static int k_state,k_zero;
static void ui_clock(int stop){
  if(!k_state){ unsigned char*b=(unsigned char*)GetModuleHandleA(0); k_state=2;
#ifdef UW_TEST
    if(t_base)b=t_base;
#endif
    DWORD o; for(int i=0;i<4;i++){kp[i]=(float*)(b+kr[i]); if(IsBadReadPtr((void*)kp[i],4)||fabsf(*kp[i]-1/60.f)>1e-6f)return;}
    for(int i=0;i<4;i++)if(!VirtualProtect((void*)kp[i],4,PAGE_READWRITE,&o))return; 
    k_state=1; }
  if(k_state!=1||stop==k_zero)return; k_zero=stop; for(int i=0;i<4;i++)*kp[i]=stop?0:1/60.f;
}
/* ---- refresh rate and pacing ---- */
void fps_refresh(void*win){
  static int (*idx)(void*); static int(*mode)(int,void*); struct{unsigned f;int w,h,hz;void*d;}m={0}; char b[128]; int hz=0,on,i=-1; static int said;
  if(off<0)off=uw_level>0||uw_marker("fps60.txt");
  if(!mode){HMODULE s=GetModuleHandleA("SDL2.dll"); if(s){idx=(void*)GetProcAddress(s,"SDL_GetWindowDisplayIndex");mode=(void*)GetProcAddress(s,"SDL_GetCurrentDisplayMode");}}
  if(idx&&mode&&win){i=idx(win); if(i>=0&&mode(i,&m)==0)hz=m.hz;}
  if(hz<=1){DEVMODEA q; memset(&q,0,sizeof q); q.dmSize=sizeof q; if(EnumDisplaySettingsA(0,ENUM_CURRENT_SETTINGS,&q))hz=q.dmDisplayFrequency;}
  f_cap=uw_on&&!off&&hz>65&&hz<=1000; on=f_cap&&f_mode;
  if(said&&hz==fps_hz&&on==fps_on)return; said=1;
  fps_hz=hz; fps_on=on; if(!on){fps_skip=0;ui_clock(0);}
  wsprintfA(b,"screen %d refresh %d Hz: %s\r\n",i,hz,on?"unlocked in levels, menus at 60":off?"off (fps60.txt or safe start)":f_cap?"original 60 fps, F8 changes":"original 60 fps"); uw_log(b);
}
void fps_wait(int vsync_off){ /* before showing a picture */
  if(!fps_on)return; if(!q_freq){LARGE_INTEGER f;QueryPerformanceFrequency(&f);q_freq=f.QuadPart;}
  ll p=q_freq/fps_hz,t=now(),lim=vsync_off?q_next+p:q_shown+p*17/20; /* loose guard if the driver forces vsync off */
  if(lim-t>p)lim=t; 
  while(t<lim){if(lim-t>q_freq/2000)SwitchToThread();else YieldProcessor();t=now();} /* leaves the processor to the other threads of the game */
  q_next=t-lim>p/2?t:lim;
}
static DWORD m_tid; int uw_main_thread(void){return m_tid&&m_tid==GetCurrentThreadId();}
void fps_giveup(void); /* below */
/* numbers for the log: what the game does in each mode */
static struct{ll t0;unsigned d,k;int f0,f1,lv,fr,ok,bad,ent;double dt;ll real,drawn;}M;
static int pl_real,pl_draw,ok_real,ok_draw;
static void m_reset(void){memset(&M,0,sizeof M);M.t0=now();M.d=fps_draws;M.k=fps_ticks;M.f0=-1;}
static void m_log(void){ static int nl,nm; char b[320]; int lv=M.lv>=30; if(lv?nl>=80:nm>=12)return;
  int ms=(int)((now()-M.t0)*1000/q_freq); if(ms<500)return; if(lv)nl++;else nm++;
  wsprintfA(b,"%s, mode %d, %d ms: pictures %d, steps %d",lv?"level":"menu",f_mode,ms,fps_draws-M.d,fps_ticks-M.k); 
  if(lv)wsprintfA(b+lstrlenA(b),", level pictures %d (free %d), level frames %d, effect time %d ms, player path x100: real %d drawn %d, placed %d put back %d not %d",M.lv,M.fr,M.f1-M.f0,(int)(M.dt*1000),(int)(M.real*100>>16),(int)(M.drawn*100>>16),M.ent,M.ok,M.bad);
  wsprintfA(b+lstrlenA(b),", interface clock %s\r\n",k_state==1?"ok":k_state?"NOT FOUND":"unused"); uw_log(b); }
void fps_shown(void){ /* after showing a picture */
  if(!q_freq){LARGE_INTEGER f;QueryPerformanceFrequency(&f);q_freq=f.QuadPart;}
  m_tid=GetCurrentThreadId(); q_prev=q_shown; q_shown=now(); fps_draws++; play=play_new; play_new=0; M.fr+=play; ui_clock(fps_on&&!ticked);
  static int down; int k=(GetAsyncKeyState(VK_F8)&0x8000)!=0;
  if(k&&!down&&f_cap){DWORD p=0;GetWindowThreadProcessId(GetForegroundWindow(),&p);
    if(p==GetCurrentProcessId()){m_log();f_mode=!f_mode;fps_on=f_mode!=0;fps_skip=0;ui_clock(0);m_reset();char b[64];wsprintfA(b,"F8: mode %d\r\n",f_mode);uw_log(b);}}
  down=k; if(!M.t0)m_reset(); else if(q_shown-M.t0>q_freq*5){m_log();m_reset();}
}

/* ---- positions ---- */
#define LIST_N(l) (*(int*)((l)+0x10))
/* What is drawn is not the entity itself but its body (entity+8); the body holds the position (+40h).
   Entity+40h is a speed, not a position. */
typedef struct{ULONG_PTR id;int st,n;int p[2][3];int real[3],draw[3];}Ent; /* p[0]=previous step, p[1]=the one before; n=how many are valid */
#define HN 4096
#define NB 1024
static Ent tab[2][HN]; static int cur_t,used; static Ent cams[2][4]; static int t_frame,t_ok,drawn;
static struct{int mode,real[3],draw[3];}rec[NB]; static int nrec; /* bodies moved for this picture, in list order: the memory
   manager may move the objects while drawing, so addresses are not used to put them back */
static int g_sl,g_sx;
static Ent*find(Ent*t,ULONG_PTR id,int add){ unsigned i=(unsigned)(id>>3)*2654435761u>>20; for(int k=0;k<64;k++,i=(i+1)&(HN-1)){ if(t[i].id==id)return &t[i]; if(!t[i].id){if(!add||used>HN*3/4)return 0;used++;t[i].id=id;return &t[i];} } return 0; }
static u8*list_items(u8*l,int*n){ *n=0; if(!l)return 0; u8*a=*(u8**)(l+8); int c=LIST_N(l); if(!a||c<=0)return 0; int m=*(int*)(a+8); *n=c<m?c:m; return a+16; }
static u8*scene_of(u8*state){ int n; if(!state)return 0; u8*a=list_items(*(u8**)(state+0x28),&n); return n?*(u8**)(a+8*(n-1)):0; }
static ULONG_PTR base_mt; /* entity class, 141049420 */
#define MT(a) (base_mt+((a)-0x141049420LL))
static int is_a(u8*o,ULONG_PTR cls){ if(!o)return 0; ULONG_PTR mt=*(ULONG_PTR*)o&~7ULL; for(int k=0;mt&&k<12;k++){ if(mt==cls)return 1; if(mt<MT(0x140001000)||mt>base_mt+0x1000000)return 0; mt=*(ULONG_PTR*)(mt+8); } return 0; }
#define is_entity(o) is_a(o,base_mt)
#define is_body(o) is_a(o,MT(0x141007340))
/* bodies of everything that is drawn, always in the same order */
static u8*B[NB]; static int nB;
static void body(u8*b){ if(nB<NB&&is_body(b))B[nB++]=b; }
static void bodies(u8*sc){ static const int L[]={0x10,0x48,0x50}; int n,m,i,k,l; u8*c; nB=0;
  for(l=0;l<3;l++){c=list_items(*(u8**)(sc+L[l]),&n);
    for(i=0;i<n;i++){u8*o=*(u8**)(c+8*i);if(!is_entity(o))continue; body(*(u8**)(o+8)); if(is_a(o,MT(0x1410429a0)))body(*(u8**)(o+0xa8));}} /* character: second body */
  c=list_items(*(u8**)(sc+0x40),&n); for(i=0;i<n;i++)body(*(u8**)(c+8*i)); /* loose bodies */
  c=list_items(*(u8**)(sc+0x58),&n); /* parts of the level, each one an array of bodies */
  for(i=0;i<n;i++){u8*o=*(u8**)(c+8*i); if(!is_a(o,MT(0x14104a770)))continue; u8*a=*(u8**)(o+0x10); if(!a)continue; m=*(int*)(a+8); for(k=0;k<m;k++)body(*(u8**)(a+16+8*k));}
}
static void lerp3(Ent*e,int*p,ll a,ll jump){ /* a: 16.16, 0 = previous step, 1 = current; below 0 = between the two before */
  int k; const int*f,*t; e->st=0; if(!e->n)return;
  if(a>=0||e->n<2){f=e->p[0];t=p;if(a<0)a=0;}else{f=e->p[1];t=e->p[0];a+=65536;if(a<0)a=0;}
  for(k=0;k<3;k++)if(llabs((ll)p[k]-e->p[0][k])>jump||llabs((ll)t[k]-f[k])>jump)return; /* teleport or cut */
  for(k=0;k<3;k++){e->real[k]=p[k];e->draw[k]=(int)(f[k]+(((ll)t[k]-f[k])*a>>16));}
  for(k=0;k<3;k++)p[k]=e->draw[k];
  e->st=1; M.ent++;
}
static void back(Ent*e,int*p){ if(e->st!=1)return; e->st=0; if(!memcmp(p,e->draw,12)){memcpy(p,e->real,12);M.ok++;}else M.bad++; }
static void snap(Ent*e,int*p,Ent*o){ e->n=1; memcpy(e->p[0],p,12); if(o&&o->n){memcpy(e->p[1],o->p[0],12);e->n=2;} e->st=0; }
static void put_back(void){ int i,k,g=nB==nrec; /* same lists: same order */
  for(i=0;i<nB;i++){int*p=(int*)(B[i]+0x40);
    k=g?i:0; if(!g){for(;k<nrec;k++)if(rec[k].mode==1&&!memcmp(rec[k].draw,p,12))break; if(k==nrec)continue;}
    if(rec[k].mode!=1)continue; if(!memcmp(p,rec[k].draw,12)){memcpy(p,rec[k].real,12);rec[k].mode=0;M.ok++;}else M.bad++; }
  nrec=0;
}
/* what: 0 = remember, 1 = place between steps, 2 = put back */
static void walk(u8*state,int what,ll a){
  u8*sc=scene_of(state); if(!sc)return; int n,i;
  Ent*T=tab[cur_t],*O=tab[cur_t^1];
  u8*c=list_items(*(u8**)(sc+8),&n);
  for(i=0;i<n&&i<4;i++){u8*o=*(u8**)(c+8*i);if(!o)continue;int*p=(int*)(o+0x28);Ent*e=&cams[cur_t][i];
    if(what==0)snap(e,p,&cams[cur_t^1][i]);else if(what==1)lerp3(e,p,a,3<<16);else back(e,p);}
  bodies(sc); if(what==2){put_back();return;}
  if(what==1)nrec=nB;
  for(i=0;i<nB;i++){int*p=(int*)(B[i]+0x40);ULONG_PTR id=(ULONG_PTR)B[i];Ent*e=find(T,id,what==0);
    if(what==0){if(e&&!e->n)snap(e,p,find(O,id,0));continue;}
    rec[i].mode=0; if(!e||e->st==2)continue; /* listed twice: only once */
    lerp3(e,p,a,3<<15); if(e->st==1){rec[i].mode=1;memcpy(rec[i].real,e->real,12);memcpy(rec[i].draw,e->draw,12);} e->st=2; }
  if(what==1)for(i=0;i<nB;i++){Ent*e=find(T,(ULONG_PTR)B[i],0);if(e)e->st=0;}
}
/* first player: path of the exact position (per step) and of the drawn one (per picture) */
static u8*player(u8*sc){ int n,i; if(!sc)return 0; u8*c=list_items(*(u8**)(sc+0x10),&n);
  for(i=0;i<n;i++){u8*o=*(u8**)(c+8*i); if(is_a(o,MT(0x1410429a0))&&*(int*)(o+0x28)!=-1&&is_body(*(u8**)(o+8)))return *(u8**)(o+8);} return 0; }
static void m_player(u8*state,int*last,ll*sum,int*ok){ u8*b=player(scene_of(state)); if(!b){*ok=0;return;}
  int x=*(int*)(b+0x40),d=abs(x-*last); if(*ok&&d<(3<<16))*sum+=d; *ok=1; *last=x; }
/* an error in the code above: go back to the original 60 fps for good */
void fps_giveup(void){off=1;f_cap=0;fps_on=0;fps_skip=0;drawn=0;t_ok=0;nrec=0;ui_clock(0);}
/* ---- called by the game ---- */
int fps_limit(ll*L){ /* limiter: step not due yet. 1 = go on drawing, 0 = wait as the original does */
  l_per=L[0]; l_base=L[1]-L[2]; return fps_on&&play; } /* menus: always the original timing */
static int zone_seen,zone_new;
void fps_tick(Regs*r,ULONG_PTR x,u8*holder){ /* before each step of the game */
  if(!base_mt)base_mt=(ULONG_PTR)GetModuleHandleA(0)+0x1049420;
  u8*s=*(u8**)(holder+0x58); if(drawn){drawn=0;walk(s,2,0);uw_cam_set(g_sl,g_sx);}
  uw_step="game step"; ticked=1;fps_skip=0;ui_clock(0);fps_ticks++;l_base+=l_per; 
  if(s){m_player(s,&pl_real,&M.real,&ok_real);}
  if(!fps_on||f_mode!=1||!s){t_ok=0;return;}
  int f=*(int*)(s+0x40),cont=t_ok&&(f==t_frame||f==t_frame+1);
  cur_t^=1;used=0;memset(tab[cur_t],0,sizeof tab[0]);memset(cams[cur_t],0,sizeof cams[0]);
  if(!cont){memset(tab[cur_t^1],0,sizeof tab[0]);memset(cams[cur_t^1],0,sizeof cams[0]);}
  walk(s,0,0);t_frame=f;t_ok=1;
}
static void fps_draw2(u8*s);
void fps_draw(Regs*r){ /* rcx = state, before drawing */
  u8*s=(u8*)r->rcx; uw_step="drawing the level"; uw_cam_get(&g_sl,&g_sx);
  if(s){int f=*(int*)(s+0x40);if(M.f0<0||f<M.f1)M.f0=f;M.f1=f;M.lv++;M.dt+=*(float*)((((ULONG_PTR)r-0x80)&~15ULL)+0x30); /* xmm1 saved by the stub */
    }
  fps_draw2(s); if(s)m_player(s,&pl_draw,&M.drawn,&ok_draw);
}
static void fps_draw2(u8*s){ if(!fps_on||!t_ok||!s||l_per<=0)return;
  int f=*(int*)(s+0x40); if(f!=t_frame&&f!=t_frame+1)return;
  /* time of the picture before the last one: every step due by then has certainly run, and the
     moments of display are evenly spaced, so the motion is even too */
  double a=(double)(q_prev-l_base)/l_per; if(a>1)a=1; if(a<-1)a=-1;
  Ent*T=tab[cur_t];(void)T; walk(s,1,(ll)(a*65536)); drawn=1;
}
void fps_drawn(Regs*r,ULONG_PTR x,u8*holder){ /* after drawing */
  if(drawn){drawn=0;walk(*(u8**)(holder+0x58),2,0);uw_cam_set(g_sl,g_sx);}
  ticked=0;fps_skip=fps_on; uw_step="level drawn";
}
void fps_drawn_level(Regs*r,ULONG_PTR x,u8*holder){play_new=1;fps_drawn(r,x,holder);} /* no menu over the level */
/* list filled by the steps and used by the drawing: keep it until the next step */
int fps_zone_end(u8*l){ int clear=!fps_on||(ticked&&!zone_new); zone_new=0; zone_seen=!clear; return clear&&*(int*)(l+8)>0; }
void fps_zone_fill(u8*l){ if(zone_seen){*(int*)(l+0x10)=0;zone_seen=0;} zone_new=1; }
#ifdef UW_TEST
__declspec(dllexport) void uwt_fps(int hz){fps_hz=hz;f_mode=fps_on=hz>65;LARGE_INTEGER f;QueryPerformanceFrequency(&f);q_freq=f.QuadPart;}
__declspec(dllexport) void uwt_cycle(int vs){fps_wait(!vs);fps_shown();}
__declspec(dllexport) void uwt_mt(ULONG_PTR m){base_mt=m;t_base=(unsigned char*)m-0x1049420;}
#endif
