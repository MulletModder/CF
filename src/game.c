// FIZZKEG game rules, movement, shooting and bots. No console code in here, so it also runs on a PC for testing.
#include "game.h"
#include "mapdata.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
const WeaponDef WD[W_COUNT]={
//  name       what              price rew dmg mag res pel auto team delay reload spread kick pierce speed falloff
 {"Wrench","melee",                0,900, 45, 0,  0, 1,1,-1, .55f,0,    0,     0,   .85f,5.1f,0},
 {"Glock 17","starter pistol",         150,300, 27,17, 51, 1,0,-1, .16f,1.8f,.010f,.010f,.50f,5.0f,.75f},
 {"S&W 686","heavy revolver",       650,300, 56, 7, 28, 1,0,-1, .32f,2.1f,.011f,.045f,.85f,4.9f,.85f},
 {"MP5K","light SMG",          1300,500, 25,30, 90, 1,1,-1, .082f,2.2f,.020f,.010f,.58f,4.9f,.65f},
 {"Rem. 870","pump shotgun",   1500,800, 21, 6, 30, 9,0,-1, .70f,2.6f,.050f,.060f,.65f,4.7f,.42f},
 {"AK-47","insurgent rifle",     2600,300, 35,30, 90, 1,1, 0, .104f,2.4f,.010f,.017f,.78f,4.5f,.93f},
 {"M4A1","infidel rifle",       2900,300, 31,30, 90, 1,1, 1, .096f,2.7f,.008f,.013f,.72f,4.5f,.94f},
 {"M24","sniper rifle",          4300,150,112, 5, 25, 1,0,-1,1.30f,3.2f,.070f,.080f,.95f,4.1f,1},
 {"MK3A2","blast grenade",           300,300, 95, 1,  0, 1,0,-1, .80f,0,0,0,.6f,4.9f,1},
 {"M18","smoke grenade",           300,300,  0, 1,  0, 1,0,-1, .80f,0,0,0,0,4.9f,1},
 {"M84","flashbang",           200,300,  0, 1,  0, 1,0,-1, .80f,0,0,0,0,4.9f,1}};
const char*BOTN[16]={"Biscuit","Olga","Tuck","Mabel","Ringo","Dot","Hank","Pickle","Suds","Greta","Moss","Juno","Barney","Fern","Clem","Yuki"};
Box*boxes; int nboxes;
#define RAD .33f
#define GRAV 15.f
static float rnd(Game*g){g->rng=g->rng*1664525u+1013904223u;return (g->rng>>8)/16777216.f;}
static float rs(Game*g){return rnd(g)*2-1;}
static float wrap(float a){while(a>PI)a-=2*PI;while(a<-PI)a+=2*PI;return a;}
V3 fwd(float y,float p){float c=cosf(p);return v3(-sinf(y)*c,sinf(p),-cosf(y)*c);}
float eye_h(const Player*p){return 1.42f+height_off(&p->look)-.45f*p->crouch;}
const char*pname(Game*g,int i){return i<0?"":g->p[i].look.name;}
static Event*emit(Game*g,int t,int a,int b,int w,V3 p,V3 q){if(g->nev>=MAXEV)return 0;Event*e=&g->ev[g->nev++];e->type=t;e->a=a;e->b=b;e->w=w;e->p=p;e->q=q;e->x=0;return e;}
int in_pad(V3 p){for(int i=0;i<2;i++)if(p.x>PADS[i][0]&&p.x<PADS[i][2]&&p.z>PADS[i][1]&&p.z<PADS[i][3]&&fabsf(p.y-PADS[i][4])<.6f)return i;return -1;}
static V3 padc(int i){return v3((PADS[i][0]+PADS[i][2])/2,PADS[i][4],(PADS[i][1]+PADS[i][3])/2);}
int alive_n(Game*g,int t){int n=0;for(int i=0;i<g->n;i++)n+=g->p[i].alive&&g->p[i].team==t;return n;}
float item_price(int i){return i<W_COUNT?WD[i].price:i==BUY_ARMOR?700:400;}
// ---------------------------------------------------------------- world queries
float ray_world(V3 o,V3 d,float max,V3*n){
  float ox[3]={o.x,o.y,o.z},dx[3]={d.x,d.y,d.z},iv[3];for(int k=0;k<3;k++)iv[k]=fabsf(dx[k])<1e-7f?1e7f:1/dx[k];
  float best=max;int ax=1,bi=-1;
  for(int i=0;i<nboxes;i++){float n0=0,f=best;int a=-1;const Box*b=&boxes[i];
    for(int k=0;k<3;k++){float t0=(b->a[k]-ox[k])*iv[k],t1=(b->b[k]-ox[k])*iv[k];if(t0>t1){float t=t0;t0=t1;t1=t;}if(t0>n0){n0=t0;a=k;}if(t1<f)f=t1;if(n0>f)break;}
    if(n0<=f&&a>=0&&n0<best){best=n0;ax=a;bi=i;}}
  if(d.y<0){float t=-o.y/d.y;if(t>=0&&t<best){best=t;ax=1;bi=0;}}
  if(n&&bi>=0)*n=v3(ax==0?(d.x>0?-1:1):0,ax==1?(d.y>0?-1:1):0,ax==2?(d.z>0?-1:1):0);
  return best;}
bool los(Game*g,V3 a,V3 b,bool sm){V3 d=sub(b,a);float l=len(d);d=mul(d,1/(l+1e-6f));
  if(sm)for(int i=0;i<6;i++)if(g->smoke[i].on&&g->smoke[i].t<14.5f){V3 c=sub(g->smoke[i].pos,a);float t=clampf(dot(c,d),0,l);if(len(sub(c,mul(d,t)))<2.1f)return false;}
  return ray_world(a,d,l,0)>=l-.02f;}
static bool overlap(V3 p,float h,float r){for(int i=0;i<nboxes;i++){const Box*b=&boxes[i];if(p.x+r>b->a[0]&&p.x-r<b->b[0]&&p.z+r>b->a[2]&&p.z-r<b->b[2]&&p.y+h>b->a[1]&&p.y+.001f<b->b[1])return true;}return false;}
static float floor_at(V3 p,float r,float from){float y=0;for(int i=0;i<nboxes;i++){const Box*b=&boxes[i];if(p.x+r>b->a[0]&&p.x-r<b->b[0]&&p.z+r>b->a[2]&&p.z-r<b->b[2]&&b->b[1]<=from&&b->b[1]>y)y=b->b[1];}return y;}
static float height(const Player*p){return 1.68f-.5f*p->crouch;}
static void move(Player*p,float dt){
  float h=height(p);V3 d=mul(p->vel,dt);
  for(int ax=0;ax<2;ax++){V3 q=p->pos;if(ax==0)q.x+=d.x;else q.z+=d.z;
    if(!overlap(q,h,RAD)){p->pos=q;continue;}
    float f=floor_at(q,RAD,p->pos.y+.46f);V3 u=q;u.y=f; // walk up small steps
    if(p->ground&&f>p->pos.y&&!overlap(u,h,RAD)){p->pos=u;continue;}
    if(ax==0)p->vel.x=0;else p->vel.z=0;}
  p->vel.y-=GRAV*dt;float ny=p->pos.y+p->vel.y*dt;
  float f=floor_at(p->pos,RAD,p->pos.y+.01f);
  if(p->vel.y<=0&&(ny<=f||(p->ground&&p->pos.y-f<.42f))){p->pos.y=f;p->vel.y=0;p->ground=true;}
  else{V3 q=p->pos;q.y=ny;if(p->vel.y>0&&overlap(q,h,RAD))p->vel.y=0;else p->pos.y=ny;p->ground=false;}}
