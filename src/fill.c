/* Fills the parts of a wide screen that the game leaves empty, on the GPU:
   - in levels, scenery beyond the end of the level is a mirror of the last visible part;
   - videos are shown whole: the middle keeps its size and the edges widen smoothly;
   - full-screen pictures in menus are enlarged to cover the whole screen;
     menus without such a picture have only their outer edges widened.
   Wraps a few FNA3D calls; everything else is forwarded untouched. */
#define COBJMACROS
#define INITGUID
#include "uw.h"
#include <d3d10.h>
#include <d3d11_1.h>
#include <d3dcompiler.h>
#include <math.h>
#include <stdlib.h>
typedef struct{int w,h,fmt,msaa;void*win;unsigned char full;int depth,interval,orient,usage;}PP; typedef struct{float x,y,z,w;}V4;
static HMODULE orig(void){static HMODULE m; if(!m)m=GetModuleHandleA("FNA3D_orig.dll"); if(!m)m=LoadLibraryA("FNA3D_orig.dll"); return m;}
#define FN(n) ({if(!n##_o)n##_o=(void*)GetProcAddress(orig(),#n);n##_o;})
#define X __declspec(dllexport)

static const char HLSL[]=
"cbuffer C:register(b0){float W,H,x0,x1;float gl,gr;float mode,pad;float4 cc;}\n" /* mode 0 level, 1 menu, 2 video */
"Texture2D T:register(t0);Texture2D B:register(t1);SamplerState S:register(s0);\n"
"float4 vs(uint i:SV_VertexID):SV_Position{return float4(i==1?3:-1,i==2?-3:1,0,1);}\n"
/* per column: r = share of rows never drawn (alpha 0), g = 1 if the column is one flat colour */
"float4 cov(float4 p:SV_Position):SV_Target{int x=(int)p.x;float v=0,k=0;float3 a=1,b=0;\n"
" [loop]for(int i=0;i<64;i++){float4 c=T.Load(int3(x,(int)((i+.5)*H/64),0));v+=c.a<.5?1:0;float3 e=abs(c.rgb-cc.rgb);k+=max(e.r,max(e.g,e.b))<.006?1:0;a=min(a,c.rgb);b=max(b,c.rgb);}\n"
" float3 d=b-a;return float4(v/64,max(d.r,max(d.g,d.b))<.012?1:0,k/64,1);}\n"
/* pixel 0 / 1 = left / right limit of the picture */
"float4 bnd(float4 p:SV_Position):SV_Target{bool R=p.x>1,Q=p.x>2;int w=(int)W;\n" /* pixel 2: 1 if alpha tells what was drawn */
" if(mode>1.5)return R?x1:x0;\n"
" if(mode>.5){int n=(int)x0;[loop]for(int i=0;i<n;i++){int x=R?w-1-i:i;if(B.Load(int3(x,0,0)).g<.5)return R?w-i:i;}if(B.Load(int3((int)(R?x1-3:x0+3),0,0)).g>.5)return R?W:0;return R?x1:x0;}\n"
" float t=0,k=0;[loop]for(float u=W*.5-H*.5;u<W*.5+H*.5;u+=8){t+=B.Load(int3((int)u,0,0)).r;k++;}\n"
" bool ok=t/max(k,1)<.01;if(Q)return ok?1:0;float g=R?W:0;\n"
" if(ok){int s=(int)(W*.5),run=0,n=w/2-1;float e=R?W:0;\n"
"  [loop]for(int i=0;i<n;i++){int x=R?s+i:s-i;float4 c=B.Load(int3(x,0,0));if(c.r>.04||(c.b>.12&&(R?x>gr:x<gl))){run++;if(run>=3){e=R?x-3:x+4;break;}}else run=0;}\n"
"  g=e;}else g=R?min(gr,W):max(gl,0);\n"
" if(R?g<W:g>0)g+=R?-2:2;return g;}\n"
"float fold(float x,float l,float r){float q=r-l,t=fmod(abs(x-l),2*q);if(t>q)t=2*q-t;return l+clamp(t,.5,q-.5);}\n"
/* level: sharp scenery placed behind whatever was really drawn, pixel by pixel */
"float4 level(float4 p,float l,float r,bool R){float d=R?p.x-r:l-p.x;float x=fold(R?r-d*.8:l+d*.8,l,r);\n"
" float3 m=T.SampleLevel(S,float2(x/W,p.y/H),0).rgb*lerp(1,.72,saturate(d/H*1.2));\n"
" if(B.Load(int3(2,0,0)).r<.5)return float4(m,1);\n"
" float4 c=T.Load(int3((int)p.x,(int)p.y,0));float3 e=abs(c.rgb-cc.rgb);if(max(e.r,max(e.g,e.b))<.006&&(R?p.x>gr:p.x<gl))c.a=0;\n"
" return float4(saturate(c.rgb-cc.rgb*(1-c.a))+m*(1-c.a),1);}\n"
/* menus and videos that still end at the 16:9 edge: the outer part of the picture is widened smoothly
   (sharp, nothing repeated, middle untouched); only very wide screens need a dark remainder */
