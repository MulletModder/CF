// Test partner: a second player for Counter Force that runs on a PC. It joins the room of a 3DS (or opens one), plays by
// itself and writes down how good the line was. It has no pictures and no sound. See ONLINE_TEST.md.
#include "../src/net.h"
#include "walls.h"   // the map's boxes, of both maps: python3 host/walls.py
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <signal.h>
#include <time.h>
#ifdef _WIN32
#include "win/compat.h"
#include <windows.h>
#include <mmsystem.h>
#include <ntsecapi.h>
static double sec(void){LARGE_INTEGER a,f;QueryPerformanceCounter(&a);QueryPerformanceFrequency(&f);return (double)a.QuadPart/f.QuadPart;}
static void nap(void){Sleep(8);}
void plat_random(uint8_t*b,int n){if(!RtlGenRandom(b,n))exit(1);}
uint32_t plat_ip(void){ // the address of the home network, only used to find a 3DS on it. Asking for a route sends nothing
  int s=socket(AF_INET,SOCK_DGRAM,0);struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_port=htons(9);a.sin_addr.s_addr=htonl(0x08080808);uint32_t r=0;int l=sizeof a;if(!connect(s,(struct sockaddr*)&a,sizeof a)&&!getsockname(s,(struct sockaddr*)&a,&l))r=a.sin_addr.s_addr;closesocket(s);return r;}
