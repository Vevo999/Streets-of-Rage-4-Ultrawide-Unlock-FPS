/* Safety net and crash notes.
   - guard(): our code that reads game objects runs under it. If it touches invalid memory, the hook is
     abandoned, the FPS part is switched off and the game goes on.
   - when the game closes because of an error, the reason and the place are written to the log. */
#include "uw.h"
extern int fps_on; void fps_giveup(void);
static unsigned char*gb; static DWORD gsz; static HMODULE me;
volatile ULONG_PTR g_rsp; volatile DWORD g_tid; void guard_back(void);
const char*volatile uw_step="start";
/* guard(regs, -, rsi, fn): calls fn(regs, -, rsi); rax is not used */
__asm__(".text\n.globl guard\nguard:\n"
" push %rbp\n push %rbx\n push %rsi\n push %rdi\n push %r12\n push %r13\n push %r14\n push %r15\n sub $0xc8,%rsp\n"
" movaps %xmm6,0x20(%rsp)\n movaps %xmm7,0x30(%rsp)\n movaps %xmm8,0x40(%rsp)\n movaps %xmm9,0x50(%rsp)\n movaps %xmm10,0x60(%rsp)\n"
" movaps %xmm11,0x70(%rsp)\n movaps %xmm12,0x80(%rsp)\n movaps %xmm13,0x90(%rsp)\n movaps %xmm14,0xa0(%rsp)\n movaps %xmm15,0xb0(%rsp)\n"
" xor %eax,%eax\n xor %ebx,%ebx\n lock cmpxchg %rsp,g_rsp(%rip)\n jne 1f\n inc %ebx\n mov %gs:0x48,%eax\n mov %eax,g_tid(%rip)\n"
"1: call *%r9\n test %ebx,%ebx\n je 2f\n"
".globl guard_back\nguard_back:\n movl $0,g_tid(%rip)\n movq $0,g_rsp(%rip)\n"
"2: movaps 0x20(%rsp),%xmm6\n movaps 0x30(%rsp),%xmm7\n movaps 0x40(%rsp),%xmm8\n movaps 0x50(%rsp),%xmm9\n movaps 0x60(%rsp),%xmm10\n"
" movaps 0x70(%rsp),%xmm11\n movaps 0x80(%rsp),%xmm12\n movaps 0x90(%rsp),%xmm13\n movaps 0xa0(%rsp),%xmm14\n movaps 0xb0(%rsp),%xmm15\n"
" add $0xc8,%rsp\n pop %r15\n pop %r14\n pop %r13\n pop %r12\n pop %rdi\n pop %rsi\n pop %rbx\n pop %rbp\n ret\n");

static void where(char*o,ULONG_PTR a){ HMODULE m=0; char p[MAX_PATH]; const char*n=p; 
  if(a-(ULONG_PTR)gb<gsz){wsprintfA(o,"game+%x",(unsigned)(a-(ULONG_PTR)gb));return;}
  if(!GetModuleHandleExA(6,(LPCSTR)a,&m)||!m||!GetModuleFileNameA(m,p,MAX_PATH)){wsprintfA(o,"unknown place");return;}
  for(char*q=p;*q;q++)if(*q=='\\')n=q+1; /* file name only, no folders */
  wsprintfA(o,"%.40s+%x",n,(unsigned)(a-(ULONG_PTR)m)); }
/* addresses of game code found on the stack: where the game was */
static void stack(char*o,ULONG_PTR sp){ ULONG_PTR v; MEMORY_BASIC_INFORMATION mi; int n=0; o[0]=0;
  if(!sp||!VirtualQuery((void*)sp,&mi,sizeof mi)||mi.State!=MEM_COMMIT)return;
  ULONG_PTR e=(ULONG_PTR)mi.BaseAddress+mi.RegionSize; if(e>sp+0x4000)e=sp+0x4000;
  for(sp&=~7ULL;sp+8<=e&&n<24;sp+=8){v=*(ULONG_PTR*)sp-(ULONG_PTR)gb; if(v>=0x83000&&v<0xad9d48&&gb[v-5]==0xe8){wsprintfA(o+lstrlenA(o)," %x",(unsigned)v);n++;}} }
