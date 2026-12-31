// PC test build: a small software renderer behind gfx.h, plus scripted input. Writes PPM pictures.
#include "../src/gfx.h"
#include "../src/game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct{int w,h;uint8_t*p;}Tex;static Tex tx[64];static int ntx;static const Vtx*vb[8];static int nvb;
static int W=400,Hh=240;static int SC=1;static uint8_t fb[1600*960*4];static float zb[1600*960];static M4 V;static float FY=1;static int is2d;long tris,draws,sounds;
void*plat_load(const char*n,int*s){char b[99];snprintf(b,99,"romfs/%s",n);FILE*f=fopen(b,"rb");if(!f){printf("missing %s\n",b);exit(1);}fseek(f,0,2);*s=ftell(f);rewind(f);void*p=malloc(*s);if(fread(p,1,*s,f)!=(size_t)*s)exit(1);fclose(f);return p;}
int gfx_tex(const char*n,int m){char b[64];snprintf(b,64,"%s.tex",n);int s;uint8_t*d=plat_load(b,&s);tx[ntx]=(Tex){d[0]|d[1]<<8,d[2]|d[3]<<8,d+4};return ntx++;}
int gfx_vbuf(const Vtx*v,int n){vb[nvb]=v;return nvb++;}
int gfx_vfile(const char*name,void**head){int s;uint8_t*d=plat_load(name,&s);int*h=(int*)d;if(memcmp(d,"PAK2",4)){puts("not packed");exit(1);}int*b=h+5;uint8_t*hd=d+20+h[4]*8;*head=hd;uint16_t*ix=(uint16_t*)(hd+h[1]);Vtx*c=(Vtx*)((uint8_t*)ix+((h[2]*2+15)&~15)),*o=malloc(h[2]*sizeof(Vtx));for(int i=0,k=0;i<h[2];i++){while(k+1<h[4]&&i>=b[k*2+2])k++;o[i]=c[b[k*2+1]+ix[i]];}return gfx_vbuf(o,h[2]);}
void gfx_camera(const M4*v,float f){V=*v;FY=f;is2d=0;}
void gfx_2d(void){is2d=1;}
typedef struct{float x,y,z,w,u,v,c[4];}CV;
static void ras(CV*a,CV*b,CV*c,int t,int fl){CV*q[3]={a,b,c};float X[3],Y[3],I[3];for(int i=0;i<3;i++){float w=is2d?1:q[i]->w;I[i]=1/w;X[i]=is2d?q[i]->x:(q[i]->x/w*.5f+.5f)*W;Y[i]=is2d?q[i]->y:(.5f-q[i]->y/w*.5f)*Hh;}
  float A=(X[1]-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(Y[1]-Y[0]);if(fabsf(A)<1e-6f)return;if((fl&F_CULL)&&A>0)return;tris++;
  int x0=fmaxf(0,floorf(fminf(X[0],fminf(X[1],X[2])))),x1=fminf(W-1,ceilf(fmaxf(X[0],fmaxf(X[1],X[2])))),y0=fmaxf(0,floorf(fminf(Y[0],fminf(Y[1],Y[2])))),y1=fminf(Hh-1,ceilf(fmaxf(Y[0],fmaxf(Y[1],Y[2]))));Tex*T=&tx[t];
  for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float px=x+.5f,py=y+.5f;float w0=((X[1]-px)*(Y[2]-py)-(X[2]-px)*(Y[1]-py))/A,w1=((X[2]-px)*(Y[0]-py)-(X[0]-px)*(Y[2]-py))/A,w2=1-w0-w1;if(w0<-1e-4f||w1<-1e-4f||w2<-1e-4f)continue;
    float iw=w0*I[0]+w1*I[1]+w2*I[2];int k=y*W+x;if(!(fl&F_NOTEST)&&iw<zb[k])continue;float b0=w0*I[0]/iw,b1=w1*I[1]/iw,b2=w2*I[2]/iw;float u=b0*a->u+b1*b->u+b2*c->u,v=b0*a->v+b1*b->v+b2*c->v;
    int tu=((int)floorf(u*T->w)%T->w+T->w)%T->w,tv=((int)floorf(v*T->h)%T->h+T->h)%T->h;uint8_t*s=T->p+(tv*T->w+tu)*4;float o[4];for(int j=0;j<4;j++)o[j]=clampf(b0*a->c[j]+b1*b->c[j]+b2*c->c[j],0,1)*s[j];
    if(!(fl&F_BLEND)&&0)continue;float al=(fl&F_BLEND)?o[3]/255:1;if(al<.01f)continue;uint8_t*d=fb+k*4;for(int j=0;j<3;j++)d[j]=fminf(255,d[j]*(fl&F_ADD?1:1-al)+fminf(o[j],255)*al);if(!(fl&F_NOWRITE))zb[k]=iw;}}