// ---------------------------------------------------------------- navigation: 1 m cells, A*
#define NW 64
#define NH 48
#define NC (NW*NH)
static float navy[NC];static uint8_t navok[NC],navl[NC];
static V3 cellp(int c){return v3(c%NW+.5f,navy[c],c/NW+.5f);}
bool nav_walk(int c,int r){return navok[r*NW+c]&&navl[r*NW+c];}
static const int DX[8]={1,-1,0,0,1,1,-1,-1},DZ[8]={0,0,1,-1,1,-1,1,-1};
static bool linkc(int a,int k){int x=a%NW+DX[k],z=a/NW+DZ[k];if(x<0||z<0||x>=NW||z>=NH)return false;int b=z*NW+x;if(!navok[b])return false;float dh=navy[b]-navy[a];if(dh>.62f||dh<-1.7f)return false;
  if(k>3){int c=(a/NW)*NW+x,d=z*NW+a%NW;if(!navok[c]||!navok[d]||fabsf(navy[c]-navy[a])>.3f||fabsf(navy[d]-navy[a])>.3f||fabsf(dh)>.3f)return false;}
  else if(fabsf(dh)>.05f){V3 m=cellp(a),n=cellp(b);for(int s=1;s<4;s++){V3 q=add(mul(m,1-s*.25f),mul(n,s*.25f));q.y=floor_at(q,.2f,(m.y>n.y?m.y:n.y)+.1f);if(overlap(q,1.6f,.3f)&&0)return false;}}
  return true;}
void nav_build(void){
  for(int i=0;i<NC;i++){V3 p=v3(i%NW+.5f,0,i/NW+.5f);navl[i]=0;navok[i]=0;if(MAPG[i/NW/2][i%NW/2]=='#')continue;p.y=floor_at(p,.34f,1.05f);navy[i]=p.y;navok[i]=!overlap(p,1.7f,.34f);}
  static int q[NC];int a=0,b=0;q[b++]=24*NW+7;navl[q[0]]=1;while(a<b){int c=q[a++];for(int k=0;k<8;k++)if(linkc(c,k)){int n=c+DX[k]+DZ[k]*NW;if(!navl[n]){navl[n]=1;q[b++]=n;}}}}
static int nearest(V3 p){int bx=clampf(p.x,0,NW-1),bz=clampf(p.z,0,NH-1),best=-1;float bd=1e9;for(int r=0;r<5&&best<0;r++)for(int z=bz-r;z<=bz+r;z++)for(int x=bx-r;x<=bx+r;x++){if(x<0||z<0||x>=NW||z>=NH)continue;int c=z*NW+x;if(!navok[c]||!navl[c])continue;V3 q=cellp(c);float d=len(sub(q,p))+fabsf(q.y-p.y)*2;if(d<bd){bd=d;best=c;}}return best;}
static float gc[NC];static int16_t from[NC];static uint16_t heap[NC*4];static float hk[NC*4];static int hn;static uint8_t closed[NC];
static void push(int c,float k){if(hn>=NC*4)return;int i=hn++;while(i&&hk[(i-1)/2]>k){heap[i]=heap[(i-1)/2];hk[i]=hk[(i-1)/2];i=(i-1)/2;}heap[i]=c;hk[i]=k;}
static int popm(void){int r=heap[0],c=heap[--hn];float k=hk[hn];int i=0;for(;;){int j=i*2+1;if(j>=hn)break;if(j+1<hn&&hk[j+1]<hk[j])j++;if(hk[j]>=k)break;heap[i]=heap[j];hk[i]=hk[j];i=j;}heap[i]=c;hk[i]=k;return r;}
static bool findpath(Game*g,Player*p,V3 to,int flavour){
  int s=nearest(p->pos),e=nearest(to);p->pathN=p->pathI=0;if(s<0||e<0)return false;
  static uint8_t crowd[NC];memset(crowd,0,sizeof crowd);V3 A=cellp(s),Z=cellp(e);
  for(int j=0;j<g->n;j++){Player*q=&g->p[j];if(q==p||!q->alive||!q->isBot||q->team!=p->team)continue;for(int k=q->pathI;k<q->pathN;k++){int c=q->path[k];V3 v=cellp(c);if(len(sub(v,A))<4||len(sub(v,Z))<4)continue;for(int m=0;m<5;m++){int o=c+(m==1?1:m==2?-1:m==3?NW:m==4?-NW:0);if(o>=0&&o<NC&&crowd[o]<24)crowd[o]+=m?2:3;}}}
  for(int i=0;i<NC;i++){gc[i]=1e9;closed[i]=0;}hn=0;gc[s]=0;from[s]=-1;push(s,0);V3 E=cellp(e);int guard=0;
  while(hn&&guard++<9000){int c=popm();if(c==e)break;if(closed[c])continue;closed[c]=1;
    for(int k=0;k<8;k++)if(linkc(c,k)){int n=c+DX[k]+DZ[k]*NW;if(closed[n])continue;float w=k>3?1.414f:1;
      int fr=0;for(int m=0;m<4;m++)fr+=!navok[n+(m==0?1:m==1?-1:m==2?NW:-NW)];w+=fr*.35f+crowd[n]*.12f; // keep off the walls, and off the ways team mates take
      if(flavour){uint32_t h=((c%NW)/8*73856093u)^((c/NW)/8*19349663u)^(flavour*83492791u);w*=1+((h>>7)&7)*.13f;}
      for(int j=0;j<g->n;j++)if(!g->p[j].alive&&g->p[j].team==p->team&&g->phase!=PH_BUY){V3 d=sub(g->p[j].pos,cellp(n));if(fabsf(d.x)+fabsf(d.z)<4)w+=.6f;}
      if(gc[c]+w<gc[n]){gc[n]=gc[c]+w;from[n]=c;V3 q=cellp(n);float ax=fabsf(q.x-E.x),az=fabsf(q.z-E.z);push(n,gc[n]+(ax>az?ax+.414f*az:az+.414f*ax));}}}
  if(gc[e]>1e8f)return false;int cnt=0;for(int c=e;c>=0;c=from[c])cnt++;int i=cnt-1;for(int c=e;c>=0;c=from[c],i--)if(i<160)p->path[i]=c;p->pathN=cnt<160?cnt:160;return true;}
// ---------------------------------------------------------------- items
bool have(const Player*p,int w){return w==W_SPANNER||w==p->primary||w==p->pistol||(w>=W_POPPER&&w<W_COUNT&&p->nades[w-W_POPPER]>0);}
static void sel(Game*g,int i,int w){Player*p=&g->p[i];if(w<0||w>=W_COUNT||w==p->cur||!have(p,w))return;p->cur=w;p->swap=.45f;p->reload=0;p->scoped=false;emit(g,EV_SWAP,i,0,w,p->pos,p->pos);}
int next_weapon(const Player*p,int dir){static const int order[]={W_STEADY,W_CLATTER,W_STORK,W_BARNDOOR,W_ZIPPER,W_THUMPER,W_PIP,W_SPANNER};int at=0;for(int i=0;i<8;i++)if(order[i]==p->cur)at=i;if(p->cur>=W_POPPER)at=dir>0?7:0;for(int k=0;k<8;k++){at=(at+dir+8)%8;if(have(p,order[at])&&order[at]!=0)return order[at];}return W_SPANNER;}
static void give(Player*p,int w){if(w>=W_POPPER){p->nades[w-W_POPPER]++;return;}if(w>=W_ZIPPER)p->primary=w;else p->pistol=w;p->ammo[w]=WD[w].mag;p->res[w]=WD[w].reserve;p->skin[w]=p->paint[w];}
static void drop(Game*g,Player*p,int w){if(w<=0||g->client)return;for(int i=0;i<16;i++)if(!g->drop[i].on){Drop*d=&g->drop[i];d->on=true;d->w=w;d->skin=p->skin[w];d->ammo=p->ammo[w];d->res=p->res[w];V3 f=fwd(p->yaw,0);d->pos=add(p->pos,mul(f,p->alive?.8f:0));if(overlap(d->pos,.3f,.2f))d->pos=p->pos;d->pos.y=floor_at(d->pos,.1f,d->pos.y+.3f);return;}}
static bool in_spawn(Game*g,int i){V3 q=g->p[i].pos;return g->p[i].team==RUSTLER?(q.x<11&&q.z>17&&q.z<31):(q.x>45&&q.z>21&&q.z<30);}
int can_buy(Game*g,int who,int it){Player*p=&g->p[who];
  if(!p->alive||!(g->phase==PH_BUY||(g->phase==PH_LIVE&&g->clock>85&&in_spawn(g,who))))return 1;
  if(it<W_COUNT){if(WD[it].team>=0&&WD[it].team!=p->team)return 4;if(it<W_POPPER&&have(p,it))return 2;if(it>=W_POPPER&&p->nades[it-W_POPPER]>=(it==W_GLINT?2:1))return 2;}
  if(it==BUY_ARMOR&&p->armor>=100)return 2;if(it==BUY_KIT){if(p->team!=WARDEN)return 4;if(p->kit)return 2;}
  return p->money<item_price(it)?3:0;}
