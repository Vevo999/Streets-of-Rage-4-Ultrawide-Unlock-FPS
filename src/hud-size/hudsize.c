/* HUD Size: chooses the size and the place of the HUD of the Streets of Rage 4 ultrawide mod.
   Writes "size place" (percent) to hud_size.txt next to this program; the mod reads it while the game runs. */
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#define PL 1100
static HWND win,tb[2],val[2],msg,btn; static HFONT font,big; static int dpi=96,pt,v[2]={100,100},bad; static WCHAR dir[PL];
#define S(x) MulDiv(x,dpi,96)
#define T(en,br) (pt?L##br:L##en)
static void path(WCHAR*p,const WCHAR*n){lstrcpyW(p,dir);lstrcatW(p,n);}
static void load(void){ WCHAR p[PL]; char b[64]={0}; DWORD r=0; int i=0,k,n; path(p,L"hud_size.txt");
  HANDLE h=CreateFileW(p,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,0,0); if(h==INVALID_HANDLE_VALUE)return; ReadFile(h,b,63,&r,0); CloseHandle(h);
  for(k=0;k<2;k++){while(b[i]&&(b[i]<'0'||b[i]>'9'))i++; if(!b[i])break; for(n=0;b[i]>='0'&&b[i]<='9';i++)if(n<10000)n=n*10+b[i]-'0'; v[k]=n;}
  if(v[0]<50)v[0]=50; if(v[0]>200)v[0]=200; if(v[1]>100)v[1]=100; }
static void save(void){ WCHAR p[PL]; char b[64]; DWORD w=0; int n; path(p,L"hud_size.txt"); n=wsprintfA(b,"%d %d\r\n",v[0],v[1]);
  HANDLE h=CreateFileW(p,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0); if(h!=INVALID_HANDLE_VALUE){WriteFile(h,b,n,&w,0);CloseHandle(h);} bad=(int)w!=n; }
static void show(void){ WCHAR b[64],p[PL]; RECT r={0,S(214),S(520),S(400)}; wsprintfW(b,L"%d%%",v[0]); SetWindowTextW(val[0],b); wsprintfW(b,L"%d%%",v[1]); SetWindowTextW(val[1],b);
  path(p,L"FNA3D.dll"); int no=GetFileAttributesW(p)==INVALID_FILE_ATTRIBUTES;
  SetWindowTextW(msg,no?T("Put this program in the game's x64 folder, next to the mod's FNA3D.dll.","Coloque este programa na pasta x64 do jogo, junto do FNA3D.dll do mod."):
    bad?T("Could not save hud_size.txt in this folder.","N\u00e3o consegui salvar o hud_size.txt nesta pasta."):
    T("The change shows at once, even with the game open. In a level, press Alt+Tab.","A mudan\u00e7a aparece na hora, mesmo com o jogo aberto. Na fase, use Alt+Tab."));
  InvalidateRect(win,&r,0); }
static void bar(HDC d,double x0,double y0,double x1,double y1,COLORREF c){ RECT r={(int)x0,(int)y0,(int)x1,(int)y1}; HBRUSH b=CreateSolidBrush(c); FillRect(d,&r,b); DeleteObject(b); }
/* small picture of the screen with the parts of the HUD, same rules as the mod */
static void preview(HDC d){ int sw=GetSystemMetrics(SM_CXSCREEN),sh=GetSystemMetrics(SM_CYSCREEN); double W=S(480),H=W*sh/sw,mx=S(170); if(H>mx){H=mx;W=H*sw/sh;} double X=S(20)+(S(480)-W)/2,Y=S(222)+(mx-H)/2;
  RECT a={0,S(214),S(520),S(400)}; FillRect(d,&a,GetSysColorBrush(COLOR_BTNFACE)); bar(d,X,Y,X+W,Y+H,RGB(38,42,58));
  double hh=H; if(sw*9<sh*16)hh=W*9/16; double s0=hh/1080,s=s0*v[0]/100,w16=hh*16/9,w=w16+(W-w16)*v[1]/100,l=X+(W-w)/2,r=l+w,y0=Y+(H-hh)/2;
  bar(d,X+W/2-s0*60,Y+H/2-s0*100,X+W/2+s0*60,Y+H/2+s0*300,RGB(70,76,100)); /* a character, for scale */
  HRGN g=CreateRectRgn((int)X,(int)Y,(int)(X+W),(int)(Y+H)); SelectClipRgn(d,g);
  bar(d,l+66*s,y0+50*s,l+210*s,y0+164*s,RGB(214,60,60)); bar(d,l+210*s,y0+118*s,l+836*s,y0+142*s,RGB(46,190,110));
  bar(d,l+100*s,y0+332*s,l+307*s,y0+428*s,RGB(240,240,240)); bar(d,r-308*s,y0+hh/2-210*s,r-108*s,y0+hh/2-10*s,RGB(250,190,50));
  double k=s; if(k>W/1500)k=W/1500; bar(d,X+W/2-700*k,y0+hh-150*k,X+W/2+700*k,y0+hh-120*k,RGB(210,70,160)); SelectClipRgn(d,0); DeleteObject(g); }
