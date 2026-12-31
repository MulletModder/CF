// The Nintendo 3DS side of FIZZKEG: GPU, sound, buttons, saving.
#include <3ds.h>
#include <citro3d.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "../src/gfx.h"
#include "../src/sndids.h"
#include "v_shbin.h"
#include "../src/net.h"
#include <malloc.h>
#include <unistd.h>
u32 __stacksize__=256*1024;
#define DTF (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
static C3D_Tex tx[64];static int ntx;static Vtx*vb[8];static int nvb;static int uM,uT,uO;static C3D_Mtx proj,view,pv;static bool two,bottom;static float iod;static int curTex=-1,curFl=-1,curVb=-2;
#define DYN 40000
static Vtx*dyn[2];static int dn,di;
static void fail(const char*w,const char*n){gfxSetDoubleBuffering(GFX_BOTTOM,false);consoleInit(GFX_BOTTOM,NULL);printf("\n\n  Counter Force can't go on.\n\n  %s\n  %s\n\n  Free: %lu KB linear\n\n  Please send a photo of this.\n  Press START to close it.",w,n,(unsigned long)linearSpaceFree()/1024);for(;;){gfxFlushBuffers();gfxScreenSwapBuffers(GFX_BOTTOM,false);gspWaitForVBlank();hidScanInput();if(hidKeysHeld()&KEY_START)svcExitProcess();}}
static FILE*open_(const char*n){char b[80];snprintf(b,80,"romfs:/%s",n);FILE*f=fopen(b,"rb");if(!f)fail("A file of the game is missing",n);setvbuf(f,NULL,_IONBF,0);return f;} // in one go: small pieces take a real console many seconds
void*plat_load(const char*n,int*s){FILE*f=open_(n);fseek(f,0,SEEK_END);*s=ftell(f);rewind(f);void*p=malloc(*s);if(!p)fail("Out of memory at",n);fread(p,1,*s,f);fclose(f);return p;}
static u8 M8[8];static void mort_init(void){for(int x=0;x<8;x++)M8[x]=(x&1)|(x&2)<<1|(x&4)<<2;}
static void fill(C3D_Tex*t,const char*name,int mode){char b[40];int n;snprintf(b,40,"%s.tex",name);u8*d=plat_load(b,&n),*s=d+4;int w=d[0]|d[1]<<8,h=d[2]|d[3]<<8;bool m=mode&&w>=64;
  if(!t->data){bool ok;int fm=mode==1?GPU_RGB565:GPU_RGBA8;if(m)ok=C3D_TexInitMipmap(t,w,h,fm);else ok=C3D_TexInit(t,w,h,fm);if(!ok)fail("No room for the picture",name);}
  for(int l=0;l<=t->maxLevel;l++){int W=w>>l,H=h>>l;u8*o=C3D_TexGetImagePtr(t,t->data,l,NULL);
    for(int y=0;y<H;y++){int by=(y>>3)*(W>>3)*64+M8[y&7]*2;u8*c=s+y*W*4;if(mode==1){u16*q=(u16*)o;for(int x=0;x<W;x++,c+=4)q[by+(x>>3)*64+M8[x&7]]=(c[0]>>3)<<11|(c[1]>>2)<<5|c[2]>>3;}else{u32*q=(u32*)o;for(int x=0;x<W;x++,c+=4)q[by+(x>>3)*64+M8[x&7]]=(u32)c[0]<<24|c[1]<<16|c[2]<<8|c[3];}}
    if(l<t->maxLevel)for(int y=0;y<H/2;y++)for(int x=0;x<W/2;x++){u8*q[4]={s+(y*2*W+x*2)*4,s+(y*2*W+x*2+1)*4,s+((y*2+1)*W+x*2)*4,s+((y*2+1)*W+x*2+1)*4},*e=s+(y*(W/2)+x)*4;int al=q[0][3]+q[1][3]+q[2][3]+q[3][3];u8 r[4];for(int j=0;j<3;j++)r[j]=al?(q[0][j]*q[0][3]+q[1][j]*q[1][3]+q[2][j]*q[2][3]+q[3][j]*q[3][3])/al:q[0][j];r[3]=al/4;memcpy(e,r,4);}}
  free(d);C3D_TexFlush(t);C3D_TexSetFilter(t,GPU_LINEAR,GPU_LINEAR);if(m)C3D_TexSetFilterMipmap(t,GPU_LINEAR);C3D_TexSetWrap(t,GPU_REPEAT,GPU_REPEAT);}