bool game_buy(Game*g,int who,int it){if(it<1||it>=BUY_COUNT||can_buy(g,who,it))return false;Player*p=&g->p[who];p->money-=item_price(it);
  if(it==BUY_ARMOR)p->armor=100;else if(it==BUY_KIT)p->kit=true;else{if(it>=W_ZIPPER&&it<W_POPPER&&p->primary)drop(g,p,p->primary);give(p,it);if(it<W_POPPER){p->cur=-1;sel(g,who,it);}}
  emit(g,EV_BUY,who,0,it,p->pos,p->pos);return true;}
static void botbuy(Game*g,int i){Player*p=&g->p[i];int rifle=p->team==RUSTLER?W_CLATTER:W_STEADY;bool eco=p->money<2000&&g->round%7!=0&&rnd(g)<.6f;
  if(!p->primary&&!eco){float r=rnd(g);if(p->money>=5000&&r<.25f)game_buy(g,i,W_STORK);else if(p->money>=item_price(rifle)+300)game_buy(g,i,rifle);else if(r<.3f)game_buy(g,i,W_BARNDOOR);else game_buy(g,i,W_ZIPPER);}
  if(p->armor<60&&(p->money>=700))game_buy(g,i,BUY_ARMOR);if(!p->primary&&p->money>650&&rnd(g)<.5f&&p->pistol==W_PIP)game_buy(g,i,W_THUMPER);
  if(p->money>900){if(rnd(g)<.6f)game_buy(g,i,W_POPPER);if(rnd(g)<.5f)game_buy(g,i,W_FOGGER);if(rnd(g)<.5f)game_buy(g,i,W_GLINT);}
  if(p->team==WARDEN&&p->money>400&&rnd(g)<.7f)game_buy(g,i,BUY_KIT);sel(g,i,p->primary?p->primary:p->pistol);}
// ---------------------------------------------------------------- damage
static void end_round(Game*g,int win,int why){if(g->phase>=PH_END)return;g->phase=PH_END;g->clock=5.5f;g->winner=win;g->reason=why;g->score[win]++;int lose=!win;g->loss[lose]++;g->loss[win]=0;int c=1300+450*(g->loss[lose]-1);if(c>3100)c=3100;
  for(int i=0;i<g->n;i++){Player*p=&g->p[i];p->money+=p->team==win?3000:c;if(p->money>12000)p->money=12000;}
  emit(g,EV_ROUND,win,why,0,v3(0,0,0),v3(0,0,0));}
static void hurt(Game*g,int v,int by,float dmg,int w,bool head,V3 from){if(g->client)return;Player*p=&g->p[v];if(!p->alive||g->phase==PH_BUY||g->phase==PH_MATCH)return;
  if(p->armor>0){float ab=dmg*(1-WD[w].pierce);float cost=ab*.6f;if(cost>p->armor){ab=p->armor/.6f;cost=p->armor;}p->armor-=cost;dmg-=ab;}
  p->hp-=dmg;p->hurt=1;p->hurtDir=sub(from,p->pos);p->hear=from;p->hearT=2;emit(g,EV_HIT,by,v,head,add(p->pos,v3(0,1.1f,0)),from);
  if(p->hp>0)return;p->hp=0;p->alive=false;p->deadT=0;p->deaths++;p->useT=0;p->scoped=false;
  if(by>=0&&by!=v){Player*k=&g->p[by];if(k->team!=p->team){k->kills++;k->roundKills++;k->money+=WD[w].reward;if(k->money>12000)k->money=12000;}}
  drop(g,p,p->primary?p->primary:p->pistol);
  if(g->carrier==v){g->carrier=-1;g->kegDown=true;g->keg=p->pos;g->keg.y=floor_at(p->pos,.1f,p->pos.y+.2f);emit(g,EV_KEG,v,0,0,g->keg,g->keg);}
  for(int i=4;i>0;i--)g->feed[i]=g->feed[i-1];g->feed[0]=(Feed){by,v,w,head,g->time};Event*e=emit(g,EV_KILL,by,v,w,p->pos,from);if(e)e->x=head;}
static float ray_sphere(V3 o,V3 d,V3 c,float r){V3 m=sub(c,o);float t=dot(m,d);if(t<0)return 1e9;V3 q=sub(m,mul(d,t));float s=r*r-dot(q,q);return s<0?1e9f:t-sqrtf(s);}
static int ray_players(Game*g,int me,V3 o,V3 d,float max,bool*head,float*dist){int hit=-1;float best=max;
  for(int i=0;i<g->n;i++){Player*p=&g->p[i];if(i==me||!p->alive)continue;V3 b=p->pos;float s=1-.27f*p->crouch;
    float t=ray_sphere(o,d,add(b,v3(0,1.30f+height_off(&p->look)-.45f*p->crouch,0)),.31f);if(t<best){best=t;hit=i;*head=true;}
    t=ray_sphere(o,d,add(b,v3(0,(.78f+height_off(&p->look)*.7f)*s,0)),.24f);if(t<best){best=t;hit=i;*head=false;}
    t=ray_sphere(o,d,add(b,v3(0,(.45f+height_off(&p->look)*.4f)*s,0)),.26f);if(t<best){best=t;hit=i;*head=false;}
    t=ray_sphere(o,d,add(b,v3(0,.15f,0)),.17f);if(t<best){best=t;hit=i;*head=false;}}
  *dist=best;return hit;}
static void scare(Game*g,V3 at,float r);static void feathers(Game*g,int i);
static void shoot(Game*g,int i){Player*p=&g->p[i];const WeaponDef*w=&WD[p->cur];V3 o=add(p->pos,v3(0,eye_h(p),0));
  float sp=sqrtf(p->vel.x*p->vel.x+p->vel.z*p->vel.z);float s=w->spread;if(p->cur==W_STORK&&p->scoped)s=.0008f;
  s*=1-.3f*p->crouch;s+=sp/5*.035f*(p->cur==W_BARNDOOR?.4f:p->cur==W_ZIPPER?.6f:1);if(!p->ground)s+=.09f;s+=p->kick*.22f;
  V3 end=o;
  for(int k=0;k<w->pellets;k++){V3 f=fwd(p->yaw+rs(g)*s*.7f+rs(g)*s*.3f,p->pitch+p->kick*.75f+rs(g)*s*.7f);V3 n=v3(0,1,0);float t=ray_world(o,f,90,&n);bool head=false;float d=t;int h=ray_players(g,i,o,f,t,&head,&d);
    end=add(o,mul(f,d));for(int c=0;c<NCHICK;c++)if(g->chick[c].gone<=0&&ray_sphere(o,f,add(g->chick[c].pos,v3(0,.24f,0)),.22f)<d)feathers(g,c);
    if(h>=0){if(g->p[h].team!=p->team){float dm=w->dmg*powf(w->falloff,d/12);if(head)dm*=p->cur==W_BARNDOOR?1.6f:3.6f;hurt(g,h,i,dm,p->cur,head,p->pos);}}
    else if(t<89)emit(g,EV_IMPACT,i,0,p->cur,end,n);}
  emit(g,EV_SHOT,i,0,p->cur,o,end);p->flash=1;p->kick+=w->kick*(1-.25f*p->crouch);if(p->kick>.16f)p->kick=.16f;scare(g,p->pos,7);
  for(int j=0;j<g->n;j++)if(g->p[j].team!=p->team&&g->p[j].isBot&&len(sub(g->p[j].pos,p->pos))<26){g->p[j].hear=p->pos;g->p[j].hearT=3;}}
static void explode(Game*g,V3 at,float r,float dmg,int by,int w){scare(g,at,r*3);for(int c=0;c<NCHICK;c++)if(g->chick[c].gone<=0&&len(sub(g->chick[c].pos,at))<r*.5f)feathers(g,c);for(int i=0;i<g->n;i++){Player*p=&g->p[i];if(!p->alive)continue;if(by>=0&&g->p[by].team==p->team&&i!=by)continue;V3 c=add(p->pos,v3(0,.8f,0));float d=len(sub(c,at));if(d<r&&(r>10||los(g,at,c,false)))hurt(g,i,by,dmg*(1-d/r),w,false,at);}}
static void throwit(Game*g,int i){Player*p=&g->p[i];int k=p->cur-W_POPPER;if(p->nades[k]<=0)return;if(g->client)p->nades[k]--;else for(int j=0;j<16;j++)if(!g->nade[j].on){Nade*n=&g->nade[j];V3 f=fwd(p->yaw,clampf(p->pitch+.14f,-1.4f,1.4f));n->on=true;n->type=p->cur;n->owner=i;n->pos=add(p->pos,v3(f.x*.3f,eye_h(p)-.05f,f.z*.3f));n->vel=add(mul(f,13),mul(p->vel,.6f));n->fuse=1.7f;p->nades[k]--;emit(g,EV_SWAP,i,0,p->cur,p->pos,p->pos);break;}
  if(p->nades[k]<=0){int c=p->cur;p->cur=-1;sel(g,i,p->primary?p->primary:p->pistol);(void)c;}}