#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>
static double sec(void){return emscripten_get_now()/1000;}
static volatile int stop;static void nap(void){emscripten_sleep(8);stop=EM_ASM_INT({return self.stopit?1:0;});}
void plat_random(uint8_t*b,int n){EM_ASM({crypto.getRandomValues(HEAPU8.subarray($0,$0+$1));},b,n);}
uint32_t plat_ip(void){return 0;}
#else
#include <unistd.h>
#include <ifaddrs.h>
#include <arpa/inet.h>
static double sec(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void nap(void){usleep(8000);}
void plat_random(uint8_t*b,int n){FILE*f=fopen("/dev/urandom","rb");if(!f||fread(b,1,n,f)!=(size_t)n)exit(1);fclose(f);}
uint32_t plat_ip(void){struct ifaddrs*a,*i;uint32_t r=0;getifaddrs(&a);for(i=a;i;i=i->ifa_next)if(i->ifa_addr&&i->ifa_addr->sa_family==AF_INET){uint32_t q=((struct sockaddr_in*)i->ifa_addr)->sin_addr.s_addr;if((q&255)!=127||!r)r=q;}freeifaddrs(a);return r;}
#endif
bool plat_net(bool on){return true;}
const char*plat_netfile(void){return getenv("NET_FILE");}   // only for tests: another broker
extern float net_worst;extern int net_fix;extern Box*boxes;extern int nboxes;
static FILE*lf;static volatile int stop;static double t0;
static void say(const char*f,...){char b[512];va_list v;va_start(v,f);vsnprintf(b,sizeof b,f,v);va_end(v);int s=sec()-t0;char o[600];snprintf(o,sizeof o,"[%d:%02d] %s",s/60,s%60,b);puts(o);fflush(stdout);if(lf){fprintf(lf,"%s\n",o);fflush(lf);}}
static void onstop(int s){stop=1;}
static Game G;static Input H;
static int pct(float q){NetStats*t=&net_stats;int n=0;for(int i=0;i<300;i++){n+=t->rtt[i];if(n>=q*t->rtts)return (i+1)*10;}return 3000;}
static const char*route(void){static char b[99];int r=net_far();if(r<0)return "nobody";if(!r)return "same Wi-Fi, directly";char h[64];net_broker(r-1,h,64);snprintf(b,99,"internet, through %s",h);return b;}
static void report(const char*what,double secs){NetStats*t=&net_stats;char d[128]="";if(t->rtts)snprintf(d,sizeof d,"answer time %d ms typical, %d ms slow. ",pct(.5f),pct(.95f));
  say("%s: %.0f s, %.1f updates a second, %sLongest silence %.2f s, over 0.5 s: %d, over 2 s: %d. Position fixes %d, biggest %.2f m",what,secs,secs>0?t->packets/secs:0,d,t->gap_max,t->hiccups,t->drops,net_fix,net_worst);}
static unsigned rnd(void*u){unsigned v;plat_random((uint8_t*)&v,4);return v;}
static void play(void){Player*p=&G.p[0];static int r=-1,team=-1;if(!p->alive||G.phase==PH_MATCH){H.mx=H.mz=0;H.buttons=0;H.want=-1;return;}
  if(G.round!=r||p->team!=team){r=G.round;team=p->team;p->planned=0;p->pathN=0;if(!p->primary){int w[3]={p->team==RUSTLER?W_CLATTER:W_STEADY,W_ZIPPER,BUY_ARMOR};for(int i=0;i<3;i++)if(!can_buy(&G,0,w[i])){if(net_mode==NET_GUEST)net_buy(w[i]);else game_buy(&G,0,w[i]);break;}}}
  int s=G.skill;G.skill=1;if(!p->planned)p->goal.x=0;game_think(&G,0,1/60.f);G.skill=s;H=p->in;}
static void map_(int m){static int now=-1;m&=1;if(m!=now)map_use(m,(Box*)(m?WALLS1:WALLS0),m?NWALLS1:NWALLS0);now=m;}
static int session(int host,const char*code,int secs){Look me;memset(&me,0,sizeof me);random_look(&me,rnd,0);strcpy(me.name,"Claude");uint8_t paint[W_POPPER]={0};memset(&G,0,sizeof G);G.human=-1;memset(&net_stats,0,sizeof net_stats);net_fix=0;net_worst=0;H=(Input){0,0,0,0,0,-1};
  if(host){net_setup=(NetSetup){0,1,5,7,rnd(0)&1};net_host(&me,paint);}else net_join(code,&me,paint);
  double s0=sec(),last=s0,g0=0,rep=0,full=0,over=0,lobby=0;int st=-1,ph=-1,rd=-1,here=0,bs[3]={-9,-9,-9},alive=1,ok=0;
  while(!stop&&(!secs||sec()-s0<secs)){double n=sec();float dt=n-last;last=n;if(dt<.001f)dt=.001f;net_poll(dt);if(dt>.05f)dt=.05f;
    char h[64];for(int i=0;i<3;i++){int*b=&bs[i],v=net_state>NS_START&&net_mode?net_broker(i,h,64):-9;if(v!=*b&&v!=-9&&(net_far()<0||net_far()==i+1||v==2)){*b=v;if(v>=0)say("Internet relay %s: %s",h,v==2?"ready":v==1?"not connected yet":"address not found");}}
    if(net_state!=st){st=net_state;if(st==NS_WAIT)say("Looking for the room");if(st==NS_LOBBY&&host)say("Room open. On the 3DS choose Play online, then join with the code  %.3s %.3s",net_code,net_code+3);
      if(st==NS_LOBBY&&!host){ok=1;say("Joined after %.1f s (%s). Start the match on the 3DS",n-s0,route());}
      if(st==NS_GAME){say("Match running (%s)",route());ok=1;g0=rep=n;memset(&net_stats,0,sizeof net_stats);if(!host){map_(net_setup.map);memset(&G,0,sizeof G);H=(Input){0,0,0,0,0,-1};net_client(&G,&H,.001f);}}
      if(st==NS_FAIL)break;}
    if(host){char nm[8][12];int c=net_names(nm);if(c!=here){say("%d in the room%s%s",c,c>1?", with ":"",c>1?nm[c-1]:"");if(c>here&&c>1)ok=1,say("They came in over: %s",route());here=c;lobby=n;}
      if(st==NS_LOBBY&&c>1&&n-lobby>6){G.rng=rnd(0);map_(net_setup.map);game_start(&G,5,0,1,7,&me);net_match(&G);continue;}
      if(st==NS_GAME&&c<2){say("They left");break;}}
    if(net_mode==NET_GUEST&&st==NS_GAME&&G.client){play();net_client(&G,&H,dt);}
    if(host&&st==NS_GAME){play();game_step(&G,&H,dt);net_after(&G);}
    if(st==NS_GAME&&G.n){if(G.phase!=ph||G.round!=rd){static const char*N[5]={"buying","round starts","bomb planted","round over","match over"};ph=G.phase;rd=G.round;say("Round %d, %s, score %d-%d",rd,N[ph%5],G.score[0],G.score[1]);if(ph==PH_MATCH){report("This match",n-g0);over=n;}}
      if(G.p[0].alive!=alive){alive=G.p[0].alive;if(!alive)say("Claude is out (%d knockouts, %d outs)",G.p[0].kills,G.p[0].deaths);}
      if(n-rep>30){rep=n;report("So far",n-g0);}
      if(host&&ph==PH_MATCH&&n-over>12){net_lobby();lobby=n;ph=-1;}}
    nap();}
  if(!ok)for(int i=0;i<3;i++){char d[96];if(net_diag(i,d,96))say("Relay %s",d);}
  if(net_state==NS_FAIL||net_msg[0])say("Ended: %s",net_msg);else say("Stopped");if(g0)report("Whole session",sec()-g0);net_close(0);return ok;}
static bool ask(const char*q,char*o,int n){printf("%s",q);fflush(stdout);if(!fgets(o,n,stdin))return false;o[strcspn(o,"\r\n")]=0;return true;}
#ifdef __EMSCRIPTEN__
int main(void){return 0;}
EMSCRIPTEN_KEEPALIVE void go(int host,const char*code){map_(0);char c[16];snprintf(c,16,"%s",code);t0=sec();stop=0;net_nolan=1;session(host,c,0);EM_ASM({self.finished();});}
#else
int main(int ac,char**av){t0=sec();signal(SIGINT,onstop);
#ifdef _WIN32
  WSADATA w;if(WSAStartup(MAKEWORD(2,2),&w)){puts("Windows networking didn't start.");return 1;}timeBeginPeriod(1);
#endif
  lf=fopen("online-test-log.txt","a");time_t tt=time(0);if(lf)fprintf(lf,"\n==== Counter Force test partner for v0.6, %s",ctime(&tt));map_(0);
  if(ac>2){int host=!strcmp(av[1],"host");net_nolan=!strcmp(av[1],"net");return !session(host,av[2],ac>3?atoi(av[3]):0);} // partner host - | net CODE | wifi CODE [SECONDS]
  puts("Counter Force test partner for v0.6\n\nA second player, Claude, that plays by itself so that you can test online play.\nIt uses the same connection as the game. Your 3DS needs v0.6 too.\n");
  char a[64],c[64];for(;;){stop=0;puts("1  Join your 3DS's room over the internet, like a friend far away\n2  Join your 3DS's room on the same Wi-Fi\n3  Open a room here that your 3DS joins\n4  Quit");if(!ask("Type a number and press Enter: ",a,64)||a[0]=='4')break;if(a[0]<'1'||a[0]>'3')continue;
    c[0]=0;if(a[0]!='3'&&!ask("Room code on the 3DS: ",c,64))break;net_nolan=a[0]=='1';say(a[0]=='1'?"Test: join over the internet":a[0]=='2'?"Test: join on the same Wi-Fi":"Test: open a room");puts("Ctrl+C ends the test.");session(a[0]=='3',c,0);puts("\nThe results are in online-test-log.txt, next to this program.\n");}
  return 0;}
#endif
