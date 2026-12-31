// Online play that never shows anybody's internet address to the other players. Needs no server of our own and no PC.
//  * Over the internet every packet goes through a public MQTT broker, under a topic made from the room code and
//    encrypted with a key made from the room code. Each console only ever talks to the broker, and addresses are
//    never sent. Only the broker itself sees where a console connects from, like any website does.
//  * On the same Wi-Fi the guest calls out to the home network, and the consoles talk directly without the internet.
// An address with port 0 is a player behind the broker: the "ip" is that player's random number for this session.
#include "net.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#define PORT 24880
#define VERSION NET_VERSION
int net_mode,net_state;char net_code[8],net_msg[96];NetSetup net_setup={0,1,5,7};
typedef struct sockaddr_in Addr;
bool net_public;static float now,stateT;static int us=-1;static uint8_t K[32],tag[4];static uint32_t myid;static Look myLook;static uint8_t myPaint[W_POPPER];
// ---------------------------------------------------------------- SHA-256, used for the topic, the key and the cipher stream
static const uint32_t SK[64]={0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
#define ROR(x,n) ((x)>>(n)|(x)<<(32-(n)))
void net_sha(const uint8_t*m,int n,uint8_t o[32]){uint32_t h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};int tot=(n+9+63)/64;
  for(int b=0;b<tot;b++){uint8_t k[64];for(int i=0;i<64;i++){int p=b*64+i;k[i]=p<n?m[p]:p==n?0x80:0;}if(b==tot-1)for(int i=0;i<4;i++)k[63-i]=(uint32_t)(n*8)>>(8*i);
    uint32_t w[64],a[8];for(int i=0;i<16;i++)w[i]=(uint32_t)k[i*4]<<24|k[i*4+1]<<16|k[i*4+2]<<8|k[i*4+3];for(int i=16;i<64;i++)w[i]=w[i-16]+(ROR(w[i-15],7)^ROR(w[i-15],18)^w[i-15]>>3)+w[i-7]+(ROR(w[i-2],17)^ROR(w[i-2],19)^w[i-2]>>10);
    memcpy(a,h,32);for(int i=0;i<64;i++){uint32_t t=a[7]+(ROR(a[4],6)^ROR(a[4],11)^ROR(a[4],25))+((a[4]&a[5])^(~a[4]&a[6]))+SK[i]+w[i],u=(ROR(a[0],2)^ROR(a[0],13)^ROR(a[0],22))+((a[0]&a[1])^(a[0]&a[2])^(a[1]&a[2]));for(int j=7;j;j--)a[j]=a[j-1];a[4]+=t;a[0]=t+u;}
    for(int i=0;i<8;i++)h[i]+=a[i];}
  for(int i=0;i<32;i++)o[i]=h[i/4]>>(24-8*(i%4));}
static void derive(const char*what,uint8_t o[32]){uint8_t b[64];memcpy(b,K,32);int n=strlen(what);memcpy(b+32,what,n);net_sha(b,32+n,o);}
#define SEALMAX 1420
static int seal(const uint8_t*m,int n,uint8_t*o){static uint8_t b[SEALMAX+64];uint8_t s[32];plat_random(o,8);memcpy(b,K,32);memcpy(b+32,o,8);for(int i=0;i<n;i++){if(i%32==0){b[40]='s';b[41]=i/32;net_sha(b,42,s);}o[16+i]=m[i]^s[i%32];}b[40]='m';memcpy(b+41,o+16,n);net_sha(b,41+n,s);memcpy(o+8,s,8);return n+16;}
static int unseal(const uint8_t*m,int n,uint8_t*o){static uint8_t b[SEALMAX+64];uint8_t s[32];n-=16;if(n<=0||n>SEALMAX)return 0;memcpy(b,K,32);memcpy(b+32,m,8);b[40]='m';memcpy(b+41,m+16,n);net_sha(b,41+n,s);if(memcmp(s,m+8,8))return 0;for(int i=0;i<n;i++){if(i%32==0){b[40]='s';b[41]=i/32;net_sha(b,42,s);}o[i]=m[16+i]^s[i%32];}return n;}
// ---------------------------------------------------------------- packets
typedef struct{uint8_t b[1400];int n,r;bool bad;}Buf;
static void w8(Buf*b,int v){if(b->n<1400)b->b[b->n++]=v;}static void w16(Buf*b,int v){w8(b,v);w8(b,v>>8);}static void w32(Buf*b,uint32_t v){w16(b,v);w16(b,v>>16);}static void wf(Buf*b,float f){uint32_t v;memcpy(&v,&f,4);w32(b,v);}static void wn(Buf*b,const void*p,int n){for(int i=0;i<n;i++)w8(b,((const uint8_t*)p)[i]);}
static int r8(Buf*b){if(b->r>=b->n){b->bad=true;return 0;}return b->b[b->r++];}static int r16(Buf*b){int a=r8(b);return (int16_t)(a|r8(b)<<8);}static uint32_t r32(Buf*b){uint32_t a=(uint16_t)r16(b);return a|(uint32_t)(uint16_t)r16(b)<<16;}static float rf(Buf*b){uint32_t v=r32(b);float f;memcpy(&f,&v,4);return isfinite(f)?f:(b->bad=true,0);}static void rn(Buf*b,void*p,int n){for(int i=0;i<n;i++)((uint8_t*)p)[i]=r8(b);}
static void wv(Buf*b,V3 v){w16(b,clampf(v.x*300,-32000,32000));w16(b,clampf(v.y*300,-32000,32000));w16(b,clampf(v.z*300,-32000,32000));}static V3 rv(Buf*b){float x=r16(b)/300.f,y=r16(b)/300.f;return v3(x,y,r16(b)/300.f);}
#define A16 10430.378f
static float wrapa(float a){while(a>PI)a-=2*PI;while(a<-PI)a+=2*PI;return a;}
static void relay(const Buf*b,const Addr*a);static bool far_(const Addr*a){return !a->sin_port;}
static Buf pk(int type){Buf b;b.n=b.r=0;b.bad=false;wn(&b,tag,4);w8(&b,type);return b;}
#ifdef NETSIM // PC tests: a late and lossy line. NET_DELAY in ms, NET_LOSS in percent
typedef struct{Buf b;Addr a;float t;bool on;}Late;static Late late[4000];
static void rawsend(const Buf*b,const Addr*a){if(far_(a))relay(b,a);else sendto(us,b->b,b->n,0,(const struct sockaddr*)a,sizeof*a);}
static void out(const Buf*b,const Addr*a){static int d=-1,l;if(d<0){d=getenv("NET_DELAY")?atoi(getenv("NET_DELAY")):0;l=getenv("NET_LOSS")?atoi(getenv("NET_LOSS")):0;}if(rand()%100<l)return;if(!d){rawsend(b,a);return;}for(int i=0;i<4000;i++)if(!late[i].on){late[i]=(Late){*b,*a,now+d*.001f*(.8f+.4f*(rand()%100)*.01f),true};return;}}
static void simpump(void){for(int i=0;i<4000;i++)if(late[i].on&&late[i].t<=now){late[i].on=false;rawsend(&late[i].b,&late[i].a);}}
#else
static void out(const Buf*b,const Addr*a){if(far_(a))relay(b,a);else sendto(us,b->b,b->n,0,(const struct sockaddr*)a,sizeof*a);}
#endif
static bool same(const Addr*a,const Addr*b){return a->sin_addr.s_addr==b->sin_addr.s_addr&&a->sin_port==b->sin_port;}
static Addr mkaddr(uint32_t ip,int port){Addr a;memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_addr.s_addr=ip;a.sin_port=port;return a;}
static void nonblock(int s){fcntl(s,F_SETFL,fcntl(s,F_GETFL,0)|O_NONBLOCK);}
#ifdef NETSTATS // the test partner on a PC (host/partner.c) measures the line; the 3DS version doesn't have this
NetStats net_stats;int net_nolan;static float stGap,stSent[128];
static void st_rx(void){NetStats*t=&net_stats;t->packets++;if(stGap>0){float g=now-stGap;t->gap_sum+=g;t->gaps++;if(g>t->gap_max)t->gap_max=g;if(g>.5f)t->hiccups++;if(g>2)t->drops++;}stGap=now;}
static void st_ack(uint32_t seq){float d=now-stSent[seq%128];if(d<=0||d>8)return;NetStats*t=&net_stats;int k=d*1000/10;t->rtt[k>299?299:k]++;t->rtts++;}
#endif
// ---------------------------------------------------------------- the brokers
typedef struct{char host[64];int port;uint32_t ip;int s,st,err,step,fl,zero;float t,ping,again;uint8_t rx[8192],tx[6000];int n,nt;}Broker;   // st: 0 no address yet, 1 connecting, 2 greeted, 3 ready, -1 waiting to retry
#define NB 3
static Broker br[NB];static int resolving;static uint32_t lanip;static int lanport;
static void servers(void){static const char*B[NB]={"broker.emqx.io","test.mosquitto.org","broker.hivemq.com"};for(int i=0;i<NB;i++){memset(&br[i],0,sizeof br[i]);br[i].s=-1;strcpy(br[i].host,B[i]);br[i].port=1883;}
  FILE*f=plat_netfile()?fopen(plat_netfile(),"r"):0;if(f){char l[128],k[16],h[64];int p,nb=0;while(fgets(l,128,f))if(sscanf(l,"%15s %63s %d",k,h,&p)==3&&!strcmp(k,"broker")&&nb<NB){if(!nb)for(int i=1;i<NB;i++)br[i].host[0]=0;strcpy(br[nb].host,h);br[nb++].port=p;}fclose(f);}}