static void nades(Game*g,float dt){
  for(int i=0;i<16;i++){Nade*n=&g->nade[i];if(!n->on)continue;n->fuse-=dt;n->vel.y-=GRAV*dt;float left=dt;
    for(int k=0;k<3&&left>0;k++){float sp=len(n->vel);if(sp<.05f)break;V3 d=mul(n->vel,1/sp),nn=v3(0,1,0);float t=ray_world(n->pos,d,sp*left+.06f,&nn);if(t>=sp*left+.05f){n->pos=add(n->pos,mul(n->vel,left));break;}
      n->pos=add(n->pos,mul(d,t-.05f>0?t-.05f:0));left-=t/sp;float vn=dot(n->vel,nn);if(vn<-1.5f)emit(g,EV_BOUNCE,i,0,0,n->pos,nn);n->vel=mul(sub(n->vel,mul(nn,1.45f*vn)),.68f);}
    if(n->pos.y<.05f)n->pos.y=.05f;
    if(n->fuse>0&&!(n->type==W_FOGGER&&n->fuse<.4f&&len(n->vel)<1.5f))continue;n->on=false;V3 at=add(n->pos,v3(0,.15f,0));
    if(n->type==W_POPPER){emit(g,EV_POP,n->owner,0,0,at,at);explode(g,at,6,120,n->owner,W_POPPER);}
    else if(n->type==W_FOGGER){int b=0;for(int k=0;k<6;k++){if(!g->smoke[k].on){b=k;break;}if(g->smoke[k].t<g->smoke[b].t)b=k;}g->smoke[b]=(Smoke){add(n->pos,v3(0,1.1f,0)),16,true};emit(g,EV_SMOKE,n->owner,0,0,at,at);}
    else{emit(g,EV_FLASH,n->owner,0,0,at,at);for(int k=0;k<g->n;k++){Player*p=&g->p[k];if(!p->alive)continue;V3 e=add(p->pos,v3(0,eye_h(p),0)),d=sub(at,e);float l=len(d);if(l>20||!los(g,e,at,true))continue;float f=dot(norm(d),fwd(p->yaw,p->pitch));float b=(f>.3f?2.8f:f>-.2f?1.2f:.35f)*(1-l/26);if(b>p->blind)p->blind=b;}}}
  for(int i=0;i<6;i++)if(g->smoke[i].on&&(g->smoke[i].t-=dt)<=0)g->smoke[i].on=false;}
// ---------------------------------------------------------------- chickens: they wander from cell to cell and run from noise
static unsigned cr(Game*g){g->crng=g->crng*1664525u+1013904223u;return g->crng>>12;}
static void chick_put(Game*g,Chick*c){for(int k=0;k<400;k++){int a=cr(g)%NC;if(navok[a]&&navl[a]&&navy[a]<.3f){c->cell=c->to=a;c->pos=cellp(a);c->yaw=cr(g)%628*.01f;c->wait=cr(g)%30*.1f;c->panic=c->gone=0;c->col=cr(g)%4;return;}}}
static void scare(Game*g,V3 at,float r){if(g->client)return;for(int i=0;i<NCHICK;i++){Chick*c=&g->chick[i];if(c->gone>0||len(sub(c->pos,at))>r)continue;if(c->panic<=0)emit(g,EV_CLUCK,i,1,0,c->pos,at);c->panic=2.2f+cr(g)%10*.1f;c->wait=0;}}
static void feathers(Game*g,int i){if(g->client)return;Chick*c=&g->chick[i];emit(g,EV_FEATHER,i,c->col,0,add(c->pos,v3(0,.22f,0)),c->pos);c->gone=20;}
static void chickens(Game*g,float dt){for(int i=0;i<NCHICK;i++){Chick*c=&g->chick[i];if(c->gone>0){if((c->gone-=dt)<=0)chick_put(g,c);continue;}
  V3 near=c->pos;float nd=1.7f;for(int j=0;j<g->n;j++)if(g->p[j].alive){float d=len(sub(g->p[j].pos,c->pos));if(d<nd){nd=d;near=g->p[j].pos;}}
  if(nd<1.7f&&c->panic<.4f){if(c->panic<=0)emit(g,EV_CLUCK,i,1,0,c->pos,near);c->panic=.9f;c->wait=0;}
  if(c->panic>0)c->panic-=dt;if(c->wait>0){c->wait-=dt;continue;}
  V3 t=cellp(c->to),d=sub(t,c->pos);d.y=0;float l=len(d),sp=(c->panic>0?3.1f:.75f)*dt;
  if(l<=sp+.02f){c->pos.x=t.x;c->pos.z=t.z;c->cell=c->to;int best=-1;float bs=-1e9f;V3 f=fwd(c->yaw,0);
    for(int k=0;k<8;k++)if(linkc(c->cell,k)){int n=c->cell+DX[k]+DZ[k]*NW;if(fabsf(navy[n]-navy[c->cell])>.35f)continue;float s=cr(g)%100*.02f+(DX[k]*f.x+DZ[k]*f.z)*.7f;if(nd<1.7f)s+=len(sub(cellp(n),near))*4;for(int j=0;j<NCHICK;j++)if(j!=i&&g->chick[j].to==n)s-=3;if(s>bs){bs=s;best=n;}}
    if(best>=0)c->to=best;if(c->panic<=0&&cr(g)%100<34){c->wait=1+cr(g)%30*.1f;if(cr(g)%3==0)emit(g,EV_CLUCK,i,0,0,c->pos,c->pos);}continue;}
  float ty=atan2f(-d.x,-d.z);c->yaw=wrap(c->yaw+clampf(wrap(ty-c->yaw),-9*dt,9*dt));c->pos=add(c->pos,mul(d,sp/l));c->pos.y=floor_at(c->pos,.08f,c->pos.y+.4f);c->walk+=sp*13;}}