int gfx_tex(const char*name,int mip){if(ntx>=64)fail("Too many pictures at",name);if(!M8[1])mort_init();fill(&tx[ntx],name,mip);return ntx++;}
int gfx_vbuf(const Vtx*v,int n){Vtx*p=linearAlloc(n*sizeof(Vtx));if(!p||nvb>=8)fail("No room for the models","");vb[nvb]=p;memcpy(p,v,n*sizeof(Vtx));GSPGPU_FlushDataCache(p,n*sizeof(Vtx));return nvb++;}
typedef struct{u16*ix;int nb,*b;}Pack;static Pack pk[8]; // triangles that name their corners by number, in blocks of at most 65535 corners
int gfx_vfile(const char*name,void**head){FILE*f=open_(name);int h[5];bool ok=fread(h,4,5,f)==5;if(nvb>=8)fail("Too many models",name);Pack*q=&pk[nvb];int*b=malloc(h[4]*8);void*hd=malloc(h[1]);int si=(h[2]*2+15)&~15,sv=h[3]*sizeof(Vtx);q->ix=linearAlloc(si);Vtx*p=linearAlloc(sv);if(!b||!hd||!q->ix||!p)fail("No room for the models",name);
  ok=ok&&fread(b,8,h[4],f)==(size_t)h[4]&&fread(hd,1,h[1],f)==(size_t)h[1]&&fread(q->ix,1,si,f)==(size_t)si&&fread(p,1,sv,f)==(size_t)sv;fclose(f);if(!ok)fail("A file of the game can't be read",name);q->nb=h[4];q->b=b;*head=hd;GSPGPU_FlushDataCache(q->ix,si);GSPGPU_FlushDataCache(p,sv);vb[nvb]=p;return nvb++;}
float gfx_far=90;
static void conv(C3D_Mtx*o,const M4*a){for(int i=0;i<4;i++){o->r[i].x=a->m[i][0];o->r[i].y=a->m[i][1];o->r[i].z=a->m[i][2];o->r[i].w=a->m[i][3];}}
void gfx_camera(const M4*v,float f){two=false;Mtx_PerspStereoTilt(&proj,f,C3D_AspectRatioTop,.05f,gfx_far,iod*app_depth,.6f,false);conv(&view,v);Mtx_Multiply(&pv,&proj,&view);}
void gfx_2d(void){two=true;Mtx_OrthoTilt(&proj,0,bottom?320:400,240,0,-1,1,true);}
static void state(int t,int fl){if(t!=curTex){C3D_TexBind(0,&tx[t]);curTex=t;}if(fl==curFl)return;curFl=fl;
  C3D_DepthTest(true,(fl&F_NOTEST)?GPU_ALWAYS:GPU_GEQUAL,(fl&F_NOWRITE)?GPU_WRITE_COLOR:GPU_WRITE_ALL);C3D_CullFace((fl&F_CULL)?GPU_CULL_BACK_CCW:GPU_CULL_NONE);
  if(fl&(F_BLEND|F_ADD)){int d=(fl&F_ADD)?GPU_ONE:GPU_ONE_MINUS_SRC_ALPHA;C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,d,GPU_ONE,d);C3D_AlphaTest(true,GPU_GREATER,3);}else{C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);C3D_AlphaTest(false,GPU_ALWAYS,0);}}