static void note(const char*what,EXCEPTION_RECORD*r,ULONG_PTR ip,ULONG_PTR sp){ static volatile LONG n; char b[1024],w[64],s[320]; if(InterlockedIncrement(&n)>6)return;
  where(w,ip); stack(s,sp);
  wsprintfA(b,"%s: code %x at %s, access %x %x, last step: %s, thread %s\r\n  game stack:%s\r\n",what,r?(unsigned)r->ExceptionCode:0,w,
    r&&r->NumberParameters>0?(unsigned)r->ExceptionInformation[0]:0,r&&r->NumberParameters>1?(unsigned)r->ExceptionInformation[1]:0,uw_step,uw_main_thread()?"main":"other",s);
  uw_log(b); }
static LONG CALLBACK veh(EXCEPTION_POINTERS*e){ EXCEPTION_RECORD*r=e->ExceptionRecord; CONTEXT*c=e->ContextRecord; DWORD k=r->ExceptionCode;
  if(k!=EXCEPTION_ACCESS_VIOLATION&&k!=EXCEPTION_ILLEGAL_INSTRUCTION&&k!=EXCEPTION_INT_DIVIDE_BY_ZERO&&k!=EXCEPTION_IN_PAGE_ERROR)return EXCEPTION_CONTINUE_SEARCH;
  if(g_rsp&&g_tid==GetCurrentThreadId()){ note("PROTECTED (game goes on, high fps off)",r,c->Rip,c->Rsp);
    fps_giveup(); c->Rsp=g_rsp; c->Rip=(ULONG_PTR)guard_back; return EXCEPTION_CONTINUE_EXECUTION; }
  if(c->Rip-(ULONG_PTR)me<0x400000)note("ERROR inside this fix",r,c->Rip,c->Rsp); /* errors of the game itself: noted only if it closes */
  return EXCEPTION_CONTINUE_SEARCH; }
static LPTOP_LEVEL_EXCEPTION_FILTER prev; int uw_closing,uw_quit;
static LONG WINAPI last(EXCEPTION_POINTERS*e){ if(!uw_closing){uw_closing=1;if(!uw_quit)uw_failed();note("GAME CLOSED BY AN ERROR",e->ExceptionRecord,e->ContextRecord->Rip,e->ContextRecord->Rsp);}
  return prev?prev(e):EXCEPTION_CONTINUE_SEARCH; }
typedef void(WINAPI*FF)(EXCEPTION_RECORD*,CONTEXT*,DWORD); static FF ff;
static void WINAPI failfast(EXCEPTION_RECORD*r,CONTEXT*c,DWORD f){ 
  if(!uw_closing){uw_closing=1;if(!uw_quit)uw_failed();note("GAME CLOSED BY AN ERROR (fail fast)",r,c?c->Rip:(ULONG_PTR)__builtin_return_address(0),c?c->Rsp:(ULONG_PTR)__builtin_frame_address(0));}
  ff(r,c,f); }
void crash_init(unsigned char*base,DWORD size,HMODULE self){ gb=base;gsz=size;me=self; 
  AddVectoredExceptionHandler(1,veh); prev=SetUnhandledExceptionFilter(last);
  FF*s=(FF*)(base+0xada0a0); DWORD o; FF real=(FF)GetProcAddress(GetModuleHandleA("kernel32.dll"),"RaiseFailFastException");
  if(real&&*s==real&&VirtualProtect(s,8,PAGE_READWRITE,&o)){ff=real;*s=failfast;VirtualProtect(s,8,o,&o);} else uw_log("note: fail fast not watched\r\n");
}
#ifdef UW_TEST
static void bad(Regs*r){ volatile int*volatile q=(void*)0x10; *q=1; } static void fine(Regs*r){ r->rcx=5; }
void guard(Regs*,ULONG_PTR,void*,void(*)(Regs*));
__declspec(dllexport) int uwt_guard(int k){ Regs r={0}; guard(&r,0,0,k?bad:fine); return (int)r.rcx+(g_rsp||g_tid?100:0); }
__declspec(dllexport) void uwt_die(int k){ if(k)failfast(0,0,0); else bad(0); }
#endif