static uint32_t lookup(const char*h){struct in_addr a;if(inet_aton(h,&a))return a.s_addr;struct addrinfo hi,*r=0;memset(&hi,0,sizeof hi);hi.ai_family=AF_INET;hi.ai_socktype=SOCK_STREAM;uint32_t ip=0;if(!getaddrinfo(h,0,&hi,&r)&&r){ip=((Addr*)r->ai_addr)->sin_addr.s_addr;freeaddrinfo(r);}if(!ip){struct hostent*e=gethostbyname(h);if(e&&e->h_addr_list&&e->h_addr_list[0])memcpy(&ip,e->h_addr_list[0],4);}return ip;}
// the host listens on .../h, every guest on a topic with its own number (always odd) and on number 2, where the host tells everybody at once
static int topic(char*o,uint32_t who){uint8_t h[32];derive("topic",h);strcpy(o,"counterforce/6/");for(int i=0;i<10;i++)sprintf(o+15+i*2,"%02x",h[i]);if(who)sprintf(o+35,"/%08x",(unsigned)who);else strcpy(o+35,"/h");return strlen(o);}
#define EVERYBODY 2
static void bdrop(Broker*b){if(!b->err)b->err=-1;b->step=b->st;if(b->s>=0)close(b->s);b->s=-1;b->st=b->ip?-1:0;b->t=now;b->n=b->nt=0;}
static void bflush(Broker*b){if(b->s<0||!b->nt)return;int k=send(b->s,b->tx,b->nt,0);if(k<0){int e=errno;if(e!=EAGAIN&&e!=EWOULDBLOCK){b->err=e;bdrop(b);}return;}memmove(b->tx,b->tx+k,b->nt-k);b->nt-=k;}
static void bsend(Broker*b,const uint8_t*p,int n){if(b->s<0||b->nt+n>(int)sizeof b->tx)return;memcpy(b->tx+b->nt,p,n);b->nt+=n;bflush(b);}
// one packet to a player behind the broker. When the line is jammed the packet is dropped, like UDP would: newer ones follow
static void relay(const Buf*p,const Addr*a){static uint8_t o[SEALMAX+100],in[SEALMAX];char t[48];int tl=topic(t,net_mode==NET_HOST?a->sin_addr.s_addr:0);if(p->n+4>SEALMAX)return;memcpy(in,&myid,4);memcpy(in+4,p->b,p->n);int n=p->n+4+16,rl=2+tl+n,k=0;o[k++]=0x30;if(rl>127){o[k++]=(rl&127)|128;o[k++]=rl>>7;}else o[k++]=rl;o[k++]=0;o[k++]=tl;memcpy(o+k,t,tl);k+=tl;seal(in,p->n+4,o+k);k+=n;
  int only=a->sin_zero[0];for(int i=0;i<NB;i++)if(br[i].st==3&&(!only||only==i+1)&&br[i].nt<2500)bsend(&br[i],o,k);}
static void arrive(const uint8_t*m,int n,int via);static void roomin(const char*t,int tl,const uint8_t*m,int n,bool kept);
#define LTOPIC "counterforcelobby/1/"
static int ltopic(char*o){return sprintf(o,LTOPIC "%08x",(unsigned)myid);}
static void brun(Broker*b){
  if(!b->ip)return;if(b->st<=0){if(b->st<0&&now-b->t<4)return;b->s=socket(AF_INET,SOCK_STREAM,0);if(b->s<0){b->err=errno;b->step=0;b->st=-1;b->t=now;return;}nonblock(b->s);int one=1;setsockopt(b->s,IPPROTO_TCP,TCP_NODELAY,&one,sizeof one);Addr a=mkaddr(b->ip,htons(b->port));int r=connect(b->s,(struct sockaddr*)&a,sizeof a);if(r<0&&errno!=EINPROGRESS&&errno!=EWOULDBLOCK&&errno!=EALREADY){b->err=errno;bdrop(b);return;}b->st=1;b->err=0;b->t=b->again=now;b->n=0;return;}
  if(b->st==1){ // the 3DS's poll() can report a hang-up while it is still connecting, so only the greeting itself decides
    if(now-b->again<.1f)return;b->again=now;struct pollfd p={b->s,POLLOUT,0};poll(&p,1,0);b->fl=p.revents;{
      uint8_t o[96]={0x10,0,0,4,'M','Q','T','T',4,2,0,60,0,0};uint8_t r[8];plat_random(r,8);int k=14;o[k++]='f';o[k++]='z';for(int i=0;i<8;i++){static const char*X="0123456789abcdef";o[k++]=X[r[i]>>4];o[k++]=X[r[i]&15];}o[13]=k-14;if(net_mode==NET_HOST){char t[48];int tl=ltopic(t);o[9]=0x26;o[k++]=0;o[k++]=tl;memcpy(o+k,t,tl);k+=tl;o[k++]=0;o[k++]=0;} /* the broker itself takes a public room off the list when the line to its host breaks */ o[1]=k-2;b->nt=0;errno=0;int w=send(b->s,o,k,0),e=errno;if(w==k){b->st=2;b->t=now;b->zero=0;return;}
      if(w<0&&(e==ENOTCONN||e==EAGAIN||e==EWOULDBLOCK||e==EINPROGRESS||e==EALREADY)&&now-b->t<8)return;
      int q=0;socklen_t l=sizeof q;if(!getsockopt(b->s,SOL_SOCKET,SO_ERROR,&q,&l)&&q)e=q;b->err=e?e:-1;bdrop(b);}return;}
  if(b->st==2&&now-b->t>8){b->err=-2;bdrop(b);return;}
  if(b->st==3&&now-b->ping>25){static const uint8_t p[2]={0xC0,0};b->ping=now;bsend(b,p,2);if(b->s<0)return;}
  bflush(b);if(b->s<0)return;int r=recv(b->s,b->rx+b->n,b->n>4096?sizeof b->rx-b->n:4000,0); /* small reads: the 3DS handles 8 KB and more in another way */ int e=errno;if(r<0&&e!=EAGAIN&&e!=EWOULDBLOCK){b->err=e;bdrop(b);return;}if(r)b->zero=0;else if(++b->zero>30){b->err=-3;bdrop(b);return;} /* one empty answer may be a hiccup, thirty in a row mean closed */ if(r>0)b->n+=r;
  while(b->n>=2){int l=b->rx[1]&127,h=2;if(b->rx[1]&128){if(b->n<3)break;l|=(b->rx[2]&127)<<7;h=3;if(b->rx[2]&128){bdrop(b);return;}}if(h+l>(int)sizeof b->rx){bdrop(b);return;}if(b->n<h+l)break;uint8_t*p=b->rx+h;int ty=b->rx[0]>>4;
    if(ty==2){if(l<2||p[1]){bdrop(b);return;}char t[48];int tl=net_mode==NET_FIND?sprintf(t,LTOPIC "+"):topic(t,net_mode==NET_HOST?0:myid);uint8_t o[128]={0x82,(uint8_t)(tl+5),0,1,0,(uint8_t)tl};memcpy(o+6,t,tl);int k=6+tl;o[k++]=0;if(net_mode==NET_GUEST){tl=topic(t,EVERYBODY);o[k++]=0;o[k++]=tl;memcpy(o+k,t,tl);k+=tl;o[k++]=0;o[1]=k-2;}bsend(b,o,k);if(b->s<0)return;b->ping=now;}
    if(ty==9){b->st=3;b->err=0;}
    if(ty==3&&l>2){int tl=p[0]<<8|p[1];if(net_mode==NET_FIND){if(2+tl<=l)roomin((char*)p+2,tl,p+2+tl,l-2-tl,b->rx[0]&1);}else if(2+tl<l)arrive(p+2+tl,l-2-tl,b-br+1);if(us<0)return;if(b->s<0)return;}
    memmove(b->rx,b->rx+h+l,b->n-h-l);b->n-=h+l;}}