static void src(int id,Vtx*p){if(curVb==id)return;curVb=id;C3D_BufInfo*b=C3D_GetBufInfo();BufInfo_Init(b);BufInfo_Add(b,p,sizeof(Vtx),3,0x210);}
static void unis(const float*t,float u,float v){if(t)C3D_FVUnifSet(GPU_VERTEX_SHADER,uT,t[0],t[1],t[2],t[3]);else C3D_FVUnifSet(GPU_VERTEX_SHADER,uT,1,1,1,1);C3D_FVUnifSet(GPU_VERTEX_SHADER,uO,u,v,0,0);}
// broken numbers (endless, or not a number at all) can stop the real graphics chip for good: such a part is left out
static bool okm(const C3D_Mtx*m){u32 q[16];memcpy(q,m->m,64);for(int i=0;i<16;i++)if((q[i]&0x7f800000)>=0x53800000)return false;return true;} // everything below about 1e12
void gfx_draw(int b,int first,int n,int t,const M4*m,const float*tint,float u,float v,int fl){if(n<3)return; // nothing to draw freezes the real graphics chip (an emulator doesn't mind)
  C3D_Mtx M,R;conv(&M,m);Mtx_Multiply(&R,&pv,&M);if(!okm(&R)||t<0||t>=ntx||!tx[t].data)return;state(t,fl);Pack*q=&pk[b];int k=0;if(q->ix){while(k+1<q->nb&&first>=q->b[k*2+2])k++;src(b*16+k,vb[b]+q->b[k*2+1]);}else src(b*16,vb[b]);C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uM,&R);unis(tint,u,v);if(q->ix)C3D_DrawElements(GPU_TRIANGLES,n,C3D_UNSIGNED_SHORT,q->ix+first);else C3D_DrawArrays(GPU_TRIANGLES,first,n);}