// ---------------------------------------------------------------- one player
float player_speed(const Player*p){float s=WD[p->cur].speed;if(p->scoped)s*=.5f;s*=1-.5f*p->crouch;return s;}
static void act(Game*g,int i,float dt){Player*p=&g->p[i];Input*in=&p->in;
  p->flash-=dt*14;if(p->flash<0)p->flash=0;p->hurt-=dt*1.6f;if(p->hurt<0)p->hurt=0;if(p->blind>0)p->blind-=dt;
  if(!p->alive){p->deadT+=dt;return;}
  bool freeze=g->phase==PH_BUY||g->phase==PH_MATCH;int b=in->buttons,press=b&~p->prevButtons;p->prevButtons=b;
  p->yaw=wrap(in->yaw);p->pitch=clampf(in->pitch,-1.45f,1.45f);
  float ct=(b&IN_CROUCH)?1:0;if(!ct&&p->crouch>0&&overlap(p->pos,1.68f,RAD-.02f))ct=1;p->crouch+=clampf(ct-p->crouch,-dt*7,dt*7);
  float ml=sqrtf(in->mx*in->mx+in->mz*in->mz);float k=ml>1?1/ml:1;float sp=player_speed(p)*((b&IN_WALK)?.5f:1);if(freeze||p->useT>0)sp=0;
  float sy=sinf(p->yaw),cy=cosf(p->yaw);float wx=(cy*in->mx-sy*in->mz)*k*sp,wz=(-sy*in->mx-cy*in->mz)*k*sp;
  float ac=(p->ground?38:9)*dt;V3 dv=v3(wx-p->vel.x,0,wz-p->vel.z);float dl=len(dv);if(dl>ac)dv=mul(dv,ac/dl);p->vel=add(p->vel,dv);
  if((press&IN_JUMP)&&p->ground&&!freeze&&p->crouch<.5f){p->vel.y=5.3f;p->ground=false;}
  move(p,dt);
  for(int j=0;j<g->n;j++){Player*o=&g->p[j];if(j==i||!o->alive)continue;V3 d=sub(p->pos,o->pos);if(fabsf(d.y)>1.4f)continue;d.y=0;float l=len(d);if(l<.62f&&l>1e-3f){V3 q=add(p->pos,mul(d,(.62f-l)*.5f/l));if(!overlap(q,1.2f,RAD))p->pos=q;}}
  float hs=sqrtf(p->vel.x*p->vel.x+p->vel.z*p->vel.z);if(p->ground&&hs>.4f){p->walk+=hs*dt*2.6f;p->step+=hs*dt;if(p->step>1.9f){p->step=0;if(hs>3){emit(g,EV_STEP,i,0,0,p->pos,p->pos);for(int j=0;j<g->n;j++)if(g->p[j].isBot&&g->p[j].team!=p->team&&g->p[j].hearT<=0&&len(sub(g->p[j].pos,p->pos))<9){g->p[j].hear=p->pos;g->p[j].hearT=1.5f;}}}}
  // weapon handling
  const WeaponDef*w=&WD[p->cur];p->nextFire-=dt;p->kick-=dt*(p->kick*5+.02f);if(p->kick<0)p->kick=0;if(p->swap>0)p->swap-=dt;
  if(in->want>=0){sel(g,i,in->want);w=&WD[p->cur];}
  p->scoped=(b&IN_AIM)&&p->cur==W_STORK&&p->swap<=0&&p->reload<=0&&p->cur>W_SPANNER&&p->cur<W_POPPER&&(p->cur!=W_STORK||p->nextFire<.9f);
  if(p->reload>0){p->reload-=dt;if(p->reload<=0){int need=w->mag-p->ammo[p->cur],t=need<p->res[p->cur]?need:p->res[p->cur];p->ammo[p->cur]+=t;p->res[p->cur]-=t;}}
  bool gun=p->cur>W_SPANNER&&p->cur<W_POPPER;
  if((press&IN_RELOAD)&&gun&&p->reload<=0&&p->ammo[p->cur]<w->mag&&p->res[p->cur]>0){p->reload=w->reload;emit(g,EV_RELOAD,i,0,p->cur,p->pos,p->pos);}
  if(!freeze&&p->swap<=0&&p->reload<=0&&p->nextFire<=0&&p->useT<=0&&((b&IN_FIRE)&&(w->automatic||(press&IN_FIRE)))){
    if(p->cur>=W_POPPER){throwit(g,i);p->nextFire=.6f;}
    else if(p->cur==W_SPANNER){p->nextFire=w->delay;p->flash=1;bool hd=false;float d=0;V3 o=add(p->pos,v3(0,eye_h(p),0));int h=ray_players(g,i,o,fwd(p->yaw,p->pitch),1.9f,&hd,&d);if(h>=0&&g->p[h].team!=p->team){float bk=dot(fwd(g->p[h].yaw,0),fwd(p->yaw,0));hurt(g,h,i,bk>.5f?150:45,W_SPANNER,false,p->pos);}emit(g,EV_SHOT,i,0,W_SPANNER,o,o);}
    else if(p->ammo[p->cur]>0){p->ammo[p->cur]--;p->nextFire=w->delay;shoot(g,i);}
    else if(p->res[p->cur]>0){p->reload=w->reload;emit(g,EV_RELOAD,i,0,p->cur,p->pos,p->pos);}
    else if(press&IN_FIRE){emit(g,EV_EMPTY,i,0,0,p->pos,p->pos);sel(g,i,next_weapon(p,1));}}
  // keg: pick up, arm, disarm; guns on the floor
  if(!g->client&&g->kegDown&&p->team==RUSTLER&&len(sub(g->keg,p->pos))<1.1f){g->kegDown=false;g->carrier=i;emit(g,EV_KEG,i,1,0,p->pos,p->pos);}
  bool use=false;
  if((b&IN_USE)&&p->ground){
    if(g->phase==PH_LIVE&&g->carrier==i&&in_pad(p->pos)>=0){use=true;if(p->useT<=0)emit(g,EV_PLANT,i,0,0,p->pos,p->pos);p->useT+=dt;
      if(p->useT>=3&&!g->client){g->planted=true;g->plantSite=in_pad(p->pos);g->keg=add(p->pos,mul(fwd(p->yaw,0),.5f));g->keg.y=p->pos.y;if(overlap(g->keg,.5f,.2f))g->keg=p->pos;g->carrier=-1;g->phase=PH_PLANTED;g->go=0;g->kegT=40;p->useT=0;p->money+=300;emit(g,EV_PLANT,i,1,0,g->keg,g->keg);for(int j=0;j<g->n;j++)g->p[j].planned=0;}}
    else if(g->phase==PH_PLANTED&&p->team==WARDEN&&len(sub(g->keg,p->pos))<1.5f){use=true;if(p->useT<=0)emit(g,EV_DEFUSE,i,0,0,p->pos,p->pos);p->useT+=dt;if(p->useT>=(p->kit?4.5f:9)&&!g->client){g->defused=true;p->money+=300;p->useT=0;emit(g,EV_DEFUSE,i,1,0,g->keg,g->keg);end_round(g,WARDEN,2);}}}
  if(!use)p->useT=0;
  if(!g->client)for(int j=0;j<16;j++){Drop*d=&g->drop[j];if(!d->on||len(sub(d->pos,p->pos))>1.0f)continue;bool prim=d->w>=W_ZIPPER;
    if(prim?(!p->primary||(!p->isBot&&(press&IN_USE)&&!use&&d->w!=p->primary)):(p->pistol==0)){Drop t=*d;d->on=false;if(prim&&p->primary)drop(g,p,p->primary);give(p,t.w);p->ammo[t.w]=t.ammo;p->res[t.w]=t.res;p->skin[t.w]=t.skin;p->cur=-1;sel(g,i,t.w);break;}}}
// ---------------------------------------------------------------- bots
typedef struct{float react,err,turn,burst,fov;}Skill;
static const Skill SK[3]={{.75f,.085f,4.5f,.30f,.35f},{.42f,.045f,7.5f,.42f,.2f},{.24f,.022f,12,.55f,.05f}};
static const float HOLD[2][7][2]={{{47.5f,9.5f},{53.5f,6.5f},{44.5f,6.5f},{40.5f,8.5f},{52.5f,14.5f},{44.5f,13.5f},{38.5f,14.5f}},{{41.5f,35.5f},{50.5f,43.5f},{37.5f,43.5f},{48.5f,37.5f},{53.5f,38.5f},{36.5f,36.5f},{45.5f,37.5f}}};
static const float MID[4][2]={{36.5f,22.5f},{37.5f,27.5f},{42.5f,25.5f},{30.5f,22.5f}};
static void go(Game*g,Player*p,V3 to){p->goal=to;p->repath=0;p->pathN=0;p->hold=0;}
// where the rustlers gather before they go in: from the west, and through the middle
static const float STAGE[2][2][2]={{{25.5f,8.5f},{36.0f,16.5f}},{{24.0f,40.5f},{37.0f,28.0f}}};
static const float LURK[2][2]={{31.5f,38.5f},{27.5f,8.5f}};   // the lone player waits near the other pad
static const float RALLY[2][3][2]={{{49.5f,18.5f},{37.0f,14.5f},{31.0f,8.5f}},{{49.5f,30.5f},{37.5f,29.5f},{31.0f,40.5f}}};
static V3 mate_goal(const Player*q){return q->isBot&&q->pathN&&q->pathI<q->pathN?q->goal:q->pos;}
// how free a place is: the distance to the nearest place that a team mate has or wants
static float room(Game*g,int i,V3 c){float m=9;for(int j=0;j<g->n;j++){Player*q=&g->p[j];if(j==i||!q->alive||q->team!=g->p[i].team)continue;V3 d=sub(mate_goal(q),c);d.y=0;float l=len(d);if(l<m)m=l;}return m;}
static V3 holdp(int site,int k){return v3(HOLD[site][k][0],site?0:(k<2?1:0),HOLD[site][k][1]);}
static V3 pick(Game*g,int i,int site){V3 best=holdp(site,0);float bs=-99;for(int k=0;k<7;k++){V3 c=holdp(site,k);float s=room(g,i,c)+rnd(g)*3.5f;
    if(g->phase==PH_PLANTED){float l=len(sub(c,g->keg));if(!los(g,add(c,v3(0,1.4f,0)),add(g->keg,v3(0,.5f,0)),false))s-=4;if(l<3)s-=3;}
    if(s>bs){bs=s;best=c;}}return best;}