static HWND mk(const WCHAR*c,const WCHAR*t,DWORD s,int x,int y,int w,int h,HFONT f,int id){ HWND k=CreateWindowW(c,t,WS_CHILD|WS_VISIBLE|s,S(x),S(y),S(w),S(h),win,(HMENU)(INT_PTR)id,0,0); SendMessageW(k,WM_SETFONT,(WPARAM)f,1); return k; }
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM a,LPARAM b){ switch(m){
  case WM_HSCROLL: { int i=(HWND)b==tb[1],n=(int)SendMessageW(tb[i],TBM_GETPOS,0,0); if(n!=v[i]||LOWORD(a)==TB_ENDTRACK){v[i]=n;save();show();} return 0; }
  case WM_COMMAND: if(LOWORD(a)==1){v[0]=v[1]=100;SendMessageW(tb[0],TBM_SETPOS,1,100);SendMessageW(tb[1],TBM_SETPOS,1,100);save();show();} else if(LOWORD(a)==IDCANCEL)DestroyWindow(h); return 0;
  case WM_PAINT: { PAINTSTRUCT p; HDC d=BeginPaint(h,&p),c=CreateCompatibleDC(d); RECT r; GetClientRect(h,&r); HBITMAP z=CreateCompatibleBitmap(d,r.right,r.bottom),o=SelectObject(c,z); preview(c); BitBlt(d,0,S(214),r.right,S(186),c,0,S(214),SRCCOPY); SelectObject(c,o); DeleteObject(z); DeleteDC(c); EndPaint(h,&p); return 0; }
  case WM_DESTROY: PostQuitMessage(0); return 0; }
  return DefWindowProcW(h,m,a,b); }
int WINAPI WinMain(HINSTANCE i,HINSTANCE q,LPSTR c,int n){ MSG m; WNDCLASSW w={0}; RECT r; INITCOMMONCONTROLSEX x={sizeof x,ICC_BAR_CLASSES}; 
  SetProcessDPIAware(); InitCommonControlsEx(&x); HDC d=GetDC(0); dpi=GetDeviceCaps(d,LOGPIXELSX); ReleaseDC(0,d); pt=PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_PORTUGUESE; if(c&&c[0]=='p')pt=1;
  int k=GetModuleFileNameW(0,dir,PL-40); while(k&&dir[k-1]!='\\')k--; dir[k]=0; load();
  w.lpfnWndProc=proc;w.hInstance=i;w.lpszClassName=L"sor4hud";w.hCursor=LoadCursor(0,IDC_ARROW);w.hbrBackground=GetSysColorBrush(COLOR_BTNFACE);w.hIcon=LoadIcon(0,IDI_APPLICATION); RegisterClassW(&w);
  font=CreateFontW(-S(14),0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI"); big=CreateFontW(-S(17),0,0,0,600,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
  DWORD st=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX; r.left=r.top=0;r.right=S(520);r.bottom=S(490); AdjustWindowRect(&r,st,0);
  win=CreateWindowW(L"sor4hud",T("HUD Size - Streets of Rage 4","Tamanho do HUD - Streets of Rage 4"),st,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,0,0,i,0);
  mk(L"STATIC",T("HUD size","Tamanho do HUD"),0,20,16,380,26,big,0); val[0]=mk(L"STATIC",L"",SS_RIGHT,420,16,80,26,big,0); tb[0]=mk(TRACKBAR_CLASSW,L"",WS_TABSTOP|TBS_AUTOTICKS,12,44,496,34,font,10);
  mk(L"STATIC",T("50% small, 100% original size, 200% double","50% pequeno, 100% tamanho original, 200% dobro"),0,20,80,480,20,font,0);
  mk(L"STATIC",T("HUD position","Posi\u00e7\u00e3o do HUD"),0,20,116,380,26,big,0); val[1]=mk(L"STATIC",L"",SS_RIGHT,420,116,80,26,big,0); tb[1]=mk(TRACKBAR_CLASSW,L"",WS_TABSTOP|TBS_AUTOTICKS,12,144,496,34,font,11);
  mk(L"STATIC",T("0% near the centre, 100% at the edges of a wide screen","0% perto do centro, 100% nas bordas da tela larga"),0,20,180,480,20,font,0);
  msg=mk(L"STATIC",L"",0,20,404,480,40,font,0); btn=mk(L"BUTTON",T("Back to 100%","Voltar para 100%"),WS_TABSTOP,350,448,150,30,font,1);
  for(k=0;k<2;k++){SendMessageW(tb[k],TBM_SETRANGE,0,k?MAKELPARAM(0,100):MAKELPARAM(50,200));SendMessageW(tb[k],TBM_SETTICFREQ,k?25:25,0);SendMessageW(tb[k],TBM_SETPAGESIZE,0,10);SendMessageW(tb[k],TBM_SETPOS,1,v[k]);}
  show(); ShowWindow(win,n); while(GetMessageW(&m,0,0,0)>0)if(!IsDialogMessageW(win,&m)){TranslateMessage(&m);DispatchMessageW(&m);} return 0; }