"float4 fill(float4 p:SV_Position):SV_Target{float l=B.Load(int3(0,0,0)).r,r=B.Load(int3(1,0,0)).r;\n"
" if(mode<.5){if((p.x>=l&&p.x<r)||r-l<W*.12)discard;return level(p,l,r,p.x>=r);}\n"
" bool R=p.x>W*.5;float e=R?W-p.x:p.x,b=R?W-r:l;if(b<1.5)discard;\n"
" float m=(mode>1.5?.5:.35)*H*16/9,ex=min(b,.55*m),D=m+ex,st=b-ex,dark=1;if(e<st){dark=lerp(1,.25,saturate((st-e)/H*1.5));e=min(2*st-e,b+m);}\n"
" float q=b+m-e;if(q<0)discard;q=q-ex*(q/D)*(q/D);float x=max(b+m-q,b+2.5);\n"
" return float4(T.SampleLevel(S,float2((R?W-x:x)/W,p.y/H),0).rgb*dark,1);}\n";
static ID3D11Device*dev; static ID3D11Device1*dev1; static ID3D11DeviceContext*ctx; static ID3D11DeviceContext1*ctx1;
static ID3DDeviceContextState*mine; static ID3D10Multithread*mt;
static ID3D11VertexShader*vs; static ID3D11PixelShader*pcov,*pbnd,*pfill; static ID3D11Buffer*cb; static ID3D11SamplerState*smp;
static ID3D11Texture2D*tcopy,*tcov,*tbnd; static ID3D11ShaderResourceView*scopy,*scov,*sbnd; static ID3D11RenderTargetView*rcov,*rbnd;
static float clr[3]; static UINT cw,ch; static DXGI_FORMAT cf; static int state; /* 0 not tried, 1 ready, -1 unavailable */
#define REL(p) do{if(p){IUnknown_Release((IUnknown*)p);p=0;}}while(0)
static void drop_tex(void){REL(scopy);REL(scov);REL(sbnd);REL(rcov);REL(rbnd);REL(tcopy);REL(tcov);REL(tbnd);cw=ch=0;}
static void drop_all(void){drop_tex();REL(vs);REL(pcov);REL(pbnd);REL(pfill);REL(cb);REL(smp);REL(mine);REL(mt);REL(ctx1);REL(dev1);dev=0;ctx=0;state=0;}

typedef HRESULT(WINAPI*COMP)(LPCVOID,SIZE_T,LPCSTR,const void*,void*,LPCSTR,LPCSTR,UINT,UINT,ID3DBlob**,ID3DBlob**);
static ID3DBlob*comp(COMP f,const char*e,const char*t){ID3DBlob*b=0,*er=0;
  if(FAILED(f(HLSL,sizeof HLSL-1,0,0,0,e,t,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&b,&er))){uw_log("fill: shader error ");if(er)uw_log(ID3D10Blob_GetBufferPointer(er));b=0;}
  REL(er);return b;}