// one line for each relay, for the room screen: which step failed and with which error
bool net_diag(int i,char*o,int n){if(i>=NB||!br[i].host[0]||net_state<=NS_START)return false;Broker*b=&br[i];static const char*S[4]={"start","connect","greeting","line"};
  if(!b->ip)snprintf(o,n,"%s: no address found",b->host);else if(b->st==3)snprintf(o,n,"%s: ready",b->host);else if(b->st>=1&&!b->err)snprintf(o,n,"%s: %s...",b->host,b->st==1?"connecting":"greeting");else if(!b->err)snprintf(o,n,"%s: waiting",b->host);
  else if(b->err==-2)snprintf(o,n,"%s: %s, no answer",b->host,S[b->step&3]);else snprintf(o,n,"%s: %s, %s %d/%d",b->host,S[b->step&3],b->err==-3?"closed":"error",b->err,b->fl);return true;}
#ifdef NETSTATS
int net_broker(int i,char*o,int n){snprintf(o,n,"%s",br[i].host);return br[i].host[0]?br[i].st==3?2:br[i].ip?1:0:-1;}
#endif
int net_meeting(void){int n=0;for(int i=0;i<NB;i++)n+=br[i].st==3;return n;}
// ---------------------------------------------------------------- shared state
typedef struct{uint32_t seq;uint8_t dt,want,buy,buttons;int8_t mx,mz;int16_t yaw,pitch;}Cmd;
typedef struct{bool on;uint32_t id;Addr a;float last,bank,lag;int slot;Look look;uint8_t paint[W_POPPER];Cmd q[64];uint32_t got,done,evAck;float view;int rosAck;}Peer;
static Peer pe[NPEER];
typedef struct{uint8_t type,b8,w,x;int8_t a,b;V3 p,q;}NEv;static NEv evs[256];static uint32_t evHead;
static int mid,rosVer;static uint32_t pseq;static bool playing;
static Addr srv;static bool joined;static float lastRx,sendT,punchT,snapT;static char names[8][12];static int nnames;
static void clean(Look*l){clean_look(l);}
static void wcmd(Buf*b,const Cmd*c){w8(b,c->dt);w8(b,c->want);w8(b,c->buy);w8(b,c->buttons);w8(b,c->mx);w8(b,c->mz);w16(b,c->yaw);w16(b,c->pitch);}
static Input cin(const Cmd*c){Input in;in.mx=c->mx/100.f;in.mz=c->mz/100.f;in.yaw=c->yaw/A16;in.pitch=c->pitch/A16;in.buttons=c->buttons;in.want=c->want==255?-1:c->want;return in;}
static void fail(const char*why){net_close(why);net_state=NS_FAIL;}
// ---- open rooms: only when the host switches it on. The code, the map and the host's name then lie open at the brokers; docs/index.html and "Find a room" show them. Addresses are never in there
Room net_rooms[NROOM];int net_nrooms;static char lobwas[80];static float lobt;static int lobr;
static void lobsend(const char*m){char t[48];uint8_t o[140];int tl=ltopic(t),n=strlen(m),k=0;o[k++]=0x31;o[k++]=2+tl+n;o[k++]=0;o[k++]=tl;memcpy(o+k,t,tl);k+=tl;memcpy(o+k,m,n);k+=n;for(int i=0;i<NB;i++)if(br[i].st==3)bsend(&br[i],o,k);}
static void lobby(void){char m[80]="";int r=0,n=1,max=net_setup.per*2;for(int i=0;i<NB;i++)r|=(br[i].st==3)<<i;for(int i=0;i<NPEER;i++)if(pe[i].on)n++;if(max>NPEER+1)max=NPEER+1;
  if(net_public&&(net_state==NS_LOBBY||playing)&&n<max)snprintf(m,sizeof m,"1|%d|%s|%d|%d|%d|%d|%d|%d|%.10s",VERSION,net_code,net_setup.map%3,net_setup.split&1,net_setup.per,n,max,playing,myLook.name);
  if(!strcmp(m,lobwas)&&(!*m||(r==lobr&&now>=lobt&&now-lobt<20)))return;strcpy(lobwas,m);lobt=now;lobr=r;lobsend(m);}
static void roomin(const char*t,int tl,const uint8_t*m,int n,bool kept){char s[100];uint32_t id=0;int a=strlen(LTOPIC);if(tl!=a+8||n>90||memcmp(t,LTOPIC,a))return;for(int i=a;i<tl;i++){int c=t[i],v=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;if(v<0)return;id=id<<4|v;}
  int k=0;while(k<net_nrooms&&net_rooms[k].id!=id)k++;if(!n){if(k<net_nrooms){memmove(net_rooms+k,net_rooms+k+1,(net_nrooms-k-1)*sizeof(Room));net_nrooms--;}return;}
  memcpy(s,m,n);s[n]=0;Room r;memset(&r,0,sizeof r);int v=0,at=0;if(sscanf(s,"%d|%d|%6[A-Z2-9]|%d|%d|%d|%d|%d|%d|%n",&v,&r.ver,r.code,&r.map,&r.split,&r.per,&r.n,&r.max,&r.game,&at)<9||!at||v!=1||strlen(r.code)!=6)return;
  if(r.map<0||r.map>2||r.per<1||r.per>5||r.n<1||r.n>8||r.max<r.n||r.max>8)return;snprintf(r.name,11,"%.10s",s+at);for(char*c=r.name;*c;c++)if(*c<32||*c>126)*c='?';if(!r.name[0])strcpy(r.name,"A PAL");
  r.id=id;r.at=now;if(k<net_nrooms){if(kept)r.at=net_rooms[k].at;}else{if(k==NROOM)return;net_nrooms++;if(kept)r.at-=15;} /* a kept message says nothing about when: it counts for one round, then the host must be heard again */ net_rooms[k]=r;}
static void roomrun(void){for(int i=0;i<net_nrooms;i++)if(now-net_rooms[i].at>50){memmove(net_rooms+i,net_rooms+i+1,(net_nrooms-i-1)*sizeof(Room));net_nrooms--;i--;}}
void net_close(const char*why){if(net_mode==NET_HOST&&lobwas[0])lobsend("");lobwas[0]=0;net_public=false;if(us>=0){Buf b=pk('Q');for(int k=0;k<3;k++){if(net_mode==NET_HOST){for(int i=0;i<NPEER;i++)if(pe[i].on)out(&b,&pe[i].a);}else if(joined)out(&b,&srv);}
#ifdef NETSIM
    now+=9;simpump();
#endif
    close(us);us=-1;}
  for(int i=0;i<NB;i++)if(br[i].s>=0){close(br[i].s);br[i].s=-1;}
  if(net_mode)plat_net(false);net_mode=NET_OFF;net_state=NS_IDLE;playing=joined=false;game_remote=0;memset(pe,0,sizeof pe);snprintf(net_msg,sizeof net_msg,"%s",why?why:"");}