static V3 near_to(Game*g,int i,float x,float z,float r){V3 best=v3(x,0,z);float bs=-99;for(int k=0;k<9;k++){V3 c=v3(x+rs(g)*r,0,z+rs(g)*r);int n=nearest(c);if(n<0)continue;c=cellp(n);float s=room(g,i,c)-len(sub(c,v3(x,c.y,z)))*.3f;if(s>bs){bs=s;best=c;}}return best;}
static int route(Game*g,const Player*p){return g->tac==1?p->job&1:p->job==2||p->job==3;}   // 0 from the west, 1 through the middle
static void plan(Game*g,int i){Player*p=&g->p[i];p->planned=1;
  if(g->phase==PH_PLANTED){
    if(p->team==RUSTLER){go(g,p,pick(g,i,g->plantSite));return;}
    if(!g->go){int b=0;float bs=-99;for(int k=0;k<3;k++){V3 c=v3(RALLY[g->plantSite][k][0],0,RALLY[g->plantSite][k][1]);float s=room(g,i,c)*1.5f-len(sub(c,p->pos))*.7f;if(s>bs){bs=s;b=k;}}go(g,p,near_to(g,i,RALLY[g->plantSite][b][0],RALLY[g->plantSite][b][1],1.6f));return;}
    int first=-1;float bd=1e9;for(int j=0;j<g->n;j++)if(g->p[j].alive&&g->p[j].isBot&&g->p[j].team==WARDEN){float l=len(sub(g->p[j].pos,g->keg))-(g->p[j].kit?6:0);if(l<bd){bd=l;first=j;}}
    if(first==i)go(g,p,g->keg);else go(g,p,pick(g,i,g->plantSite));return;}   // one defuses, the others cover
  if(p->team==RUSTLER){
    if(g->carrier==i&&(g->go||g->clock<32)&&g->phase==PH_LIVE&&(g->time>g->goT+1.6f||alive_n(g,RUSTLER)<2)){V3 c=padc(g->plan);c.x+=rs(g)*1.2f;c.z+=rs(g)*1.0f;go(g,p,c);return;}
    if(p->job==4&&g->carrier!=i&&g->tac!=1&&g->time<g->goT+(g->go?7:999)){go(g,p,near_to(g,i,LURK[g->plan][0],LURK[g->plan][1],2.2f));return;}
    if(!g->go){int r=route(g,p);go(g,p,near_to(g,i,STAGE[g->plan][r][0],STAGE[g->plan][r][1],3.2f));return;}
    if(g->kegDown&&g->carrier<0&&rnd(g)<.4f){go(g,p,near_to(g,i,g->keg.x,g->keg.z,4));return;}
    go(g,p,pick(g,i,g->plan));return;}
  if(p->job==4){V3 best=v3(MID[0][0],0,MID[0][1]);float bs=-99;for(int k=0;k<4;k++){V3 c=v3(MID[k][0],0,MID[k][1]);float s=room(g,i,c)+rnd(g)*5;if(s>bs){bs=s;best=c;}}go(g,p,best);}
  else go(g,p,pick(g,i,p->job&1));}
// the shared part: when to go in together
static void team_think(Game*g){
  if(g->phase!=PH_LIVE&&g->phase!=PH_PLANTED)return;
  if(g->phase==PH_LIVE&&!g->go){int all=0,here=0;for(int i=0;i<g->n;i++){Player*p=&g->p[i];if(!p->alive||p->team!=RUSTLER||!p->isBot||(p->job==4&&g->carrier!=i))continue;all++;int r=route(g,p);V3 d=sub(p->pos,v3(STAGE[g->plan][r][0],p->pos.y,STAGE[g->plan][r][1]));here+=len(d)<6;}
    float t=105-g->clock,wait=g->tac==1?0:g->tac==2?34:20;
    if((g->tac==1&&t>.1f)||(here>=all&&t>wait-8)||t>wait+12){int a=alive_n(g,RUSTLER),b=alive_n(g,WARDEN);
      if(g->tac!=1&&a<b-1&&rnd(g)<.6f&&g->clock>62){g->plan^=1;g->tac=1;}   // it went badly here: try the other pad
      g->go=1;g->goT=g->time;for(int i=0;i<g->n;i++){Player*p=&g->p[i];if(p->alive&&p->isBot&&p->team==RUSTLER){p->planned=0;if(g->tac!=1&&g->carrier!=i&&(p->nades[2]||p->nades[1])&&p->target<0){p->hear=padc(g->plan);p->hearT=1.8f;p->react=.6f;p->in.want=p->nades[2]?W_GLINT:W_FOGGER;sel(g,i,p->in.want);}}}}}
  if(g->phase==PH_PLANTED&&!g->go){int all=0,here=0;for(int i=0;i<g->n;i++){Player*p=&g->p[i];if(!p->alive||p->team!=WARDEN||!p->isBot)continue;all++;here+=p->planned&&len(sub(p->pos,p->goal))<2.2f;}
    if(here>=all||g->kegT<25){g->go=1;g->goT=g->time;for(int i=0;i<g->n;i++)if(g->p[i].isBot&&g->p[i].team==WARDEN)g->p[i].planned=0;}}}
// a place close by that the enemy can't see
static bool cover(Game*g,Player*p,const Player*e){V3 eye=add(e->pos,v3(0,eye_h(e),0));float bs=1e9;V3 best=p->pos;
  for(int k=0;k<14;k++){int c=nearest(add(p->pos,v3(rs(g)*6,0,rs(g)*6)));if(c<0)continue;V3 q=cellp(c);float l=len(sub(q,p->pos));if(l<.8f||l>=bs||fabsf(q.y-p->pos.y)>.7f)continue;
    if(!los(g,add(p->pos,v3(0,.8f,0)),add(q,v3(0,.8f,0)),false)||los(g,eye,add(q,v3(0,1.3f,0)),false))continue;bs=l;best=q;}
  if(bs>1e8f)return false;go(g,p,best);p->planned=1;return true;}