static int init(void*fdev){
  static void(*FNA3D_GetSysRendererEXT_o)(void*,void*); struct{UINT ver;int type;union{struct{void*d,*c;}v;char f[256];}u;}R; memset(&R,0,sizeof R);
  state=-1; if(!FN(FNA3D_GetSysRendererEXT))return 0; FNA3D_GetSysRendererEXT_o(fdev,&R);
  if(R.type!=2||!R.u.v.d||!R.u.v.c){uw_log("fill: renderer is not D3D11, sides are left empty\r\n");return 0;}
  dev=R.u.v.d;ctx=R.u.v.c;
  if(FAILED(ID3D11Device_QueryInterface(dev,&IID_ID3D11Device1,(void**)&dev1))||FAILED(ID3D11DeviceContext_QueryInterface(ctx,&IID_ID3D11DeviceContext1,(void**)&ctx1))){uw_log("fill: D3D11.1 missing\r\n");return 0;}
  D3D_FEATURE_LEVEL fl=ID3D11Device_GetFeatureLevel(dev),got;
  if(FAILED(ID3D11Device1_CreateDeviceContextState(dev1,0,&fl,1,D3D11_SDK_VERSION,&IID_ID3D11Device1,&got,&mine))){uw_log("fill: no context state\r\n");return 0;}
  if(SUCCEEDED(ID3D11DeviceContext_QueryInterface(ctx,&IID_ID3D10Multithread,(void**)&mt)))ID3D10Multithread_SetMultithreadProtected(mt,TRUE);
  HMODULE m=LoadLibraryExA("d3dcompiler_47.dll",0,LOAD_LIBRARY_SEARCH_SYSTEM32); if(!m)m=LoadLibraryA("d3dcompiler_47.dll"); COMP f=m?(COMP)GetProcAddress(m,"D3DCompile"):0;
  if(!f){uw_log("fill: d3dcompiler_47.dll missing\r\n");return 0;}
  ID3DBlob*b; 
  if(!(b=comp(f,"vs","vs_4_0")))return 0; ID3D11Device_CreateVertexShader(dev,ID3D10Blob_GetBufferPointer(b),ID3D10Blob_GetBufferSize(b),0,&vs);REL(b);
#define PS(n,v) if(!(b=comp(f,n,"ps_4_0")))return 0; ID3D11Device_CreatePixelShader(dev,ID3D10Blob_GetBufferPointer(b),ID3D10Blob_GetBufferSize(b),0,&v);REL(b)
  PS("cov",pcov);PS("bnd",pbnd);PS("fill",pfill);
  D3D11_BUFFER_DESC bd={48,D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER,0,0,0}; ID3D11Device_CreateBuffer(dev,&bd,0,&cb);
  D3D11_SAMPLER_DESC sd={0}; sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sd.MaxLOD=D3D11_FLOAT32_MAX;sd.ComparisonFunc=D3D11_COMPARISON_NEVER;
  ID3D11Device_CreateSamplerState(dev,&sd,&smp);
  if(!vs||!pcov||!pbnd||!pfill||!cb||!smp){uw_log("fill: setup failed\r\n");return 0;}
  state=1;{char q[96];wsprintfA(q,"OK: side fill ready, screen %dx%d\r\n",scrW,scrH);uw_log(q);}return 1;
}
static int tex(UINT w,UINT h,DXGI_FORMAT f,int mips,ID3D11Texture2D**t,ID3D11ShaderResourceView**s,ID3D11RenderTargetView**r){
  D3D11_TEXTURE2D_DESC d={w,h,mips?0:1,1,f,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET,0,mips?D3D11_RESOURCE_MISC_GENERATE_MIPS:0};
  return SUCCEEDED(ID3D11Device_CreateTexture2D(dev,&d,0,t))&&SUCCEEDED(ID3D11Device_CreateShaderResourceView(dev,(ID3D11Resource*)*t,0,s))&&(!r||SUCCEEDED(ID3D11Device_CreateRenderTargetView(dev,(ID3D11Resource*)*t,0,r)));
}
static void pass(ID3D11RenderTargetView*rt,float w,float h,ID3D11PixelShader*ps,ID3D11ShaderResourceView*a,ID3D11ShaderResourceView*b){
  ID3D11ShaderResourceView*z[2]={0,0},*s[2]={a,b}; D3D11_VIEWPORT v={0,0,w,h,0,1};
  ID3D11DeviceContext_PSSetShaderResources(ctx,0,2,z); ID3D11DeviceContext_OMSetRenderTargets(ctx,1,&rt,0);
  ID3D11DeviceContext_PSSetShaderResources(ctx,0,2,s); ID3D11DeviceContext_RSSetViewports(ctx,1,&v);
  ID3D11DeviceContext_PSSetShader(ctx,ps,0,0); ID3D11DeviceContext_Draw(ctx,3,0);
}
static int run(void*fdev,int mode){
  int ok=0; const char*was=uw_step; if(!uw_wide()||state<0||uw_level>1)return 0; if(!state&&!init(fdev))return 0;
  uw_step=mode==2?"filling the sides of a video":mode?"filling the sides of a menu":"filling the sides of a level"; if(mt)ID3D10Multithread_Enter(mt);
  ID3D11RenderTargetView*rt=0; ID3D11Resource*res=0; ID3D11Texture2D*t=0; D3D11_TEXTURE2D_DESC d;
  ID3D11DeviceContext_OMGetRenderTargets(ctx,1,&rt,0); if(!rt)goto end;
  ID3D11RenderTargetView_GetResource(rt,&res); if(FAILED(ID3D11Resource_QueryInterface(res,&IID_ID3D11Texture2D,(void**)&t)))goto end;
  ID3D11Texture2D_GetDesc(t,&d);
  if((int)d.Width!=scrW||(int)d.Height!=scrH||d.SampleDesc.Count!=1){static int once; if(!once){char b[128];once=1;wsprintfA(b,"fill: target %ux%u x%u, window %dx%d (mode %d), skipped\r\n",d.Width,d.Height,d.SampleDesc.Count,scrW,scrH,mode);uw_log(b);}goto end;}
  if(cw!=d.Width||ch!=d.Height||cf!=d.Format){ drop_tex();
    if(!tex(d.Width,d.Height,d.Format,0,&tcopy,&scopy,0)||!tex(d.Width,1,DXGI_FORMAT_R8G8B8A8_UNORM,0,&tcov,&scov,&rcov)||!tex(3,1,DXGI_FORMAT_R32_FLOAT,0,&tbnd,&sbnd,&rbnd)){uw_log("fill: textures failed\r\n");drop_tex();state=-1;goto end;}
    cw=d.Width;ch=d.Height;cf=d.Format; }
  { float w16=scrH*16.f/9,c[12]={scrW,scrH,(scrW-w16)/2,(scrW+w16)/2,f_gl,f_gr,mode,0,clr[0],clr[1],clr[2],1}; ID3DDeviceContextState*old=0; UINT q=0; (void)q;
    ID3D11DeviceContext_CopySubresourceRegion(ctx,(ID3D11Resource*)tcopy,0,0,0,0,(ID3D11Resource*)t,0,0);
    ID3D11DeviceContext_UpdateSubresource(ctx,(ID3D11Resource*)cb,0,0,c,0,0);
    ID3D11DeviceContext1_SwapDeviceContextState(ctx1,mine,&old);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx,D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ID3D11DeviceContext_VSSetShader(ctx,vs,0,0);
    ID3D11DeviceContext_PSSetConstantBuffers(ctx,0,1,&cb); ID3D11DeviceContext_PSSetSamplers(ctx,0,1,&smp);
    pass(rcov,scrW,1,pcov,scopy,0); pass(rbnd,3,1,pbnd,scopy,scov); pass(rt,scrW,scrH,pfill,scopy,sbnd);
    ID3D11RenderTargetView*zr=0; ID3D11ShaderResourceView*zs[2]={0,0}; ID3D11DeviceContext_OMSetRenderTargets(ctx,1,&zr,0); ID3D11DeviceContext_PSSetShaderResources(ctx,0,2,zs);
    ID3D11DeviceContext1_SwapDeviceContextState(ctx1,old,0); REL(old); ok=1; }
end: REL(t);REL(res);REL(rt); if(mt)ID3D10Multithread_Leave(mt); uw_step=was;
  return ok;
}
static int filled;
/* f_bg: background complete, characters are drawn on top of the fill. f_cut: scene complete (used if f_bg did not happen) */
static void cut(void*d){ if(f_bg){f_bg=0;filled=1;run(d,0);} if(f_cut){f_cut=0;f_world=f_hud=1;f_scene=0;if(!filled)run(d,0);filled=0;} }