#ifdef NETSTATS
int net_far(void){if(net_mode==NET_GUEST)return joined?far_(&srv)?srv.sin_zero[0]:0:-1;for(int i=0;i<NPEER;i++)if(pe[i].on)return far_(&pe[i].a)?pe[i].a.sin_zero[0]:0;return -1;}
#endif
static void begin(int mode,const Look*me,const uint8_t*paint){net_close(0);net_mode=mode;net_state=NS_START;stateT=now;myLook=*me;memcpy(myPaint,paint,W_POPPER);plat_random((uint8_t*)&myid,4);myid|=1;resolving=-1;pseq=0;mid=0;nnames=0;sendT=punchT=snapT=0;}
static void setcode(void){uint8_t b[40]="fizzkeg room ";memcpy(b+13,net_code,6);net_sha(b,19,K);for(int i=0;i<20000;i++)net_sha(K,32,K);uint8_t h[32];derive("udp",h);memcpy(tag,h,4);} // slow on purpose, so that codes are hard to guess in bulk
static const char*AB="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
void net_find(void){Look l;memset(&l,0,sizeof l);uint8_t p[W_POPPER]={0};net_nrooms=0;begin(NET_FIND,&l,p);}
void net_host(const Look*me,const uint8_t*paint){begin(NET_HOST,me,paint);uint8_t r[6];plat_random(r,6);for(int i=0;i<6;i++)net_code[i]=AB[r[i]&31];net_code[6]=0;}
void net_join(const char*code,const Look*me,const uint8_t*paint){begin(NET_GUEST,me,paint);int n=0;for(;*code&&n<6;code++){char c=*code;if(c>='a'&&c<='z')c-=32;if(c=='O'||c=='0')c='Q';if(c=='I'||c=='1')c='L';if(strchr(AB,c))net_code[n++]=c;}net_code[n]=0;if(n<6)fail("A room code has 6 letters and numbers.");}
static bool opensock(void){if(!plat_net(true)){fail("Turn on Wi-Fi on this 3DS first.");return false;}us=socket(AF_INET,SOCK_DGRAM,0);if(us<0){fail("The network didn't start. Try again.");return false;}nonblock(us);
  Addr a=mkaddr(0,htons(PORT));int r=-1;if(net_mode==NET_HOST)r=bind(us,(struct sockaddr*)&a,sizeof a);if(r<0){uint16_t x;plat_random((uint8_t*)&x,2);for(int k=0;k<20&&r<0;k++){a.sin_port=htons(25000+(x+k*37)%20000);r=bind(us,(struct sockaddr*)&a,sizeof a);}}if(r<0){fail("The network didn't start. Try again.");return false;}
  int one=1;setsockopt(us,SOL_SOCKET,SO_BROADCAST,&one,sizeof one);lanport=a.sin_port;lanip=plat_ip();return true;}
int net_names(char o[8][12]){if(net_mode==NET_HOST){int n=0;memcpy(o[n++],myLook.name,12);for(int i=0;i<NPEER;i++)if(pe[i].on)memcpy(o[n++],pe[i].look.name,12);return n;}memcpy(o,names,sizeof names);return nnames;}
// ---------------------------------------------------------------- the host
static Game*HG;static struct{float t;V3 p[MAXP];float c[MAXP];}hist[40];static int hh;
static void seat(Game*g,Peer*q,bool fresh){q->slot=-1;int want=g->p[0].team;if(net_setup.split){int n[2]={0,0};for(int i=0;i<g->n;i++)if(!g->p[i].isBot)n[g->p[i].team]++;want=n[0]<n[1]?0:n[1]<n[0]?1:!g->p[0].team;}
  for(int pass=0;pass<4&&q->slot<0;pass++)for(int i=1;i<g->n;i++)if(g->p[i].isBot&&(pass>1||g->p[i].team==want)&&(pass&1||fresh||g->p[i].alive)){q->slot=i;break;} // on the right side, and rather a living oneif(q->slot<0)return;
  Player*p=&g->p[q->slot];p->isBot=false;p->remote=true;p->look=q->look;memcpy(p->paint,q->paint,W_POPPER);p->target=-1;p->useT=0;p->in.want=-1;
  if(fresh){p->money=800;p->primary=0;p->pistol=W_PIP;p->armor=0;p->kit=false;memset(p->nades,0,sizeof p->nades);p->cur=W_PIP;p->ammo[W_PIP]=WD[W_PIP].mag;p->res[W_PIP]=WD[W_PIP].reserve;}p->skin[0]=p->paint[0];if(p->pistol==W_PIP)p->skin[W_PIP]=p->paint[W_PIP];
  q->evAck=evHead;q->rosAck=0;q->done=q->got;q->bank=.3f;rosVer++;}
static void leave(Peer*q){if(playing&&q->slot>0){Player*p=&HG->p[q->slot];p->isBot=true;p->remote=false;p->planned=0;p->pathN=0;p->target=-1;}q->on=false;rosVer++;}
static void remotes(Game*g,float dt){hh=(hh+1)%40;hist[hh].t=g->time;for(int i=0;i<g->n;i++){hist[hh].p[i]=g->p[i].pos;hist[hh].c[i]=g->p[i].crouch;}
  for(int k=0;k<NPEER;k++){Peer*q=&pe[k];if(!q->on||q->slot<0)continue;q->bank=fminf(q->bank+dt*(q->got-q->done>8?1.6f:1),.6f);if(q->got-q->done>45)q->bank=fmaxf(q->bank,.3f);bool any=false;
    while(q->done<q->got){Cmd*c=&q->q[(q->done+1)%64];if(c->seq!=q->done+1){q->done++;continue;}float d=c->dt*.001f;if(q->bank<d-.05f)break;q->bank-=d;q->done++;any=true;Input in=cin(c);if(c->buy>=BUY_CALL)game_call(g,q->slot,c->buy-BUY_CALL);else if(c->buy)game_buy(g,q->slot,c->buy);
      bool fire=(c->buttons&IN_FIRE)&&g->phase!=PH_BUY;V3 sp[MAXP];float sc[MAXP];
      if(fire){float t=clampf(q->view,g->time-.6f,g->time);int a=hh;for(int s=0;s<38;s++){int o=(a+39)%40;if(hist[o].t<=0||hist[o].t>hist[a].t||hist[a].t<=t)break;a=o;}for(int i=0;i<g->n;i++){sp[i]=g->p[i].pos;sc[i]=g->p[i].crouch;if(i!=q->slot){g->p[i].pos=hist[a].p[i];g->p[i].crouch=hist[a].c[i];}}} // aim at what that player saw
      game_act(g,q->slot,&in,d,false);
      if(fire)for(int i=0;i<g->n;i++)if(i!=q->slot){g->p[i].pos=sp[i];g->p[i].crouch=sc[i];}}
    q->lag=any?0:q->lag+dt;if(q->lag>.4f){Player*p=&g->p[q->slot];Input in={0,0,p->yaw,p->pitch,0,-1};game_act(g,q->slot,&in,dt,false);}}}
void net_match(Game*g){if(net_mode!=NET_HOST)return;HG=g;mid=mid%250+1;playing=true;net_state=NS_GAME;evHead+=1;rosVer++;memset(hist,0,sizeof hist);game_remote=remotes;for(int i=0;i<NPEER;i++)if(pe[i].on)seat(g,&pe[i],true);}
void net_lobby(void){if(net_mode!=NET_HOST)return;playing=false;game_remote=0;net_state=NS_LOBBY;for(int i=0;i<NPEER;i++)pe[i].slot=-1;}
void net_after(Game*g){if(net_mode!=NET_HOST||!playing)return;for(int i=0;i<g->nev;i++){Event*e=&g->ev[i];evs[evHead++%256]=(NEv){e->type,0,e->w,e->x,e->a,e->b,e->p,e->q};}if(g->phase==PH_MATCH)for(int i=0;i<NPEER;i++)pe[i].done=pe[i].got;}
static int norm6(V3 n){return n.x>.5f?0:n.x<-.5f?1:n.y>.5f?2:n.y<-.5f?3:n.z>.5f?4:5;}
// a snapshot: what everybody needs, then one player's own part, then the rest
static void s_mid(Buf*b){Game*g=HG;w8(b,g->phase);w8(b,g->round);w8(b,g->score[0]);w8(b,g->score[1]);w8(b,g->winner);w8(b,g->reason);w8(b,g->matchWinner);w8(b,g->firstTo);w8(b,g->n);w8(b,g->swapped);
  wf(b,g->clock);wf(b,g->kegT);wf(b,g->beep);w8(b,g->planted|g->defused<<1|g->kegDown<<2);w8(b,g->plantSite);w8(b,g->carrier);wv(b,g->keg);w8(b,rosVer);
  for(int i=0;i<g->n;i++){Player*p=&g->p[i];w8(b,p->alive|p->ground<<1|p->isBot<<2|p->team<<3|p->scoped<<4|p->kit<<5|(p->useT>0)<<6|(p->reload>0)<<7);wv(b,p->pos);w16(b,wrapa(p->yaw)*A16);w8(b,(int)(clampf(p->pitch,-1.5f,1.5f)*80));w8(b,ceilf(clampf(p->hp,0,100)));w8(b,ceilf(p->armor));w8(b,p->cur);w8(b,p->primary);w8(b,p->pistol);w8(b,p->cur>=0&&p->cur<W_POPPER?p->skin[p->cur]:0);w8(b,p->crouch*200);w8(b,p->kick*1000);w8(b,p->kills);w8(b,p->deaths);w8(b,p->target);w8(b,p->useT*20);}}