static void bot(Game*g,int i,float dt){Player*p=&g->p[i];Input*in=&p->in;Skill sv=SK[g->skill];const Skill*sk=&sv;if(p->team==WARDEN&&g->phase==PH_LIVE&&p->pathN==p->pathI){sv.react*=.9f;}in->mx=in->mz=0;in->want=-1;int b=0;if(!p->alive)return;p->coverT-=dt;p->coverCd-=dt;
  V3 eye=add(p->pos,v3(0,eye_h(p),0));p->think-=dt;p->hearT-=dt;
  if(p->think<=0){p->think=.11f+rnd(g)*.05f;int best=-1;float bd=1e9;V3 f=fwd(p->yaw,p->pitch);
    if(p->blind<.8f)for(int j=0;j<g->n;j++){Player*e=&g->p[j];if(!e->alive||e->team==p->team)continue;V3 h=add(e->pos,v3(0,eye_h(e)-.1f,0)),d=sub(h,eye);float l=len(d);if(l>60)continue;if(j!=p->target&&dot(norm(d),f)<sk->fov&&l>2.5f)continue;if(!los(g,eye,h,true)&&!los(g,eye,add(e->pos,v3(0,.7f,0)),true))continue;if(j==p->target)l*=.7f;if(l<bd){bd=l;best=j;}}
    if(best>=0){if(p->target!=best){p->react=sk->react*(.7f+rnd(g)*.6f);p->aimErr=v3(rs(g),rs(g),0);p->target=best;}p->seenT=g->time;p->lastSeen=g->p[best].pos;if(p->team==WARDEN&&g->phase==PH_LIVE&&g->p[best].pos.x>33&&g->alertT<g->time){int s=g->p[best].pos.z<22?0:1;g->alertT=g->time+7;g->alert=s;int stay=-1;float sd=-1;for(int j=0;j<g->n;j++)if(j!=i&&g->p[j].alive&&g->p[j].team==WARDEN&&g->p[j].isBot&&g->p[j].job!=4&&(g->p[j].job&1)!=s&&g->carrier!=best){float l=len(sub(g->p[j].pos,g->p[best].pos));if(l>sd){sd=l;stay=j;}}for(int j=0;j<g->n;j++)if(j!=i&&j!=stay&&g->p[j].team==WARDEN&&g->p[j].isBot&&g->p[j].target<0&&((g->p[j].job&1)!=s||g->p[j].job==4)&&(g->p[best].pos.x>40||g->carrier==best||rnd(g)<.5f)){g->p[j].job=s;g->p[j].planned=0;}}}
    else if(p->target>=0){p->target=-1;p->hear=p->lastSeen;p->hearT=2.5f;}
    if(best<0&&g->skill&&g->time>p->aidT&&p->coverT<=0&&g->carrier!=i&&g->phase<PH_END&&!(g->phase==PH_PLANTED&&p->team==WARDEN))for(int j=0;j<g->n;j++){Player*q=&g->p[j];   // help a team mate who is in a fight, on a way of one's own
      if(j==i||!q->alive||q->team!=p->team||!q->isBot||q->target<0||len(sub(q->lastSeen,p->pos))>17)continue;p->hear=q->lastSeen;p->hearT=1.2f;if(rnd(g)<.6f){go(g,p,q->lastSeen);p->planned=1;}p->aidT=g->time+5+rnd(g)*3;break;}}
  if(!p->planned)plan(g,i);
  float ty=p->yaw,tp=0;bool fight=false;
  if(p->target>=0&&g->p[p->target].alive){Player*e=&g->p[p->target];fight=true;p->react-=dt;V3 c=add(e->pos,v3(0,(g->skill>0&&(i+g->round)%3==0)?eye_h(e)-.12f:.85f,0)),d=sub(c,eye);float l=len(d);
    float er=sk->err*(1+p->kick*4);p->aimErr.x+=(rs(g)*3-p->aimErr.x)*dt*2.2f;p->aimErr.y+=(rs(g)*3-p->aimErr.y)*dt*2.2f;
    ty=atan2f(-d.x,-d.z)+p->aimErr.x*er;tp=atan2f(d.y,sqrtf(d.x*d.x+d.z*d.z))+p->aimErr.y*er*.6f-p->kick*.7f*(g->skill?1:.5f);
    float off=fabsf(wrap(ty-p->yaw))+fabsf(tp-p->pitch);
    if(p->react<=0&&off<.05f+.5f/(l+1)){p->burst-=dt;const WeaponDef*w=&WD[p->cur];if(p->burst>-sk->burst*(l<9?3:1)){if(w->automatic||((int)(g->time*(p->cur==W_STORK?20:6.5f)+i)&1))b|=IN_FIRE;}else if(p->burst<-sk->burst*(l<9?3:1)-.28f)p->burst=0;}
    if(p->cur==W_STORK&&l>8)b|=IN_AIM;
    if(g->skill&&p->coverT<=0&&p->coverCd<=0&&l>4&&p->useT<=0&&(p->hp<38||p->ammo[p->cur]==0||p->reload>0||p->blind>.8f)){p->coverCd=5;if(cover(g,p,e))p->coverT=1.6f+rnd(g);}
    p->strafeT-=dt;if(p->strafeT<=0){p->strafeT=.35f+rnd(g)*.6f;p->strafe=(int)(rnd(g)*3)-1;}
    if(p->cur==W_BARNDOOR&&l>7)in->mz=1;else if(l<16||p->cur<W_ZIPPER)in->mx=p->strafe*(g->skill?1:.5f);if(l>16&&g->skill&&p->strafe==0)b|=IN_CROUCH;if(g->skill&&(b&IN_FIRE)&&l>(g->skill>1?10:15))in->mx=0; // stand still to hit something far away
    if(p->cur>=W_POPPER||p->cur==0)in->want=p->primary&&p->ammo[p->primary]+p->res[p->primary]>0?p->primary:p->pistol;
    else if(p->ammo[p->cur]==0&&l<14&&p->cur==p->primary&&p->ammo[p->pistol]>0)in->want=p->pistol;
  }else{p->target=-1;p->burst=0;
    if(p->cur<W_POPPER&&p->cur!=p->primary&&p->primary&&p->ammo[p->primary]+p->res[p->primary]>0)in->want=p->primary;
    else if(p->cur>0&&p->cur<W_POPPER&&p->ammo[p->cur]<WD[p->cur].mag*.55f&&g->time-p->seenT>(p->coverT>0?.15f:1.2f))b|=IN_RELOAD;}
  bool wantUse=false;
  if(g->phase==PH_LIVE&&g->carrier==i&&in_pad(p->pos)>=0&&(!fight)){V3 d=sub(p->goal,p->pos);d.y=0;if(len(d)<1.6f||p->useT>0)wantUse=true;}
  if(g->phase==PH_PLANTED&&p->team==WARDEN&&len(sub(g->keg,p->pos))<1.35f&&(!fight||g->kegT<(p->kit?6:10.5f))){wantUse=true;for(int j=0;j<g->n;j++)if(j!=i&&g->p[j].alive&&g->p[j].team==WARDEN&&g->p[j].useT>0&&p->useT<=0)wantUse=false;}
  if(wantUse){b|=IN_USE;if(g->phase==PH_PLANTED)b|=IN_CROUCH;if(fight)b&=~IN_FIRE;tp=-.5f;}
  else if(!fight||p->cur==W_BARNDOOR||p->coverT>0){ // travel
    V3 d=sub(p->goal,p->pos);d.y=0;float gl=len(d);p->repath-=dt;
    if(p->pathN==0&&gl>.8f&&p->repath<=0){findpath(g,p,p->goal,(g->round*7+i*3+p->job)|1);p->repath=1.0f+rnd(g);}
    if(p->pathN&&p->pathI<p->pathN){V3 c=cellp(p->path[p->pathI]);V3 e=sub(c,p->pos);e.y=0;
      while(len(e)<.45f&&++p->pathI<p->pathN){c=cellp(p->path[p->pathI]);e=sub(c,p->pos);e.y=0;}
      int la=p->pathI+5<p->pathN?p->pathI+5:p->pathN-1;V3 lk=sub(cellp(p->path[la]),p->pos);
      if(!fight&&fabsf(lk.x)+fabsf(lk.z)>.5f)ty=atan2f(-lk.x,-lk.z);
      if(p->pathI<p->pathN){V3 n=norm(e);float slow=1;
        for(int j=0;j<g->n&&g->phase!=PH_BUY;j++){Player*q=&g->p[j];if(j==i||!q->alive||q->team!=p->team)continue;V3 o=sub(p->pos,q->pos);o.y=0;float l=len(o);if(l<2.2f&&l>.01f&&len(e)>.2f){n=add(n,mul(o,(2.2f-l)*.45f/l));if(j<i&&dot(o,n)<0&&q->pathI<q->pathN)slow=.62f;}}n=mul(norm(n),slow);float sy=sinf(p->yaw),cy=cosf(p->yaw);in->mx=n.x*cy-n.z*sy;in->mz=-n.x*sy-n.z*cy;}
      p->stuck+=dt;if(p->stuck>.7f){if(len(sub(p->pos,p->stuckPos))<.25f&&g->phase!=PH_BUY){b|=IN_JUMP;p->pathN=0;p->repath=0;in->mx=rs(g);in->mz=rs(g);if(rnd(g)<.3f)p->planned=0;}p->stuck=0;p->stuckPos=p->pos;}
    }else{p->hold+=dt; // arrived: watch, then move on
      float lim=p->team==WARDEN&&g->phase==PH_LIVE?12:5;if(g->phase==PH_PLANTED&&p->team==WARDEN&&g->go)lim=.3f;if(p->coverT>0)lim=9;if((i+g->round)%3==0&&g->skill&&g->phase!=PH_BUY&&p->hold>1)b|=IN_CROUCH;
      if(p->hold<=dt*1.5f||(int)(p->hold/2.2f)!=(int)((p->hold-dt)/2.2f)){V3 to=p->team==WARDEN?(g->phase==PH_LIVE?v3(20,0,p->pos.z*.6f+9):g->keg):g->phase==PH_PLANTED?v3(51,0,26):padc(g->plan);to=sub(to,p->pos);to.y=0;to=norm(to);float bs=-1;
        for(int k=0;k<8;k++){float a=rnd(g)*2*PI;V3 d=v3(cosf(a),0,sinf(a));float l=ray_world(eye,d,26,0),s=l*(.55f+.45f*dot(d,to))*(.6f+.4f*rnd(g));if(s>bs){bs=s;p->aimErr=d;}}}
      ty=atan2f(-p->aimErr.x,-p->aimErr.z);if(p->hold>lim){p->planned=0;}}
    if(p->hearT>0&&!wantUse){V3 h=sub(p->hear,p->pos);if(len(h)<14||p->hearT>1.5f)ty=atan2f(-h.x,-h.z);}
    if(g->phase==PH_LIVE&&p->cur<W_POPPER&&g->time-p->seenT>.6f&&p->hearT>0&&rnd(g)<dt*.5f){int k=(int)(rnd(g)*3)%3;float l=len(sub(p->hear,p->pos));if(p->nades[k]&&l>8&&l<22){in->want=W_POPPER+k;p->react=.6f;}}
    if(p->cur>=W_POPPER){V3 h=sub(p->hear,p->pos);ty=atan2f(-h.x,-h.z);tp=.25f;in->mx=in->mz=0;if(p->swap<=0&&fabsf(wrap(ty-p->yaw))<.15f&&((int)(g->time*6)&1))b|=IN_FIRE;}}
  // one shared idea: go for the loose keg
  if(p->team==RUSTLER&&g->kegDown&&p->planned<2&&!fight){int near=-1;float bd=1e9;for(int j=0;j<g->n;j++)if(g->p[j].alive&&g->p[j].isBot&&g->p[j].team==RUSTLER){float l=len(sub(g->p[j].pos,g->keg));if(l<bd){bd=l;near=j;}}if(near==i){go(g,p,g->keg);p->planned=2;}}
  if(p->team==RUSTLER&&g->carrier==i&&p->planned<3){plan(g,i);p->planned=3;}
  float ma=sk->turn*dt*(fight?1:.7f),dy=wrap(ty-p->yaw);in->yaw=p->yaw+clampf(dy*(fight?.35f:.14f),-ma,ma);in->pitch=p->pitch+clampf((tp-p->pitch)*.25f,-ma,ma);in->buttons=b;}