/* ---- wrapped FNA3D functions ---- */
static void*s_win; static int s_int,s_n;
static void pres(PP*p){if(p){scrW=p->w;scrH=p->h;s_win=p->win;s_int=p->interval;s_n=0;}}
X void*FNA3D_CreateDevice(PP*p,unsigned char dbg){static void*(*FNA3D_CreateDevice_o)(PP*,unsigned char);uw_quit=0;drop_all();pres(p);return FN(FNA3D_CreateDevice)(p,dbg);}
X void FNA3D_DestroyDevice(void*d){static void(*FNA3D_DestroyDevice_o)(void*);uw_quit=1;drop_all();FN(FNA3D_DestroyDevice)(d);}
X void FNA3D_ResetBackbuffer(void*d,PP*p){static void(*FNA3D_ResetBackbuffer_o)(void*,PP*);pres(p);drop_tex();FN(FNA3D_ResetBackbuffer)(d,p);}
X void FNA3D_Clear(void*d,int o,V4*c,float z,int s){static void(*FNA3D_Clear_o)(void*,int,V4*,float,int);V4 k; cut(d);
  if(f_clear){f_clear=0;if(c&&uw_wide()){k=*c;clr[0]=k.x;clr[1]=k.y;clr[2]=k.z;k.w=0;c=&k;}} FN(FNA3D_Clear)(d,o,c,z,s);}