static void s_own(Buf*b,int slot){Game*g=HG;const Player*m=&g->p[slot];wf(b,m->pos.x);wf(b,m->pos.y);wf(b,m->pos.z);wf(b,m->vel.x);wf(b,m->vel.y);wf(b,m->vel.z);wf(b,m->nextFire);wf(b,m->reload);wf(b,m->swap);wf(b,m->kick);wf(b,m->crouch);wf(b,m->blind);wf(b,m->useT);wf(b,m->step);wf(b,m->hp);wf(b,m->armor);w16(b,m->money);w8(b,m->prevButtons);for(int i=0;i<W_POPPER;i++){w8(b,m->ammo[i]);w8(b,m->res[i]);w8(b,m->skin[i]);}for(int i=0;i<3;i++)w8(b,m->nades[i]);}
static void s_rest(Buf*b,bool slow,uint32_t f){Game*g=HG;int n=0;for(int i=0;i<16;i++)n+=g->nade[i].on;w8(b,n);for(int i=0;i<16;i++)if(g->nade[i].on){w8(b,i);w8(b,g->nade[i].type);wv(b,g->nade[i].pos);wv(b,g->nade[i].vel);}
  n=0;for(int i=0;i<6;i++)n+=g->smoke[i].on;w8(b,n);for(int i=0;i<6;i++)if(g->smoke[i].on){w8(b,i);wf(b,g->smoke[i].t);wv(b,g->smoke[i].pos);}
  w8(b,slow);if(slow){n=0;for(int i=0;i<16;i++)n+=g->drop[i].on;w8(b,n);for(int i=0;i<16;i++)if(g->drop[i].on){w8(b,i);w8(b,g->drop[i].w);w8(b,g->drop[i].skin);wv(b,g->drop[i].pos);}
    for(int i=0;i<NCHICK;i++){Chick*c=&g->chick[i];w8(b,(c->gone>0)|(c->panic>0)<<1|(c->wait>0)<<2|c->col<<3);wv(b,c->pos);w8(b,(int)(wrapa(c->yaw)*40));}}
  n=evHead-f;if(n>26)n=26;w32(b,f);w8(b,n);for(int i=0;i<n;i++){NEv*e=&evs[(f+i)%256];w8(b,e->type);w8(b,e->a);w8(b,e->b);w8(b,(e->w&31)|(e->x?32:0));wv(b,e->p);if(e->type==EV_IMPACT)w8(b,norm6(e->q));else if(e->type==EV_SHOT||e->type==EV_HIT)wv(b,e->q);}
}
static void snapshot(Peer*q,bool slow){Buf b=pk('S');w32(&b,++pseq);w8(&b,mid);wf(&b,HG->time);w32(&b,q->done);w8(&b,q->slot);s_mid(&b);s_own(&b,q->slot);uint32_t f=q->evAck;if(evHead-f>200)f=evHead-200;s_rest(&b,slow,f);out(&b,&q->a);}
// over the internet the host says it once for all: 'O' has everybody's own part, 'A' the rest. The broker hands them out, so more players cost the host little
static void tellall(const Buf*b){bool did[NB+1]={0};for(int i=0;i<NPEER;i++)if(pe[i].on&&far_(&pe[i].a)){int v=pe[i].a.sin_zero[0];if(v>NB||did[v])continue;did[v]=true;Addr a=mkaddr(EVERYBODY,0);a.sin_zero[0]=v;out(b,&a);}}
static void snapall(bool slow){Buf o=pk('O'),b=pk('A');int n=0;uint32_t f=evHead;w32(&o,++pseq);w32(&b,pseq);w8(&o,mid);for(int i=0;i<NPEER;i++)if(pe[i].on&&pe[i].slot>0&&far_(&pe[i].a))n++;if(!n)return;w8(&o,n);
  for(int i=0;i<NPEER;i++){Peer*q=&pe[i];if(!q->on||q->slot<=0||!far_(&q->a))continue;w32(&o,q->id);w32(&o,q->done);w8(&o,q->slot);int l=o.n;w8(&o,0);s_own(&o,q->slot);o.b[l]=o.n-l-1;if(evHead-q->evAck>evHead-f)f=q->evAck;}
  if(evHead-f>26)f=evHead-26; /* somebody who is far behind misses old events instead of holding up the others */ tellall(&o);w8(&b,mid);wf(&b,HG->time);int l=b.n;w16(&b,0);s_mid(&b);b.b[l]=b.n-l-2;b.b[l+1]=(b.n-l-2)>>8;s_rest(&b,slow,f);tellall(&b);}
static void hostin(Buf*b,int ty,const Addr*from){
  if(ty=='J'){if(r8(b)!=VERSION)return;uint32_t id=r32(b);Look l;uint8_t pa[W_POPPER];rn(b,&l,sizeof l);rn(b,pa,W_POPPER);if(b->bad)return;clean(&l);for(int i=0;i<W_POPPER;i++)pa[i]=SKIN_OK(i,pa[i]);Peer*q=0;for(int i=0;i<NPEER;i++)if(pe[i].on&&pe[i].id==id)q=&pe[i];
    int room=0;if(playing)for(int i=1;i<HG->n;i++)room+=HG->p[i].isBot;else{room=net_setup.per*2-1;for(int i=0;i<NPEER;i++)room-=pe[i].on;}
    if(!q&&room>0)for(int i=0;i<NPEER;i++)if(!pe[i].on){q=&pe[i];memset(q,0,sizeof*q);q->on=true;q->id=id;q->look=l;memcpy(q->paint,pa,W_POPPER);q->slot=-1;q->a=*from;q->last=now;if(playing){seat(HG,q,false);if(q->slot<0){q->on=false;q=0;}}break;}
    Buf o=pk(q?'W':'F');w32(&o,id);out(&o,from);return;}
  Peer*q=0;for(int i=0;i<NPEER;i++)if(pe[i].on&&same(&pe[i].a,from))q=&pe[i];
  if(ty=='K'||ty=='C'){uint32_t id=r32(b);if(b->bad)return;if(!q)for(int i=0;i<NPEER;i++)if(pe[i].on&&pe[i].id==id){q=&pe[i];q->a=*from;}if(!q||q->id!=id)return;q->last=now;if(far_(from))q->a=*from;}
  if(!q)return;if(ty=='Q'){leave(q);return;}
  if(ty=='C'&&playing&&q->slot>0){int m=r8(b);uint32_t ev=r32(b);int ra=r8(b);float view=rf(b);uint32_t last=r32(b);int n=r8(b);if(b->bad||m!=mid)return;if(ev-q->evAck<=evHead-q->evAck)q->evAck=ev;q->rosAck=ra;if(last-q->got>600&&last!=q->got&&(int32_t)(last-q->got)<0)return;
    for(int i=0;i<n;i++){Cmd c;c.seq=last-n+1+i;c.dt=r8(b);c.want=r8(b);c.buy=r8(b);c.buttons=r8(b);c.mx=r8(b);c.mz=r8(b);c.yaw=r16(b);c.pitch=r16(b);if(b->bad)return;if((int32_t)(c.seq-q->got)<=0)continue;if(c.dt>50)c.dt=50;if(c.want!=255&&c.want>=W_COUNT)c.want=255;if(c.buy>=BUY_COUNT&&(c.buy<BUY_CALL||c.buy>=BUY_CALL+NCALL))c.buy=0;if(c.seq-q->done>60)q->done=c.seq-60;q->q[c.seq%64]=c;}
#ifdef NETSTATS
    st_rx();
#endif
    if((int32_t)(last-q->got)>0){q->got=last;q->view=view;}}}
