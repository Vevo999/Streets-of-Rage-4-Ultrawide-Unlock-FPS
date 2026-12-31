/* Streets of Rage 4 ultrawide fix: FNA3D.dll proxy.
   - Forwards every export to FNA3D_orig.dll (the game's own file).
   - Patches the game code in memory only. If any byte differs from the expected
     game version, nothing is changed.
   Parts: hooks.c (camera, gameplay bounds), fill.c (mirror fill with D3D11). */
#include <windows.h>
#include "uw.h"
#include "patches.h"
#ifdef FPS_ONLY /* unlocked fps only, for 16:9: no ultrawide change at all */
#define N 0u
#define LOGFILE "unlockfps.log"
#define TITLE "unlock fps v2 (16:9)"
#else
#define N (sizeof patches/sizeof patches[0])
#define LOGFILE "ultrawide.log"
#define TITLE "ultrawide fix v11"
#endif
#define PL 1100
#define SAFEFILE "mod_safe.txt"
static HMODULE self; void guard(void); /* crash.c */
int uw_on, scrW, scrH;

static void path_of(WCHAR*p,const char*name){ /* p: PL; wide, so folders with any letters work */
  DWORD n=GetModuleFileNameW(self,p,PL-40); while(n&&p[n-1]!='\\')n--; for(;(p[n]=(unsigned char)*name);n++)name++;
}
int uw_marker(const char*name){ WCHAR p[PL]; path_of(p,name); return GetFileAttributesW(p)!=INVALID_FILE_ATTRIBUTES; }
void uw_log(const char*s){
  static int started; WCHAR p[PL]; DWORD w; path_of(p,LOGFILE);
  HANDLE h=CreateFileW(p,FILE_APPEND_DATA,FILE_SHARE_READ,0,started?OPEN_ALWAYS:CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
  started=1; if(h==INVALID_HANDLE_VALUE)return; WriteFile(h,s,lstrlenA(s),&w,0); CloseHandle(h);
}
#ifndef FPS_ONLY
/* hud_size.txt: "size place" in percent, read again while the game runs */
void hud_read(void){ static DWORD last,seen=1; static FILETIME ft; WCHAR p[PL]; WIN32_FILE_ATTRIBUTE_DATA a; char b[64]={0}; DWORD r=0,now=GetTickCount(); int v[2]={100,100},i=0,k,n;
  if(last&&now-last<200)return; last=now|1; path_of(p,"hud_size.txt");
  if(!GetFileAttributesExW(p,GetFileExInfoStandard,&a)){if(seen){seen=0;hud_size=hud_place=100;}return;}
  if(seen==2&&!CompareFileTime(&ft,&a.ftLastWriteTime))return;
  HANDLE h=CreateFileW(p,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_EXISTING,0,0); if(h==INVALID_HANDLE_VALUE)return;
  ReadFile(h,b,sizeof b-1,&r,0); CloseHandle(h); if(!r)return; ft=a.ftLastWriteTime; seen=2;
  for(k=0;k<2;k++){ while(b[i]&&(b[i]<'0'||b[i]>'9'))i++; if(!b[i])break; for(n=0;b[i]>='0'&&b[i]<='9';i++)if(n<10000)n=n*10+b[i]-'0'; v[k]=n; }
  hud_size=v[0]<50?50:v[0]>200?200:v[0]; hud_place=v[1]>100?100:v[1]; }
#endif
/* Safe start: counts the times in a row that the game closed by an error. Two in a row turn off one part of
   the mod at the next start: 1 high fps, 2 also the sides drawn on the GPU, 3 everything. A normal exit
   forgets a single error. Another version of the mod, or deleting mod_safe.txt, starts from zero. */
int uw_level; static int fails;
static void fails_save(int n){ WCHAR p[PL]; char b[128]; DWORD w; path_of(p,SAFEFILE); fails=n;
  if(!n){DeleteFileW(p);return;}
  HANDLE h=CreateFileW(p,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0); if(h==INVALID_HANDLE_VALUE)return;
  wsprintfA(b,"%d %s\r\n",n,TITLE); WriteFile(h,b,lstrlenA(b),&w,0); CloseHandle(h); }
static void fails_load(void){ WCHAR p[PL]; char b[128]={0},t[64]; DWORD r=0; path_of(p,SAFEFILE); fails=uw_level=0;
  HANDLE h=CreateFileW(p,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0); if(h==INVALID_HANDLE_VALUE)return;
  ReadFile(h,b,sizeof b-1,&r,0); CloseHandle(h); if(b[0]<'1'||b[0]>'6'||b[1]!=' ')return;
  lstrcpyA(t,TITLE); if(memcmp(b+2,t,lstrlenA(t)))return; fails=b[0]-'0'; uw_level=fails/2;
#ifdef FPS_ONLY
  if(uw_level)uw_level=3; /* there is only one part */
#endif
}
void uw_failed(void){ if(fails<6)fails_save(fails+1); }
/* the game's own DLL must be next to this one, under its new name */
static int install_error(void){ WCHAR p[PL]; WIN32_FILE_ATTRIBUTE_DATA a; const char*m=0; path_of(p,"FNA3D_orig.dll");
  if(!GetFileAttributesExW(p,GetFileExInfoStandard,&a))m="FNA3D_orig.dll is missing. Rename the game's own FNA3D.dll to FNA3D_orig.dll before copying the mod.";
  else if(!a.nFileSizeHigh&&a.nFileSizeLow<300000)m="FNA3D_orig.dll is an old copy of the mod, not the game's file. Delete both files, verify the game files on Steam and install again.";
  if(!m)return 0; uw_log("ERROR: "); uw_log(m); uw_log("\r\n");
#ifndef UW_TEST
  MessageBoxA(0,m,"Streets of Rage 4 mod: wrong installation",MB_ICONERROR|MB_SETFOREGROUND);
#endif
  return 1; }
static int put(unsigned char*d,const unsigned char*s,unsigned n){
  DWORD old,tmp; if(!VirtualProtect(d,n,PAGE_EXECUTE_READWRITE,&old))return 0;
  memcpy(d,s,n); VirtualProtect(d,n,old,&tmp); FlushInstructionCache(GetCurrentProcess(),d,n); return 1;
}
/* memory within reach of a rel32 call from the game code */
static unsigned char*near_alloc(unsigned char*base){
  for(ULONG_PTR a=((ULONG_PTR)base&~0xffffULL)-0x10000; a>(ULONG_PTR)base-0x60000000 && a>0x10000; a-=0x10000){
    void*p=VirtualAlloc((void*)a,8192,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE); if(p)return p; }
  for(ULONG_PTR a=(ULONG_PTR)base+0x2000000; a<(ULONG_PTR)base+0x60000000; a+=0x10000){
    void*p=VirtualAlloc((void*)a,8192,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE); if(p)return p; }
  return 0;
}
static unsigned char*emit(unsigned char*c,const char*hex){
  for(;*hex;hex++){ if(*hex==' ')continue; int h=*hex<='9'?*hex-'0':*hex-'a'+10; hex++; int l=*hex<='9'?*hex-'0':*hex-'a'+10; *c++=h*16+l; } return c;
}
static unsigned char*imm(unsigned char*c,const void*v){ memcpy(c,&v,8); return c+8; }
/* PRE stub: saves the volatile registers, calls fn(regs), restores, jumps to the original target.
   The original return address stays on the stack, so the .NET stack walker is not affected. */
static unsigned char*stub_pre(unsigned char*c,void(*fn)(Regs*),void*orig){
  c=emit(c,"50 41 53 41 52 41 51 41 50 52 51 55 48 89 e5 48 81 ec 80 00 00 00 48 83 e4 f0"); /* push..; mov rbp,rsp; sub rsp,80; and rsp,-16 */
  c=emit(c,"0f 11 44 24 20 0f 11 4c 24 30 0f 11 54 24 40 0f 11 5c 24 50 0f 11 64 24 60 0f 11 6c 24 70"); /* xmm0-5 */
  c=emit(c,"48 89 e9 0f 28 cb 49 89 f0 49 b9"); c=imm(c,(void*)fn); c=emit(c,"48 b8"); c=imm(c,(void*)guard); c=emit(c,"ff d0"); /* rcx=rbp; guard: fn(regs, -, rsi of the caller) */
  c=emit(c,"0f 10 44 24 20 0f 10 4c 24 30 0f 10 54 24 40 0f 10 5c 24 50 0f 10 64 24 60 0f 10 6c 24 70");
  c=emit(c,"48 89 ec 5d 59 5a 41 58 41 59 41 5a 41 5b 58 ff 25 00 00 00 00"); return imm(c,orig);
}
/* REPLACE stub: r9 = rsp, jump to our leaf function */
static unsigned char*stub_rep(unsigned char*c,void*fn){ c=emit(c,"49 89 e1 ff 25 00 00 00 00"); return imm(c,fn); }

/* WALL stub: runs the original load, then moves the wall outwards (not when it is "no wall") */
static unsigned char*stub_wall(unsigned char*c,const unsigned char*ins,int n){
  int reg=((ins[n-5]>>3)&7)|(n==7&&(ins[0]&4)?8:0); memcpy(c,ins,n); c+=n;
  if(reg>7)*c++=0x41; *c++=0x81;*c++=0xf8+(reg&7);c=emit(c,"00 00 00 c0"); /* cmp reg,-0x40000000 */
  c=emit(c,"7c"); unsigned char*j=c++; c=emit(c,"51 48 b9"); c=imm(c,&uw_extra);
  if(reg==1){ /* reg is ecx: subtract through the stack copy */ c-=11; c=emit(c,"50 48 b8"); c=imm(c,&uw_extra); c=emit(c,"2b 08 58"); }
  else { if(reg>7)*c++=0x44; *c++=0x2b;*c++=1+(reg&7)*8; *c++=0x59; }
  *j=(unsigned char)(c-j-1); *c++=0xc3; return c;
}
/* RIGHT WALL stub: end of the function that returns the right wall; the camera keeps the original value */
#define RW 0x415f7f
static const unsigned char rw_o[7]={0x8d,0x04,0x3e,0x48,0x83,0xc4,0x28};
static unsigned char*stub_right(unsigned char*c,unsigned char*base){
  c=emit(c,"8d 04 3e 48 b9"); c=imm(c,base+0x3d660c); c=emit(c,"48 39 4c 24 38 74 0c 48 b9"); c=imm(c,&uw_extra);
  c=emit(c,"03 01 48 83 c4 28 ff 25 00 00 00 00"); return imm(c,base+RW+7);
}

/* FPS stubs: jumps placed inside functions (stack aligned there); see fps.c */
typedef struct{unsigned rva,n;unsigned char o[8];}J;
static const J fj[4]={{0x5788f5,5,{0x48,0x3b,0xc1,0x7e,0x2a}},{0x366ac3,6,{0x83,0x7e,0x08,0x00,0x7e,0x29}},
  {0x365f8f,7,{0x48,0x83,0xc7,0x08,0x8b,0x4f,0x08}},{0x3bf405,5,{0xf3,0x0f,0x10,0x40,0x60}}};
static unsigned char*stub_fps(unsigned char*c,int k,unsigned char*b){
#define GO(a) c=emit(c,"ff 25 00 00 00 00"); c=imm(c,b+(a))
#define CALL(f) c=emit(c,"48 83 ec 20 48 b8"); c=imm(c,(void*)(f)); c=emit(c,"ff d0 48 83 c4 20")
  if(k==0){c=emit(c,"48 89 d9");CALL(fps_limit);c=emit(c,"85 c0 75 0e");GO(0x5788fa);GO(0x578a98);}
  if(k==1){c=emit(c,"48 89 f1");CALL(fps_zone_end);c=emit(c,"85 c0 75 0e");GO(0x366af2);GO(0x366ac9);}
  if(k==2){c=emit(c,"48 89 f9");CALL(fps_zone_fill);c=emit(c,"48 83 c7 08 8b 4f 08");GO(0x365f96);}
  if(k==3){c=emit(c,"48 b9");c=imm(c,(void*)&fps_skip);c=emit(c,"83 39 00 75 13 f3 0f 10 40 60");GO(0x3bf40a);GO(0x3bf498);}
  return c;
}

__declspec(dllexport) int uw_apply(unsigned char*base){
  IMAGE_NT_HEADERS*nt=(IMAGE_NT_HEADERS*)(base+((IMAGE_DOS_HEADER*)base)->e_lfanew);
  DWORD size=nt->OptionalHeader.SizeOfImage,old; unsigned i,k; int nh; const Hook*h=uw_hooks(&nh);
  for(i=0;i<N;i++){
    if(patches[i].rva+patches[i].n>size){uw_log("ERROR: unknown game version, fix not applied\r\n");return 1;}
    for(k=0;k<patches[i].n;k++) if(base[patches[i].rva+k]!=patches[i].o[k]){
      char b[128]; wsprintfA(b,"ERROR: unknown game version, fix not applied (rva %x)\r\n",patches[i].rva+k); uw_log(b); return 1;}
  }
  if(size<0x1000000){uw_log("ERROR: unknown game version, fix not applied\r\n");return 1;} /* every address below is under this size */
  for(i=0;i<(unsigned)nh;i++){ int rel; memcpy(&rel,base+h[i].site+1,4);
    if(base[h[i].site]!=0xe8||h[i].site+5+rel!=h[i].target){char b[128]; wsprintfA(b,"ERROR: unknown game version, fix not applied (call %x)\r\n",h[i].site); uw_log(b); return 1;} }
  for(i=0;i<(unsigned)uw_nwalls;i++){ const unsigned char*q=base+uw_walls[i]; if(*q==0x44)q++;
    if(q[0]!=0x8b||(q[1]&0xc7)!=0x80||*(const int*)(q+2)!=0xf0){uw_log("ERROR: unknown game version, fix not applied (wall)\r\n");return 1;} }
#ifndef FPS_ONLY
  if(memcmp(base+RW,rw_o,7)){uw_log("ERROR: unknown game version, fix not applied (right wall)\r\n");return 1;}
#endif
  for(i=0;i<4;i++)if(memcmp(base+fj[i].rva,fj[i].o,fj[i].n)){uw_log("ERROR: unknown game version, fix not applied (fps)\r\n");return 1;}
  unsigned char*wat[16],*fat[4],*rat; unsigned char*mem=near_alloc(base),*c=mem; if(!mem){uw_log("ERROR: no memory near the game code\r\n");return 3;}
  unsigned char*at[32];
  for(i=0;i<(unsigned)nh;i++){ at[i]=c; c=h[i].rep?stub_rep(c,h[i].rep):stub_pre(c,h[i].pre,base+h[i].target); c=(unsigned char*)(((ULONG_PTR)c+15)&~15ULL); }
  for(i=0;i<(unsigned)uw_nwalls;i++){ wat[i]=c; c=stub_wall(c,base+uw_walls[i],base[uw_walls[i]]==0x44?7:6); c=(unsigned char*)(((ULONG_PTR)c+15)&~15ULL); }
  rat=c; (void)rat; c=stub_right(c,base);
  for(i=0;i<4;i++){ c=(unsigned char*)(((ULONG_PTR)c+15)&~15ULL); fat[i]=c; c=stub_fps(c,i,base); }
  if(!VirtualProtect(mem,8192,PAGE_EXECUTE_READ,&old)){uw_log("ERROR: VirtualProtect failed\r\n");return 2;}
  FlushInstructionCache(GetCurrentProcess(),mem,8192);
  for(i=0;i<N;i++) if(!put(base+patches[i].rva,patches[i].w,patches[i].n)){uw_log("ERROR: VirtualProtect failed\r\n");return 2;} /* 0 = code cave, before its callers */
  for(i=0;i<(unsigned)nh;i++){ int rel=(int)(at[i]-(base+h[i].site+5)); if(!put(base+h[i].site+1,(unsigned char*)&rel,4)){uw_log("ERROR: VirtualProtect failed\r\n");return 2;} }
  for(i=0;i<(unsigned)uw_nwalls;i++){ unsigned char*q=base+uw_walls[i],b[7]={0xe8,0,0,0,0,0x90,0x90}; int rel=(int)(wat[i]-(q+5)); memcpy(b+1,&rel,4); put(q,b,*q==0x44?7:6); }
#ifndef FPS_ONLY
  { unsigned char b[7]={0xe9,0,0,0,0,0x90,0x90}; int rel=(int)(rat-(base+RW+5)); memcpy(b+1,&rel,4); put(base+RW,b,7); }
#endif
  for(i=0;i<4;i++){ unsigned char b[7]={0xe9,0,0,0,0,0x90,0x90}; int rel=(int)(fat[i]-(base+fj[i].rva+5)); memcpy(b+1,&rel,4); put(base+fj[i].rva,b,fj[i].n); }
#ifndef FPS_ONLY
  { /* the game's five 16:9 numbers; another ultrawide edit of SOR4.exe changes them and that breaks the sizes */
    static const unsigned ar[5]={0xfda540,0xfda640,0xfda730,0xfdd3a8,0xfdd3ac}; static const unsigned char k[4]={0x39,0x8e,0xe3,0x3f}; int bad=0;
    for(i=0;i<5;i++)if(memcmp(base+ar[i],k,4)){bad++;put(base+ar[i],k,4);}
    if(bad){char b[160];wsprintfA(b,"NOTE: SOR4.exe has another ultrawide edit (%d numbers changed); put back to 16:9 in memory\r\n",bad);uw_log(b);} }
#endif
  uw_on=1; uw_log("OK: " TITLE " applied\r\n"); crash_init(base,size,self);
#ifndef FPS_ONLY
  if(uw_marker("ultrawide_online.txt")){ uw_narrow_gameplay=1; uw_log("ultrawide_online.txt found: gameplay limits stay 16:9\r\n"); }
#endif
  return 0;
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD r,LPVOID x){
  if(r==DLL_PROCESS_ATTACH){self=h;DisableThreadLibraryCalls(h); if(install_error())return TRUE;
    fails_load(); if(uw_level){char b[256];wsprintfA(b,"SAFE START %d: the game closed by an error %d times, %s. Delete mod_safe.txt to try everything again.\r\n",uw_level,fails,
      uw_level>2?"the mod is off":uw_level==2?"high fps and side pictures are off":"high fps is off");uw_log(b);}
    if(uw_level<3)uw_apply((unsigned char*)GetModuleHandleA(0));}
  if(r==DLL_PROCESS_DETACH&&x&&!uw_closing&&(fails&1))fails_save(fails-1);
  return TRUE;
}
#ifdef UW_TEST
__declspec(dllexport) void uwt_read(int*o){hud_read();o[0]=hud_size;o[1]=hud_place;}
static ULONG_PTR seen[4]; static void rec(Regs*r){seen[0]=r->rcx;seen[1]=r->rdx;seen[2]=((ULONG_PTR*)(&r->ret+1))[4];r->rcx=77;__asm__ volatile("pcmpeqd %%xmm0,%%xmm0\n pcmpeqd %%xmm3,%%xmm3\n mov $5,%%r10\n mov $6,%%r11":::"xmm0","xmm3","r10","r11");}
static double org(int a,double b,int c,double d,int e,double f){return a+b*10+c*100+d*1000+e*10000.+f*100000;}
__declspec(dllexport) double uwt_stub(ULONG_PTR*o){unsigned char*m=near_alloc((unsigned char*)GetModuleHandleA(0));stub_pre(m,rec,org);DWORD k;VirtualProtect(m,4096,PAGE_EXECUTE_READ,&k);double r=((double(*)(int,double,int,double,int,double))m)(1,2,3,4,5,6);memcpy(o,seen,32);return r;}
#endif