static CV lerpc(CV a,CV b,float t){CV r;float*x=(float*)&a,*y=(float*)&b,*z=(float*)&r;for(int i=0;i<10;i++)z[i]=x[i]+(y[i]-x[i])*t;return r;}
static void drawv(const Vtx*v,int n,int t,const M4*M,const float*tint,float du,float dv,int fl){draws++;M4 mv;if(!is2d)for(int i=0;i<4;i++)for(int j=0;j<4;j++){float s=0;for(int k=0;k<4;k++)s+=V.m[i][k]*(M?M->m[k][j]:(k==j));mv.m[i][j]=s;}
  float f=1/tanf(FY/2),as=400/240.f;for(int i=0;i+2<n;i+=3){CV c[4];for(int k=0;k<3;k++){const Vtx*p=v+i+k;CV*q=&c[k];if(is2d){q->x=p->x*SC;q->y=p->y*SC;q->w=1;}else{float e[3];for(int r=0;r<3;r++)e[r]=mv.m[r][0]*p->x+mv.m[r][1]*p->y+mv.m[r][2]*p->z+mv.m[r][3];q->x=e[0]*f/as;q->y=e[1]*f;q->w=-e[2];}q->z=0;q->u=p->u+du;q->v=p->v+dv;const uint8_t*cc=&p->r;for(int j=0;j<4;j++)q->c[j]=cc[j]/255.f*(tint?tint[j]:1);}
    if(is2d){ras(&c[0],&c[1],&c[2],t,fl&~F_CULL);continue;}CV o[4];int no=0;for(int k=0;k<3;k++){CV a=c[k],b=c[(k+1)%3];float N=.05f;if(a.w>=N)o[no++]=a;if((a.w>=N)!=(b.w>=N))o[no++]=lerpc(a,b,(N-a.w)/(b.w-a.w));}if(no>=3)ras(&o[0],&o[1],&o[2],t,fl);if(no==4)ras(&o[0],&o[2],&o[3],t,fl);}}
void gfx_draw(int b,int f,int n,int t,const M4*m,const float*c,float du,float dv,int fl){drawv(vb[b]+f,n,t,m,c,du,dv,fl);}
void gfx_dyn(const Vtx*v,int n,int t,const float*c,int fl){drawv(v,n,t,0,c,0,0,fl);}
void plat_play(int s,float v,float p,float k){if(!(v>=0&&v<3&&fabsf(p)<=1&&k>.1f&&k<4))printf("odd sound %d %f %f %f\n",s,v,p,k);sounds++;}
void plat_music(bool o){}void plat_save(const void*d,int n){FILE*f=getenv("SAVE")?fopen(getenv("SAVE"),"wb"):0;if(f){fwrite(d,1,n,f);fclose(f);}}bool plat_load_save(void*d,int n){FILE*f=getenv("SAVE")?fopen(getenv("SAVE"),"rb"):0;if(!f)return false;bool ok=fread(d,1,n,f)==(size_t)n;fclose(f);return ok;}bool plat_name(char*b,int m){return true;}
float gfx_far=90;extern int hostmode;int hostmode;bool plat_new3ds(void){return !hostmode;}
static void clr(int w){W=w;for(int i=0;i<400*240;i++){zb[i]=0;fb[i*4]=fb[i*4+1]=fb[i*4+2]=0;}}
static void shot(const char*n){static uint8_t o[400*480*3];memset(o,30,sizeof o);clr(400);tris=draws=0;app_top(0);long t=tris,d=draws;for(int i=0;i<400*240;i++)memcpy(o+i*3,fb+i*4,3);clr(320);app_bottom();for(int y=0;y<240;y++)for(int x=0;x<320;x++)memcpy(o+((y+240)*400+x+40)*3,fb+(y*320+x)*4,3);
  char b[99];snprintf(b,99,"build/%s.ppm",n);FILE*f=fopen(b,"wb");fprintf(f,"P6 400 480 255\n");fwrite(o,1,sizeof o,f);fclose(f);printf("%s: %ld tris drawn, %ld draw calls\n",n,t,d);}