static void hostrun(void){
  for(int i=0;i<NPEER;i++)if(pe[i].on&&now-pe[i].last>8)leave(&pe[i]);
  if(playing){if(now-snapT>.048f){snapT=now;static int c;c++;bool ro=false,any=false;for(int i=0;i<NPEER;i++)if(pe[i].on&&pe[i].slot>0){Peer*q=&pe[i];if(far_(&q->a)){any=true;ro|=q->rosAck!=(rosVer&255);continue;}if(q->rosAck!=(rosVer&255)&&(c+i)%4==0){Buf b=pk('R');w32(&b,++pseq);w8(&b,mid);w8(&b,rosVer);w8(&b,HG->n);for(int k=0;k<HG->n;k++)wn(&b,&HG->p[k].look,sizeof(Look));out(&b,&q->a);}snapshot(q,(c+i)%4==0);}
    if(any&&!(c&1)){if(ro&&c%8==4){Buf b=pk('R');w32(&b,++pseq);w8(&b,mid);w8(&b,rosVer);w8(&b,HG->n);for(int k=0;k<HG->n;k++)wn(&b,&HG->p[k].look,sizeof(Look));tellall(&b);}snapall(c%8==0);}}}
  else if(now-snapT>.25f){snapT=now;Buf b=pk('L');w32(&b,++pseq);char nm[8][12];int n=net_names(nm);w8(&b,n);for(int i=0;i<n;i++)wn(&b,nm[i],12);wn(&b,&net_setup,sizeof net_setup);for(int i=0;i<NPEER;i++)if(pe[i].on&&!far_(&pe[i].a))out(&b,&pe[i].a);tellall(&b);}}
// ---------------------------------------------------------------- the guest
typedef struct{float t;V3 p;float yaw,pitch,crouch;}Samp;static Samp ring[MAXP][16];static int rn_[MAXP];
static Cmd pend[128];static uint32_t cseq,cack,evNext;static int buyq,cmid,cslot,cros,lastMid=-1;static float off,rtime,dtrem;static bool synced,rounded;static V3 err;static Event evq[128];static int nevq;static Look roster[MAXP];static int rosN;static bool rosNew;
static struct{bool fresh;V3 pos,vel;float nf,rl,sw,ki,cr,bl,us,sp,hp,ar;int money,pb,am[W_POPPER],re[W_POPPER],na[3],cur,pri,pis;uint8_t sk[W_POPPER];bool alive,ground,kit,scoped;}own;static Game CG;static bool haveCG;float net_worst;int net_fix;
static int mp(int i){return i==cslot?0:i==0?cslot:i;}static int mps(int i){i=(int8_t)i;return i<0?i:mp(i);}
void net_buy(int item){buyq=item;}V3 net_smooth(void){return net_mode==NET_GUEST?err:v3(0,0,0);}
static void snapin(Buf*b){uint32_t s=r32(b);if((int32_t)(s-pseq)<=0)return;int m=r8(b);float t=rf(b);uint32_t ack=r32(b);int slot=r8(b),ph=r8(b),rd=r8(b);if(b->bad||slot>=MAXP)return;Game*g=&CG;
  if(m!=lastMid||!haveCG){memset(g,0,sizeof*g);g->client=true;g->carrier=-1;memset(rn_,0,sizeof rn_);cseq=cack=ack;evNext=0;synced=false;nevq=0;err=v3(0,0,0);cros=-1;lastMid=m;haveCG=true;buyq=0;for(int i=0;i<MAXP;i++)g->p[i].target=-1;}
  pseq=s;
#ifdef NETSTATS
  st_rx();if((int32_t)(ack-cack)>0)st_ack(ack);
#endif
  cmid=m;cslot=slot;rounded|=rd!=g->round;if(rd!=g->round)for(int i=0;i<MAXP;i++)rn_[i]=0;g->phase=ph;g->round=rd;g->score[0]=r8(b);g->score[1]=r8(b);g->winner=r8(b);g->reason=r8(b);g->matchWinner=r8(b);g->firstTo=r8(b);g->n=r8(b);if(g->n>MAXP||g->n<2)return;int sw=r8(b);if(!(g->swapped==2&&sw==1))g->swapped=sw;
  g->clock=rf(b);g->kegT=rf(b);g->beep=rf(b);int f=r8(b);g->planted=f&1;g->defused=f>>1&1;g->kegDown=f>>2&1;g->plantSite=r8(b)&1;g->carrier=mps(r8(b));g->keg=rv(b);int rv_=r8(b);if(cros!=rv_)cros=cros;(void)rv_;
  float d=t-now-off;if(!synced||fabsf(d)>.3f){off=t-now;synced=true;}else off+=d*(d>0?.10f:.04f);
  for(int k=0;k<g->n;k++){Player*p=&g->p[mp(k)];p->band=k/2%NBAND;int fl=r8(b);V3 pos=rv(b);float yaw=r16(b)/A16,pi=(int8_t)r8(b)/80.f;p->hp=r8(b);p->armor=r8(b);bool was=p->alive;p->alive=fl&1;p->ground=fl>>1&1;p->isBot=fl>>2&1;p->team=fl>>3&1;p->scoped=fl>>4&1;p->kit=fl>>5&1;int cur=(int8_t)r8(b),pr=r8(b),ps=r8(b),sk=r8(b);if(cur<0||cur>=W_COUNT)cur=0;if(pr>=W_POPPER)pr=0;if(ps>=W_POPPER)ps=0;float cr=r8(b)/200.f,ki=r8(b)/1000.f;p->kills=r8(b);p->deaths=r8(b);int tg=mps(r8(b));p->target=tg>=MAXP?-1:tg;float ut=r8(b)/20.f;
    if(was&&!p->alive)p->deadT=0;if(k==slot){own.cur=cur;own.pri=pr;own.pis=ps;own.alive=p->alive;own.ground=p->ground;own.kit=p->kit;own.scoped=p->scoped;continue;}
    p->cur=cur;p->primary=pr;p->pistol=ps;if(cur<W_POPPER)p->skin[cur]=SKIN_OK(cur,sk);p->kick=ki;p->useT=ut;Samp*q=&ring[mp(k)][rn_[mp(k)]++%16];*q=(Samp){t,pos,yaw,pi,cr};}
  own.pos.x=rf(b);own.pos.y=rf(b);own.pos.z=rf(b);own.vel.x=rf(b);own.vel.y=rf(b);own.vel.z=rf(b);own.nf=rf(b);own.rl=rf(b);own.sw=rf(b);own.ki=rf(b);own.cr=rf(b);own.bl=rf(b);own.us=rf(b);own.sp=rf(b);own.hp=rf(b);own.ar=rf(b);own.money=(uint16_t)r16(b);own.pb=r8(b);for(int i=0;i<W_POPPER;i++){own.am[i]=r8(b);own.re[i]=r8(b);int s_=r8(b);own.sk[i]=SKIN_OK(i,s_);}for(int i=0;i<3;i++)own.na[i]=r8(b);if(b->bad)return;own.fresh=true;cack=ack;
  for(int i=0;i<16;i++)g->nade[i].on=false;int n=r8(b);while(n-->0&&!b->bad){int i=r8(b)&15;int ty=r8(b);g->nade[i].type=ty<W_COUNT?ty:W_POPPER;g->nade[i].pos=rv(b);g->nade[i].vel=rv(b);g->nade[i].on=true;}
  for(int i=0;i<6;i++)g->smoke[i].on=false;n=r8(b);while(n-->0&&!b->bad){int i=r8(b)%6;g->smoke[i].t=rf(b);g->smoke[i].pos=rv(b);g->smoke[i].on=true;}
  if(r8(b)){for(int i=0;i<16;i++)g->drop[i].on=false;n=r8(b);while(n-->0&&!b->bad){Drop*q=&g->drop[r8(b)&15];q->w=r8(b)%W_COUNT;q->skin=r8(b)%NSKIN;q->pos=rv(b);q->on=true;}
    for(int i=0;i<NCHICK;i++){Chick*c=&g->chick[i];int fl_=r8(b);V3 p=rv(b);float y=(int8_t)r8(b)/40.f;bool g0=c->gone>0;c->gone=fl_&1;c->panic=fl_>>1&1;c->wait=fl_>>2&1;c->col=fl_>>3&3;if(g0||len(sub(p,c->pos))>2.5f)c->pos=p;c->hit=p;c->yawto=y;}}
  uint32_t ef=r32(b);n=r8(b);if(evNext==0||(int32_t)(ef-evNext)>0)evNext=ef;
  for(int i=0;i<n;i++){Event e;memset(&e,0,sizeof e);e.type=r8(b);e.a=(int8_t)r8(b);e.b=(int8_t)r8(b);int w=r8(b);e.w=w&31;e.x=w>>5&1;e.p=rv(b);if(e.type==EV_IMPACT){static const V3 N6[6]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};e.q=N6[r8(b)%6];}else if(e.type==EV_SHOT||e.type==EV_HIT)e.q=rv(b);if(b->bad)return;if((int32_t)(ef+i-evNext)<0)continue;evNext=ef+i+1;
    int y=e.type;if(y==EV_SHOT||y==EV_STEP||y==EV_RELOAD||y==EV_PLANT||y==EV_DEFUSE||y==EV_EMPTY||y==EV_SWAP||y==EV_BUY||y==EV_IMPACT||y==EV_KEG||y==EV_HIT||y==EV_KILL||y==EV_POP||y==EV_SMOKE||y==EV_FLASH||y==EV_CALL)e.a=e.a<0?e.a:mp(e.a);if(y==EV_HIT||y==EV_KILL)e.b=mp(e.b);
    if(e.a>=MAXP||(y==EV_KILL||y==EV_HIT?(e.b<0||e.b>=MAXP):0)||e.w>=BUY_COUNT||y>EV_CALL)continue;
    bool mine=e.a==0&&(y==EV_SHOT||y==EV_STEP||y==EV_RELOAD||y==EV_EMPTY||y==EV_SWAP||y==EV_IMPACT||((y==EV_PLANT||y==EV_DEFUSE)&&!e.b));if(mine)continue; // this console already showed those
    if(y==EV_WIN||y==EV_LOSE)e.type=e.a==g->p[0].team?EV_WIN:EV_LOSE;
    if(nevq<128)evq[nevq++]=e;}}