X void FNA3D_SetRenderTargets(void*d,void*t,int n,void*ds,int f,unsigned char p){static void(*FNA3D_SetRenderTargets_o)(void*,void*,int,void*,int,unsigned char);cut(d);FN(FNA3D_SetRenderTargets)(d,t,n,ds,f,p);}
X void FNA3D_DrawIndexedPrimitives(void*d,int a,int b,int c,int e,int f,int g,void*i,int h){static void(*FNA3D_DrawIndexedPrimitives_o)(void*,int,int,int,int,int,int,void*,int);cut(d);FN(FNA3D_DrawIndexedPrimitives)(d,a,b,c,e,f,g,i,h);
  if(f_video==1&&run(d,2))f_video=2;} /* the video frame was just drawn; subtitles and fades come later and are not touched */
typedef struct{float x,y,z;unsigned c;float u,v;}Vt;
/* Pictures, fades and dimming that cover the 16:9 area: enlarge them around the centre until they
   cover the whole screen, without distortion. Everything else (texts, buttons) keeps its size and place. */
static void widen(Vt*q,int n){ float w16=scrH*16.f/9,l=(scrW-w16)/2,r=l+w16,cx=scrW*.5f,cy=scrH*.5f,z=scrW/w16; int i,k;
  for(i=0;i<n;i++,q+=4){ float a=q[0].x,b=a,t=q[0].y,m=t;
    for(k=1;k<4;k++){a=fminf(a,q[k].x);b=fmaxf(b,q[k].x);t=fminf(t,q[k].y);m=fmaxf(m,q[k].y);}
    if(!(a<=l+w16*.02f&&b>=r-w16*.02f&&t<=scrH*.02f&&m>=scrH*.98f))continue;
    if((a<=0&&b>=scrW)||b-a>w16*2)continue;
    for(k=0;k<4;k++){q[k].x=cx+(q[k].x-cx)*z;q[k].y=cy+(q[k].y-cy)*z;} } }
typedef struct{int x,y,w,h;}IR;
X void FNA3D_SetScissorRect(void*d,IR*s){static void(*FNA3D_SetScissorRect_o)(void*,IR*); IR k; cut(d);
  if(s&&uw_wide()&&(f_hud||!f_scene)){int w16=scrH*16/9,l=(scrW-w16)/2; if(abs(s->x-l)<=2&&abs(s->w-w16)<=3&&s->h>=scrH-3){k.x=k.y=0;k.w=scrW;k.h=scrH;s=&k;}}
  FN(FNA3D_SetScissorRect)(d,s);}
X void FNA3D_SetVertexBufferData(void*d,void*b,int off,void*p,int n,int es,int st,int opt){static void(*FNA3D_SetVertexBufferData_o)(void*,void*,int,void*,int,int,int,int);
  static char tmp[96*2048]; int sz=n*es; cut(d);
  if((f_hud||!f_scene)&&f_video!=1&&p&&uw_wide()&&(es==96||(es==24&&n%4==0))&&(st==96||st==24)&&sz>0&&sz<=(int)sizeof tmp){memcpy(tmp,p,sz);widen((Vt*)tmp,sz/96);p=tmp;}
  FN(FNA3D_SetVertexBufferData)(d,b,off,p,n,es,st,opt);}
X void FNA3D_SwapBuffers(void*d,void*a,void*b,void*w){static void(*FNA3D_SwapBuffers_o)(void*,void*,void*,void*);
  f_cut=f_bg=filled=0; if(f_video==1)run(d,2); else if(!f_video&&!f_world)run(d,1);
  f_clear=f_world=f_hud=f_video=f_scene=0;
  hud_read(); if(s_n++%60==2)fps_refresh(w?w:s_win); fps_wait(s_int==3); FN(FNA3D_SwapBuffers)(d,a,b,w); fps_shown();}
#ifdef UW_TEST
X void uwt_flags(int cut,int world,int hud,int video,float gl,float gr){f_cut=cut;f_world=world;f_hud=hud;f_video=video;f_gl=gl;f_gr=gr;}
X void uwt_run(void*d,int m){run(d,m);}
X void uwt_widen(Vt*q){f_video=0;widen(q,1);}
#endif