// ---------------------------------------------------------------- rounds
static const float SPX[5]={3,5.4f,7.6f,3.2f,6.4f},SPZ[5]={27,28.6f,27.6f,30.2f,30};
static const float SCX[5]={49.6f,52.2f,51,54.4f,49.4f},SCZ[5]={24.6f,25,27,26.4f,27};
static void new_round(Game*g){
  if(!g->swapped&&g->score[0]+g->score[1]==g->firstTo-1){g->swapped=1;for(int i=0;i<g->n;i++){Player*p=&g->p[i];p->team^=1;p->money=800;p->primary=0;p->pistol=W_PIP;p->alive=false;p->kit=false;}int t=g->score[0];g->score[0]=g->score[1];g->score[1]=t;g->loss[0]=g->loss[1]=0;}
  if(!g->crng)g->crng=g->rng^0x5bd1e995u;for(int i=0;i<NCHICK;i++)chick_put(g,&g->chick[i]);
  g->round++;g->phase=PH_BUY;g->clock=9;g->planted=g->defused=g->kegDown=false;g->carrier=-1;g->plan=rnd(g)<.5f?0:1;g->go=0;g->goT=g->time;{float t=rnd(g);g->tac=t<.5f?0:t<.72f?1:2;}g->planT=g->time;g->alertT=0;memset(g->nade,0,sizeof g->nade);memset(g->smoke,0,sizeof g->smoke);memset(g->drop,0,sizeof g->drop);
  int c[2]={0,0};for(int i=0;i<g->n;i++){Player*p=&g->p[i];int s=c[p->team]++;bool r=p->team==RUSTLER;
    if(!p->alive){p->primary=0;p->pistol=W_PIP;p->skin[W_PIP]=p->paint[W_PIP];memset(p->nades,0,sizeof p->nades);p->armor=0;p->kit=false;}
    p->pos=r?v3(SPX[s],0,SPZ[s]):v3(SCX[s],0,SCZ[s]);p->vel=v3(0,0,0);p->yaw=r?-PI/2:PI/2;p->pitch=0;p->hp=100;p->alive=true;p->ground=true;p->crouch=p->blind=p->hurt=p->kick=p->reload=p->useT=p->flash=0;p->scoped=false;p->roundKills=0;p->slot=s;p->nextFire=0;
    for(int w=1;w<W_POPPER;w++)if(have(p,w)){p->ammo[w]=WD[w].mag;p->res[w]=WD[w].reserve;}
    p->cur=p->primary?p->primary:p->pistol;p->swap=0;p->target=-1;p->planned=0;p->pathN=0;p->job=(s+g->round)%5;p->hearT=0;p->seenT=-9;p->coverT=p->coverCd=p->aidT=0;p->think=i*.013f;p->stuck=0;p->in.yaw=p->yaw;p->in.pitch=0;p->in.buttons=0;}
  int k=(int)(rnd(g)*c[RUSTLER]);for(int i=0;i<g->n;i++)if(g->p[i].team==RUSTLER&&k--==0)g->carrier=i;
  for(int i=0;i<g->n;i++)if(g->p[i].isBot)botbuy(g,i);}
static unsigned rlook(void*g){return (unsigned)(rnd(g)*65536);}
void game_start(Game*g,int per,int ht,int skill,int firstTo,const Look*me){uint32_t r=g->rng;memset(g,0,sizeof*g);g->rng=r?r:12345;g->n=per*2;g->skill=skill;g->firstTo=firstTo;g->human=me?0:-1;
  int off=(int)(rnd(g)*16);for(int i=0;i<g->n;i++){Player*p=&g->p[i];p->team=(i&1)?!ht:ht;p->band=i/2%NBAND;p->money=800;p->pistol=W_PIP;p->isBot=!(me&&i==0);Look*l=&p->look;
    if(me&&i==0)*l=*me;else{random_look(l,rlook,g);snprintf(l->name,12,"%s",BOTN[(off+i)%16]);
      for(int w=0;w<W_POPPER;w++)if(rlook(g)%4==0)p->paint[w]=rlook(g)%8==0?1+rlook(g)%3:SK_CAMO+rlook(g)%(NSKIN-SK_CAMO);}}
  new_round(g);}
void (*game_remote)(Game*g,float dt);
void game_act(Game*g,int i,const Input*in,float dt,bool quiet){int n=g->nev;g->p[i].in=*in;act(g,i,dt);if(quiet)g->nev=n;}
void game_think(Game*g,int i,float dt){bot(g,i,dt);}
void game_step(Game*g,const Input*h,float dt){
  g->nev=0;g->time+=dt;if(g->phase==PH_MATCH)return;if(h&&g->human>=0)g->p[g->human].in=*h;
  team_think(g);for(int i=0;i<g->n;i++)if(g->p[i].isBot)bot(g,i,dt);
  for(int i=0;i<g->n;i++)if(!g->p[i].remote)act(g,i,dt);if(game_remote)game_remote(g,dt);nades(g,dt);chickens(g,dt);
  if(g->phase!=PH_PLANTED||1)g->clock-=dt;
  if(g->phase==PH_BUY){if(g->clock<=0){g->phase=PH_LIVE;g->clock=105;emit(g,EV_ROUND,-1,0,0,v3(0,0,0),v3(0,0,0));}}
  else if(g->phase==PH_LIVE||g->phase==PH_PLANTED){
    if(g->phase==PH_PLANTED){g->kegT-=dt;g->beep-=dt;if(g->beep<=0){g->beep=clampf(g->kegT/34,.12f,1);emit(g,EV_BEEP,0,0,0,g->keg,g->keg);}
      if(g->kegT<=0){V3 k=add(g->keg,v3(0,.5f,0));emit(g,EV_BOOM,-1,0,0,k,k);end_round(g,RUSTLER,1);explode(g,k,17,240,-1,W_POPPER);}}
    if(g->phase<PH_END){int a=alive_n(g,RUSTLER),b=alive_n(g,WARDEN);if(!b)end_round(g,RUSTLER,0);else if(!a&&!g->planted)end_round(g,WARDEN,0);else if(!g->planted&&g->clock<=0)end_round(g,WARDEN,3);}}
  else if(g->phase==PH_END&&g->clock<=0){for(int t=0;t<2;t++)if(g->score[t]>=g->firstTo){g->phase=PH_MATCH;g->matchWinner=t;emit(g,g->human>=0&&g->p[g->human].team!=t?EV_LOSE:EV_WIN,t,0,0,v3(0,0,0),v3(0,0,0));return;}new_round(g);}}