static void guestin(Buf*b,int ty,const Addr*from){
  if(!joined){if(ty=='F'&&r32(b)==myid&&!b->bad){fail("That match is full.");return;}if(ty=='W'&&r32(b)==myid&&!b->bad){joined=true;srv=*from;lastRx=now;net_state=NS_LOBBY;haveCG=false;lastMid=-1;for(int i=0;i<NB;i++)if(i+1!=(far_(from)?from->sin_zero[0]:0)){if(br[i].s>=0)close(br[i].s);br[i].s=-1;br[i].st=0;br[i].ip=0;}}return;}
  if(!same(from,&srv))return;lastRx=now;if(ty=='Q'){fail("The host closed the match.");return;}
  if(ty=='L'){uint32_t s=r32(b);if((int32_t)(s-pseq)<=0)return;int n=r8(b);if(n>8)return;char nm[8][12];rn(b,nm,n*12);NetSetup ns;rn(b,&ns,sizeof ns);if(b->bad)return;pseq=s;for(int i=0;i<n;i++)nm[i][11]=0;memcpy(names,nm,sizeof nm);nnames=n;net_setup=ns;net_state=NS_LOBBY;}
  if(ty=='R'){r32(b);int m=r8(b),v=r8(b),n=r8(b);if(m!=lastMid||n>MAXP)return;Look l[MAXP];rn(b,l,n*sizeof(Look));if(b->bad)return;for(int i=0;i<n;i++){int k=l[i].kind;clean(&l[i]);l[i].kind=k<NKIND?k:0;}memcpy(roster,l,sizeof l);rosN=n;cros=v;rosNew=true;}
  if(ty=='O'||ty=='A'){static Buf all,one;static uint32_t so,sa;static int ms;if(ty=='O'){uint32_t q=r32(b);int m=r8(b),n=r8(b);while(n-->0&&!b->bad){uint32_t id=r32(b);int at=b->r,l;r32(b);r8(b);l=r8(b);if(b->bad||b->r+l>b->n)return;if(id==myid){one.n=0;wn(&one,b->b+at,5);wn(&one,b->b+at+6,l);so=q;ms=m;break;}b->r+=l;}if(so!=q)return;}else{all=*b;sa=r32(b);}
    if(so!=sa||!all.n||one.n<6)return;Buf c;c.n=c.r=0;c.bad=false;b=&all;int at=b->r=all.r;sa=r32(b);int m=r8(b);r32(b);int l=(uint16_t)r16(b);if(b->bad||m!=ms||b->r+l>b->n)return; // put together as if it had been said to this guest alone
    wn(&c,b->b+at,9);wn(&c,one.b,5);wn(&c,b->b+b->r,l);wn(&c,one.b+5,one.n-5);wn(&c,b->b+b->r+l,b->n-b->r-l);so=sa-1;all.n=0;snapin(&c);if(haveCG)net_state=NS_GAME;return;}
  if(ty=='S'){snapin(b);if(haveCG)net_state=NS_GAME;}}
static void guestrun(void){
  if(!joined){if(now-punchT>.2f){punchT=now;Buf j=pk('J');w8(&j,VERSION);w32(&j,myid);wn(&j,&myLook,sizeof(Look));wn(&j,myPaint,W_POPPER);static int c;c++;if(c%4==0&&net_meeting()){Addr a=mkaddr(1,0);out(&j,&a);}
    bool lan=true;
#ifdef NETSIM
    if(getenv("NET_NOLAN"))lan=false;
#endif
#ifdef NETSTATS
    if(net_nolan)lan=false;
#endif
    if(c%4==1&&lan){Addr a=mkaddr(0xffffffff,htons(PORT));out(&j,&a);if(lanip){uint32_t h=(ntohl(lanip)&0xffffff00)|255;a=mkaddr(htonl(h),htons(PORT));out(&j,&a);}}}
    if(now-stateT>25){fail(net_meeting()?"No match with that code. Check it with your friend.":"Couldn't reach the internet. Check the Wi-Fi.");}return;}
  if(now-lastRx>8){fail("The connection to the host was lost.");return;}
  if(net_state!=NS_GAME&&now-sendT>.25f){sendT=now;Buf b=pk('K');w32(&b,myid);out(&b,&srv);}}