static void big(const char*n){SC=4;Hh=960;W=1600;memset(zb,0,sizeof zb);memset(fb,0,sizeof fb);app_top(0);char b[99];snprintf(b,99,"build/%s.ppm",n);FILE*f=fopen(b,"wb");fprintf(f,"P6 1600 960 255\n");for(int i=0;i<1600*960;i++)fwrite(fb+i*4,1,3,f);fclose(f);SC=1;Hh=240;W=400;}
#include <unistd.h>
#include <time.h>
#include "../src/net.h"
#include <ifaddrs.h>
#include <arpa/inet.h>
bool plat_net(bool o){return true;}const char*plat_netfile(void){return getenv("NET_FILE");}void plat_random(uint8_t*b,int n){FILE*f=fopen("/dev/urandom","rb");if(fread(b,1,n,f)!=(size_t)n)exit(1);fclose(f);}
uint32_t plat_ip(void){struct ifaddrs*a,*i;uint32_t r=0;getifaddrs(&a);for(i=a;i;i=i->ifa_next)if(i->ifa_addr&&i->ifa_addr->sa_family==AF_INET){uint32_t q=((struct sockaddr_in*)i->ifa_addr)->sin_addr.s_addr;if((q&255)!=127||!r)r=q;}freeifaddrs(a);return r;}
bool plat_ask(char*b,int m,const char*h){snprintf(b,m+1,"%s",getenv("NET_CODE")?getenv("NET_CODE"):"");return true;}
extern Game G;static Pad P;static void run(int n,uint32_t held){for(int i=0;i<n;i++){P.down=held&~P.held;P.held=held;app_update(&P,1/60.f);}}
static void tap(uint32_t k){run(1,k);run(3,0);}
static void touch(int x,int y){P.touch=P.touchDown=true;P.tx=x;P.ty=y;run(1,0);P.touchDown=false;run(2,0);P.touch=false;run(2,0);}
void app_home(void);
static void sel_top(void){app_home();}
void app_faces(int);static void faces(void){for(int k=0;k<8;k++){clr(400);app_faces(k);char b[40];snprintf(b,40,"build/faces%d.ppm",k);FILE*f=fopen(b,"wb");fprintf(f,"P6 400 240 255\n");for(int i=0;i<96000;i++)fwrite(fb+i*4,1,3,f);fclose(f);}}
// online test: "net host" or "net join" with NET_CODE; plays by itself in real time and logs what it sees
void app_auto(int);void app_cheat(int);extern float net_worst;extern int net_fix;
static double sec(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static int netmain(int host,double T){double t0=sec(),last=t0,lg=t0;int started=0,shots=0,kills=0,mk=0,mh=0,ms_=0,ph=-1,buys=0,quick=getenv("NET_QUICK")?atoi(getenv("NET_QUICK")):0;double gs=0;int app_crates(void);tap(K_DOWN);tap(K_A);{void app_map(int);if(getenv("NET_MAP"))app_map(atoi(getenv("NET_MAP")));}if(!host&&getenv("NET_FIND")){extern int net_nrooms;tap(K_A);for(int i=0;i<1500&&(i<300||!net_nrooms);i++){run(1,0);usleep(15000);}shot("net_rooms");printf("ROOMS %d\n",net_nrooms);for(int i=0;i<net_nrooms;i++)printf("ROOM %s %s map %d %d of %d\n",net_rooms[i].code,net_rooms[i].name,net_rooms[i].map,net_rooms[i].n,net_rooms[i].max);if(!net_nrooms)return 1;}else if(!host){tap(K_DOWN);tap(K_DOWN);tap(K_DOWN);}else{tap(K_DOWN);if(!getenv("NET_PUBLIC"))tap(K_DOWN);}tap(K_A);if(host){for(int i=0;i<40&&net_state!=NS_LOBBY;i++)run(1,0);printf("CODE %s\n",net_code);fflush(stdout);if(getenv("NET_PUBLIC")){run(5,0);shot("net_public");}}int want=getenv("NET_WAIT")?atoi(getenv("NET_WAIT")):2;double inl=0;
  while(sec()-t0<T){double n=sec();float dt=n-last;last=n;if(dt>.05f)dt=.05f;P.down=P.held=0;char nm[8][12];int c=net_names(nm);if(host&&!started&&net_state==NS_LOBBY&&c>=want){if(!inl)inl=n;if(n-inl>1.5){if(shots<1){shot("net_lobby");shots=1;}last=sec();P.down=K_START;started=1;gs=n;}}
    if(!host&&net_state==NS_LOBBY&&!inl){inl=n;run(30,0);shot("net_joined");last=sec();}
    {void app_call(int);static double cl;static int cn;if(getenv("NET_CALLS")&&G.human>=0&&n-cl>3){cl=n;app_call(cn++&7);}}
    app_auto(G.human>=0&&G.n>0);app_update(&P,dt<.001f?.001f:dt);
    for(int i=0;i<G.nev;i++){if(G.ev[i].type==EV_KILL){kills++;if(G.ev[i].a==0)mk++;}if(G.ev[i].type==EV_HIT&&G.ev[i].a==0)mh++;if(G.ev[i].type==EV_SHOT&&G.ev[i].a==0)ms_++;if(G.ev[i].type==EV_BUY&&G.ev[i].a==0)buys++;if(G.ev[i].type==EV_CALL)printf("CALL %.1f %s %d %d\n",G.time,G.p[G.ev[i].a].look.name,G.ev[i].b,G.ev[i].w);}
    if(quick&&host&&started&&G.human>=0){if(n-gs>quick&&G.phase<PH_END){G.phase=PH_END;G.winner=0;G.score[0]=G.firstTo;G.clock=.5f;}if(G.phase==PH_MATCH&&n-gs>quick+4){tap(K_A);started=0;inl=0;quick=0;}}
    if(G.phase!=ph&&G.human>=0){ph=G.phase;printf("%.1f phase %d round %d score %d-%d team %d\n",n-t0,ph,G.round,G.score[0],G.score[1],G.p[0].team);}
    if(n-lg>.5&&G.human>=0){lg=n;printf("POS %.3f",G.time);for(int i=0;i<G.n;i++){char q[12];snprintf(q,12,"%s",G.p[i].look.name);for(char*c=q;*c;c++)if(*c==' ')*c='_';printf(" %s:%.2f,%.2f,%d,%d",q,G.p[i].pos.x,G.p[i].pos.z,(int)ceilf(G.p[i].hp),G.p[i].alive);}puts("");}
    if(getenv("NET_SHOT")&&n-t0>atoi(getenv("NET_SHOT"))&&shots<2&&G.human>=0){shots=2;shot(host?"net_h":"net_g");last=sec();}
    if(net_state==NS_IDLE&&net_msg[0]){printf("MSG %s\n",net_msg);break;}fflush(stdout);usleep(15000);}
  printf("END my kills %d my hits %d of %d shots, crates %d, all kills %d buys %d fixes %d worst %.3f me %d/%d state %d\n",mk,mh,ms_,app_crates(),kills,buys,net_fix,net_worst,G.p[0].kills,G.p[0].deaths,net_state);net_close(0);return 0;}
// scripted play: `host p TOKENS...`. u d l r A B X Y L R S: buttons; wN: N frames; tX,Y: touch; cN: app_cheat(N); =NAME: a picture;
// gN: the bot brain plays for the human, N seconds; o0/o1: end the match, lost or won; D,wear,style,knife: dress
static void script(int n,char**a){for(int i=0;i<n;i++){const char*c=a[i];static const char K[]="udlrABXYLRS";static const uint32_t V[]={K_UP,K_DOWN,K_LEFT,K_RIGHT,K_A,K_B,K_X,K_Y,K_L,K_R,K_START};int x,y,z;
  if(*c=='=')shot(c+1);else if(*c=='#')big(c+1);else if(*c=='w')run(atoi(c+1),0);else if(*c=='c')app_cheat(atoi(c+1));else if(sscanf(c,"t%d,%d",&x,&y)==2)touch(x,y);else if(sscanf(c,"D%d,%d,%d",&x,&y,&z)==3){void app_dress(int,int,int);app_dress(x,y,z);}
  else if(*c=='H'){uint32_t h=0;for(c++;*c&&*c!=',';c++){const char*q=strchr(K,*c);if(q)h|=V[q-K];}run(*c?atoi(c+1):30,h);} // Hur,20: hold up and right for 20 frames
  else if(sscanf(c,"K%d,%d",&x,&y)==2){void app_paint(int,int);app_paint(x,y);} // K weapon,skin
  else if(*c=='V'){extern float app_view[6];float*q=app_view;memset(q,0,sizeof app_view);sscanf(c+1,"%f,%f,%f,%f,%f,%f",q,q+1,q+2,q+3,q+4,q+5);}
  else if(*c=='g'){for(int f=atoi(c+1)*60;f-->0&&G.phase!=PH_MATCH;){run(1,0);G.p[0].isBot=true;}G.p[0].isBot=false;}
  else if(*c=='P'){static const char*N[]={"plant","end"};for(int f=0;f<60*600&&G.phase!=(c[1]=='p'?PH_PLANTED:c[1]=='e'?PH_END:PH_MATCH);f++){run(1,0);G.p[0].isBot=true;}G.p[0].isBot=false;(void)N;}
  else if(*c=='o'){extern int app_crates(void);int c0=app_crates(),t=c[1]=='1'?G.p[0].team:!G.p[0].team;G.score[t]=G.firstTo;G.phase=PH_END;G.winner=t;G.clock=.01f;run(20,0);printf("%s: prizes %d -> %d\n",c[1]=='1'?"won":"lost",c0,app_crates());}
  else for(;*c;c++){const char*q=strchr(K,*c);if(q)tap(V[q-K]);}}
  printf("score %d-%d round %d sounds %ld\n",G.score[0],G.score[1],G.round,sounds);}
int main(int ac,char**av){app_init();if(ac>2&&!strcmp(av[1],"p")){run(5,0);script(ac-2,av+2);return 0;}if(ac>3){char nm[12];snprintf(nm,12,"%s",av[4]?av[4]:"Tester");void app_name(const char*);app_name(nm);srand(atoi(av[3])*77+strlen(nm)+nm[0]);return netmain(!strcmp(av[2],"host"),atof(av[3]));}if(ac>1){faces();return 0;}
  // a whole match, then ten won and one lost: every win pays a skin crate, every fifth a hat crate, the tenth a suit crate
  static char*A[]={"c-2","=1title","A","=3setup","dddddA","w60","=4buy","w500","=5live","g40","=6play","Pp","=planted","Pe","w30","=roundend","Pm","=match","B"};script(sizeof A/sizeof*A,A);
  for(int i=0;i<11;i++){sel_top();char*W[]={"A","dddddA","w20",i?"o1":"o0","w10","A"};script(6,W);}return 0;}