void gfx_dyn(const Vtx*v,int n,int t,const float*tint,int fl){if(dn+n>DYN||n<3||t<0||t>=ntx||!tx[t].data||!okm(two?&proj:&pv))return;Vtx*d=dyn[di]+dn;memcpy(d,v,n*sizeof(Vtx));GSPGPU_FlushDataCache(d,n*sizeof(Vtx));state(t,fl);src(200+di,dyn[di]);C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uM,two?&proj:&pv);unis(tint,0,0);C3D_DrawArrays(GPU_TRIANGLES,dn,n);dn+=n;}
// sound
static ndspWaveBuf wb[24];static s16*pcm[S_COUNT];static int pl[S_COUNT];static bool snd;
static void sound_init(void){snd=R_SUCCEEDED(ndspInit());if(!snd)return;ndspSetOutputMode(NDSP_OUTPUT_STEREO);for(int i=0;i<S_COUNT;i++){char b[40];int n;snprintf(b,40,"%s.pcm",SNDN[i]);void*d=plat_load(b,&n);pcm[i]=linearAlloc(n);if(pcm[i]){memcpy(pcm[i],d,n);DSP_FlushDataCache(pcm[i],n);pl[i]=n/2;}free(d);}}
static void chan(int c,int s,float l,float r,float p,bool loop){float m[12]={0};m[0]=l;m[1]=r;ndspChnWaveBufClear(c);ndspChnReset(c);ndspChnSetInterp(c,NDSP_INTERP_LINEAR);ndspChnSetRate(c,22050*p);ndspChnSetFormat(c,NDSP_FORMAT_MONO_PCM16);ndspChnSetMix(c,m);memset(&wb[c],0,sizeof wb[c]);wb[c].data_vaddr=pcm[s];wb[c].nsamples=pl[s];wb[c].looping=loop;ndspChnWaveBufAdd(c,&wb[c]);}
void plat_play(int s,float v,float pan,float p){if(!snd||!pcm[s])return;static int c;for(int k=0;k<18;k++){c=(c+1)%18;if(!ndspChnIsPlaying(c+1))break;}if(v>1)v=1;chan(c+1,s,v*(1-(pan>0?pan:0)),v*(1+(pan<0?pan:0)),p,false);}
void plat_music(bool on){if(!snd||!pcm[S_MUSIC])return;if(!on){ndspChnWaveBufClear(0);return;}if(!ndspChnIsPlaying(0))chan(0,S_MUSIC,.55f,.55f,1,true);}
#define DIR "sdmc:/3ds/Fizzkeg"
void plat_save(const void*d,int n){mkdir("sdmc:/3ds",0777);mkdir(DIR,0777);FILE*f=fopen(DIR"/save.new","wb");if(!f)return;bool ok=fwrite(d,1,n,f)==(size_t)n;ok&=!fclose(f);if(ok){remove(DIR"/save.bin");rename(DIR"/save.new",DIR"/save.bin");}}
bool plat_load_save(void*d,int n){FILE*f=fopen(DIR"/save.bin","rb");if(!f)f=fopen(DIR"/save.new","rb");if(!f)return false;bool ok=fread(d,1,n,f)==(size_t)n;fclose(f);return ok;}
bool plat_name(char*b,int m){static SwkbdState k;char o[40];swkbdInit(&k,SWKBD_TYPE_WESTERN,2,m>10?10:m);swkbdSetInitialText(&k,b);swkbdSetHintText(&k,"Name");swkbdSetValidation(&k,SWKBD_NOTEMPTY_NOTBLANK,0,0);if(swkbdInputText(&k,o,sizeof o)!=SWKBD_BUTTON_CONFIRM)return false;int j=0;for(int i=0;o[i]&&j<m-1;i++)if(o[i]>=32&&o[i]<127)b[j++]=o[i];b[j]=0;if(!j)strcpy(b,"Player");return true;}
bool plat_ask(char*b,int m,const char*hint){static SwkbdState k;char o[512];swkbdInit(&k,SWKBD_TYPE_WESTERN,2,m);swkbdSetInitialText(&k,b);swkbdSetHintText(&k,hint);swkbdSetValidation(&k,SWKBD_NOTEMPTY_NOTBLANK,0,0);if(swkbdInputText(&k,o,m+1<512?m+1:512)!=SWKBD_BUTTON_CONFIRM)return false;int j=0;for(int i=0;o[i]&&j<m;i++)if(o[i]>=32&&o[i]<127)b[j++]=o[i];b[j]=0;return j>0;}
// network
const char*plat_netfile(void){return DIR"/net.txt";}
bool plat_net(bool on){static u32*mem;static bool up;if(!on){if(up)socExit();up=false;return true;}if(up)return true;u32 w=0;if(R_SUCCEEDED(acInit())){if(R_FAILED(ACU_GetWifiStatus(&w)))w=0;acExit();}if(!w)return false;if(!mem)mem=memalign(0x1000,0x80000);if(!mem)return false;up=R_SUCCEEDED(socInit(mem,0x80000));return up;}
uint32_t plat_ip(void){return gethostid();}
void net_sha(const uint8_t*m,int n,uint8_t o[32]);
void plat_random(uint8_t*b,int n){static u8 pool[32];static u32 c;while(n>0){struct{u8 p[32];u64 t,o;u32 c;touchPosition tp;angularRate g;accelVector a;}s;memset(&s,0,sizeof s);memcpy(s.p,pool,32);s.t=svcGetSystemTick();s.o=osGetTime();s.c=c++;hidTouchRead(&s.tp);hidGyroRead(&s.g);hidAccelRead(&s.a);u8 h[33];net_sha((u8*)&s,sizeof s,h);memcpy(pool,h,32);h[32]=1;u8 o[32];net_sha(h,33,o);int k=n<32?n:32;memcpy(b,o,k);b+=k;n-=k;}}
static bool isnew;bool plat_new3ds(void){return isnew;}
int main(void){
  APT_CheckNew3DS(&isnew);osSetSpeedupEnable(true);gfxInitDefault();gfxSet3D(true);romfsInit();C3D_Init(C3D_DEFAULT_CMDBUF_SIZE*3);irrstInit();
  C3D_RenderTarget*L=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8),*R=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8),*B=C3D_RenderTargetCreate(240,320,GPU_RB_RGBA8,GPU_RB_DEPTH16);
  C3D_RenderTargetSetOutput(L,GFX_TOP,GFX_LEFT,DTF);C3D_RenderTargetSetOutput(R,GFX_TOP,GFX_RIGHT,DTF);C3D_RenderTargetSetOutput(B,GFX_BOTTOM,GFX_LEFT,DTF);
  DVLB_s*dv=DVLB_ParseFile((u32*)v_shbin,v_shbin_size);shaderProgram_s pr;shaderProgramInit(&pr);shaderProgramSetVsh(&pr,&dv->DVLE[0]);C3D_BindProgram(&pr);uM=shaderInstanceGetUniformLocation(pr.vertexShader,"mvp");uT=shaderInstanceGetUniformLocation(pr.vertexShader,"tint");uO=shaderInstanceGetUniformLocation(pr.vertexShader,"uvo");
  C3D_AttrInfo*a=C3D_GetAttrInfo();AttrInfo_Init(a);AttrInfo_AddLoader(a,0,GPU_FLOAT,3);AttrInfo_AddLoader(a,1,GPU_FLOAT,2);AttrInfo_AddLoader(a,2,GPU_UNSIGNED_BYTE,4);
  C3D_TexEnv*e=C3D_GetTexEnv(0);C3D_TexEnvInit(e);C3D_TexEnvSrc(e,C3D_Both,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);C3D_TexEnvFunc(e,C3D_Both,GPU_MODULATE);
  for(int i=0;i<2;i++)dyn[i]=linearAlloc(DYN*sizeof(Vtx));sound_init();HIDUSER_EnableGyroscope();app_init();
  u64 last=svcGetSystemTick();
  while(aptMainLoop()){hidScanInput();irrstScanInput();u64 now=svcGetSystemTick();float dt=(now-last)/(float)SYSCLOCK_ARM11;last=now;if(dt>.05f)dt=.05f;if(dt<.004f)dt=.004f;
    Pad p;memset(&p,0,sizeof p);p.held=hidKeysHeld();p.down=hidKeysDown();circlePosition c;hidCircleRead(&c);
    #define AX(v,d,m) (abs(v)<(d)?0.f:((v)>0?(float)((v)-(d)):(float)((v)+(d)))/((m)-(d)))
    p.cx=AX(c.dx,18,150);p.cy=AX(c.dy,18,150);if(isnew){irrstCstickRead(&c);p.sx=AX(c.dx,12,130);p.sy=AX(c.dy,12,130);}
    float*ax[4]={&p.cx,&p.cy,&p.sx,&p.sy};for(int i=0;i<4;i++){if(*ax[i]>1)*ax[i]=1;if(*ax[i]<-1)*ax[i]=-1;}
    angularRate g;hidGyroRead(&g);float gs=dt/14.375f*3.14159f/180;p.gx=abs(g.z)<18?0:g.z*gs;p.gy=abs(g.x)<18?0:g.x*gs;
    touchPosition t;hidTouchRead(&t);p.touch=p.held&KEY_TOUCH;p.touchDown=p.down&KEY_TOUCH;p.tx=t.px;p.ty=t.py;
    if(!app_update(&p,dt))break;
    float sl=osGet3DSliderState();C3D_FrameBegin(C3D_FRAME_SYNCDRAW);di^=1;dn=0;curTex=curFl=-1;curVb=-2;
    C3D_RenderTargetClear(L,C3D_CLEAR_ALL,0x6CA8D0FF,0);C3D_FrameDrawOn(L);bottom=false;iod=-sl*.018f;app_top(-1);
    if(sl>0){C3D_RenderTargetClear(R,C3D_CLEAR_ALL,0x6CA8D0FF,0);C3D_FrameDrawOn(R);iod=sl*.018f;app_top(1);}
    C3D_RenderTargetClear(B,C3D_CLEAR_ALL,0x1A222EFF,0);C3D_FrameDrawOn(B);bottom=true;app_bottom();C3D_FrameEnd(0);}
  net_close(0);plat_net(false);if(snd)ndspExit();C3D_Fini();irrstExit();romfsExit();gfxExit();return 0;}