void net_client(Game*g,Input*in,float dt){if(!haveCG)return;g->nev=0;
  // take over the newest picture of the match, but keep what only this console knows
  Look me=myLook;if(rounded){err=v3(0,0,0);}
  Player keep[MAXP];memcpy(keep,g->p,sizeof keep);Feed fd[5];memcpy(fd,g->feed,sizeof fd);float tm=g->time;bool was=g->client;Chick ck[NCHICK];memcpy(ck,g->chick,sizeof ck);Nade nd[16];memcpy(nd,g->nade,sizeof nd);int sw=g->swapped;static uint32_t lastp;bool news=lastp!=pseq;lastp=pseq;*g=CG;g->human=0;g->client=true;if(was&&sw==2&&g->swapped==1&&!rounded)g->swapped=2;else if(was&&sw==2)g->swapped=2;
  rtime=now+off-(far_(&srv)?.24f:.11f);g->time=was&&now+off<tm&&tm-(now+off)<.5f?tm:now+off;if(was)memcpy(g->feed,fd,sizeof fd);if(g->phase!=PH_PLANTED&&g->phase!=PH_MATCH)CG.clock-=dt;if(g->phase==PH_PLANTED)CG.kegT-=dt;CG.beep-=dt;if(CG.clock<0)CG.clock=0;
  if(rosNew){for(int i=0;i<rosN;i++)CG.p[mp(i)].look=roster[i];rosNew=false;}
  for(int i=0;i<g->n;i++){Player*p=&g->p[i],*k=&keep[i];p->look=i?CG.p[i].look:me;if(!p->look.name[0])strcpy(p->look.name,"...");if(was){p->flash=k->flash;p->hurt=k->hurt;p->hurtDir=k->hurtDir;p->deadT=p->alive?0:k->deadT+dt;p->walk=k->walk;p->step=k->step;}if(i==0)continue;
    p->flash=fmaxf(0,p->flash-dt*14);int n=rn_[i];if(!n)continue;Samp*a=&ring[i][(n-1)%16],*c=a;for(int s=1;s<=(n<15?n:15);s++){c=&ring[i][(n-s)%16];if(c->t<=rtime)break;a=c;}
    float u=a->t>c->t?clampf((rtime-c->t)/(a->t-c->t),0,1):0;V3 d=sub(a->p,c->p);if(len(d)>3)u=1;p->pos=add(c->p,mul(d,u));p->yaw=c->yaw+wrapa(a->yaw-c->yaw)*u;p->pitch=c->pitch+(a->pitch-c->pitch)*u;p->crouch=c->crouch+(a->crouch-c->crouch)*u;if(a->t>c->t)p->vel=mul(d,1/(a->t-c->t));else p->vel=v3(0,0,0);float hs=sqrtf(p->vel.x*p->vel.x+p->vel.z*p->vel.z);if(p->ground&&hs>.4f&&hs<8)p->walk+=hs*dt*2.6f;}
  for(int i=0;i<NCHICK;i++){Chick*c=&g->chick[i];if(was&&ck[i].gone<=0&&c->gone<=0&&len(sub(c->hit,ck[i].pos))<2.5f){V3 d=sub(c->hit,ck[i].pos);float s=fminf(1,dt*6);c->pos=add(ck[i].pos,mul(d,s));c->yaw=ck[i].yaw+wrapa(c->yawto-ck[i].yaw)*fminf(1,dt*8);c->walk=ck[i].walk+len(d)*s*13;}else{c->pos=c->hit;c->yaw=c->yawto;}CG.chick[i].pos=c->hit;}
  for(int i=0;i<16;i++)if(g->nade[i].on&&was&&nd[i].on&&len(sub(nd[i].pos,g->nade[i].pos))<3){V3 t=g->nade[i].pos;g->nade[i].pos=add(nd[i].pos,mul(sub(t,nd[i].pos),fminf(1,dt*14)));CG.nade[i].pos=add(CG.nade[i].pos,mul(CG.nade[i].vel,dt));CG.nade[i].vel.y-=15*dt;if(CG.nade[i].pos.y<.05f)CG.nade[i].pos.y=.05f;}
  // my own player: start from what the host confirmed, then replay the commands it hasn't seen
  Player*p=&g->p[0];V3 before=keep[0].pos;
  if(own.fresh&&(news||!was)){own.fresh=false;if(was){Player t=*p;*p=keep[0];p->look=t.look;p->team=t.team;p->kills=t.kills;p->deaths=t.deaths;p->flash=t.flash;p->hurt=t.hurt;p->deadT=t.deadT;}p->pos=own.pos;p->vel=own.vel;p->nextFire=own.nf;p->reload=own.rl;p->swap=own.sw;p->kick=own.ki;p->crouch=own.cr;p->blind=own.bl;p->useT=own.us;p->hp=own.hp;p->armor=own.ar;p->money=own.money;p->prevButtons=own.pb;for(int i=0;i<W_POPPER;i++){p->ammo[i]=own.am[i];p->res[i]=own.re[i];p->skin[i]=own.sk[i];}for(int i=0;i<3;i++)p->nades[i]=own.na[i];p->cur=own.cur;p->primary=own.pri;p->pistol=own.pis;p->alive=own.alive;p->ground=own.ground;p->kit=own.kit;p->scoped=own.scoped;
    p->yaw=was?keep[0].yaw:p->yaw;p->pitch=was?keep[0].pitch:0;if(rounded||!was){p->yaw=p->team==RUSTLER?-PI/2:PI/2;p->pitch=0;in->yaw=p->yaw;in->pitch=0;cack=cseq;}
    float fl=p->flash,st=p->step,wk=p->walk;for(uint32_t s=cack+1;(int32_t)(s-cseq)<=0;s++){Cmd*c=&pend[s%128];if(c->seq!=s)continue;Input ci=cin(c);game_act(g,0,&ci,c->dt*.001f,true);}p->flash=fl;p->step=st;p->walk=wk;
    if(was&&!rounded){V3 e=sub(before,p->pos);float l=len(e);if(l>net_worst&&l<20)net_worst=l;if(l>.02f)net_fix++;if(l<1.5f)err=add(err,e);else err=v3(0,0,0);if(len(err)>1.5f)err=v3(0,0,0);}}
  else if(was){Player t=*p;*p=keep[0];p->team=t.team;p->kills=t.kills;p->deaths=t.deaths;if(!p->alive)p->deadT=keep[0].deadT+dt;}
  rounded=false;err=mul(err,fmaxf(0,1-dt*10));
  // this frame's command
  dtrem+=dt;int ms=dtrem*1000;if(ms>50){ms=50;dtrem=.05f;}if(ms>0){dtrem-=ms*.001f;if(dtrem<0)dtrem=0;Cmd c={++cseq,(uint8_t)ms,(uint8_t)(in->want<0?255:in->want),(uint8_t)buyq,(uint8_t)in->buttons,(int8_t)(clampf(in->mx,-1,1)*100),(int8_t)(clampf(in->mz,-1,1)*100),(int16_t)(wrapa(in->yaw)*A16),(int16_t)(clampf(in->pitch,-1.45f,1.45f)*A16)};buyq=0;pend[cseq%128]=c;
#ifdef NETSTATS
    stSent[cseq%128]=now;
#endif
    Input ci=cin(&c);if(g->phase!=PH_MATCH)game_act(g,0,&ci,ms*.001f,false);}
  int humans=0;for(int i=0;i<g->n;i++)humans+=!g->p[i].isBot;if(now-sendT>(far_(&srv)?humans>4?.083f:.062f:.030f)){sendT=now;Buf b=pk('C');w32(&b,myid);w8(&b,cmid);w32(&b,evNext);w8(&b,cros);wf(&b,rtime);w32(&b,cseq);int n=cseq-cack;if(n>40)n=40;if(n<0)n=0;w8(&b,n);for(int i=0;i<n;i++)wcmd(&b,&pend[(cseq-n+1+i)%128]);out(&b,&srv);}
  for(int i=0;i<nevq&&g->nev<MAXEV;i++){Event*e=&evq[i];g->ev[g->nev++]=*e;if(e->type==EV_KILL){for(int k=4;k>0;k--)g->feed[k]=g->feed[k-1];g->feed[0]=(Feed){e->a,e->b,e->w,e->x,g->time};}if(e->type==EV_HIT&&e->b==0){p->hurt=1;p->hurtDir=sub(e->q,p->pos);}if(e->type==EV_SHOT&&e->a>0)g->p[e->a].flash=1;}nevq=0;}
// ---------------------------------------------------------------- every frame
static void arrive(const uint8_t*m,int n,int via){static Buf b;if(n>SEALMAX)return;n=unseal(m,n,b.b);if(n<9||n>1400)return;uint32_t id;memcpy(&id,b.b,4);if(memcmp(b.b+4,tag,4))return;b.n=n;b.r=9;b.bad=false;int ty=b.b[8];
  Addr a=mkaddr(id,0);a.sin_zero[0]=via;if(net_mode==NET_HOST)hostin(&b,ty,&a);else guestin(&b,ty,&a);}
void net_poll(float dt){now+=dt;
#ifdef NETSIM
  if(us>=0)simpump();
#endif
  if(!net_mode||net_state==NS_FAIL)return;
  if(net_state==NS_START){ // one slow thing per frame, so the screen can say what is going on
    if(resolving==-1){resolving=0;return;}if(resolving==0){if(!opensock())return;if(net_mode!=NET_FIND)setcode();servers();resolving=1;return;}
    int i=resolving-1;if(i<NB&&br[i].host[0])br[i].ip=lookup(br[i].host);resolving++;if(resolving>NB){net_state=net_mode==NET_HOST?NS_LOBBY:NS_WAIT;stateT=now;}return;}
  static float retry;static int which;if(now<retry)retry=0;if(!playing&&!joined&&!net_meeting()&&now-retry>5){retry=now;which=(which+1)%NB;if(br[which].host[0]&&!br[which].ip)br[which].ip=lookup(br[which].host);}
  for(int i=0;i<NB&&us>=0;i++)brun(&br[i]);if(us<0)return;if(net_mode==NET_FIND){roomrun();return;}if(net_mode==NET_HOST)lobby();
  for(int k=0;k<200&&us>=0;k++){Buf b;Addr a;socklen_t l=sizeof a;int n=recvfrom(us,b.b,sizeof b.b,0,(struct sockaddr*)&a,&l);if(n<=0)break;b.n=n;b.r=0;b.bad=false;if(!a.sin_port||(lanip&&((a.sin_addr.s_addr^lanip)&0xffff)))continue; // only the home network may talk to us directly
    if(n<5||memcmp(b.b,tag,4))continue;b.r=5;if(net_mode==NET_HOST)hostin(&b,b.b[4],&a);else guestin(&b,b.b[4],&a);}
  if(us<0)return;if(net_mode==NET_HOST)hostrun();else guestrun();}
