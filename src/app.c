// Counter Force: menus, drawing, HUD and the touch screen. Runs on the console and on a PC (host/) for testing.
#include "game.h"
#include "look.h"
#include "gfx.h"
#include "net.h"
#include "modelids.h"
#include "sndids.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
Game G; float app_depth=1;
enum{ST_TITLE,ST_MAKER,ST_SETUP,ST_OPT,ST_HELP,ST_GAME,ST_PAUSE,ST_SKINS,ST_CRATE,ST_ONLINE,ST_LOBBY,ST_BOXES,ST_SAY,ST_FIND};
#define NPALS 6
#define NSAY 6
typedef struct{int magic;Look pals[NPALS];int npals,cur,mode,sens,gyro,invert,assist,music,small,skill,per,first,side,split,map,pub,lines,novoice,plain;uint32_t owned,suits,knives;uint64_t hats;int crates[3],wins,dry;uint8_t paint[W_POPPER],say[8];char mine[NSAY][72];int spare[24];}Save;
static Save S={0x465A4B37,{{.skin=1,.eyes=7,.nsize=2,.ny=3,.nx=2,.msize=2,.my=3,.mx=2,.mouth=1,.height=3,.build=1,.hair=5,.haircol=7,.name="Player"}},1,0,0,5,0,0,1,1,0,1,5,7,0};
#define ME (&S.pals[S.cur])
// older saves: v0.2 to v0.5.1, and v0.1
typedef struct{int magic;struct{uint8_t skin,eyes,mouth,top,topcol,legs;char name[12];uint8_t nose,lines,iris,glass,glasscol,mask,maskcol,brow,browh,beard,beardcol,height;}me;int f[11];uint32_t owned;int crates,wins;uint8_t paint[W_POPPER];int split;}Save5;
typedef struct{int magic;struct{uint8_t f[6];char name[12];}me;int rest[10];}SaveV1;
static int st,sel,cursor,shopOpen,frames;static float T,shake,msgT,hitT,killT,crossT,bobT,swayx,swayy,menuT;static char msg[64];static int spec;static bool crouchT;
typedef struct{V3 p,v;float t,life,size;uint8_t c[4];int kind;}Part;static Part pt[160];static int pn;
typedef struct{V3 a,b;float t;}Tracer;static Tracer tr[24];static int tn;
typedef struct{V3 p,n;float t;}Hole;static Hole holes[48];static int hn;
typedef struct{int tex,first,n;float a[3],b[3];}Chunk;static Chunk*ch;static int nch,vbMap,vbMod,*mod;
enum{TX_WHITE=10,TX_FACES,TX_FONT,TX_BLOB,TX_CAMO,TX_IRIS,TX_BEARD,TX_SNOW,TX_ICE,TX_HULL,TX_DECK,TX_SHIP,TX_JERSEY,TX_SUITS,TX_LETTERS,TX_GRAPE,TX_N};static int tex[TX_N],stex[NSKALL],texLogo;
typedef struct{uint16_t x,y,w,h;float adv;}Met;static Met*met;
static const char*const KNAME[NKNIFE]={"Wrench","Bowie knife","Karambit","Balisong","Tanto","Kukri","Trench knife","Cleaver","Butter knife"};
static const char*TEAMN[2]={"INSURGENTS","INFIDELS"};
// ------------------------------------------------------------------ maths
static M4 ident(void){M4 r;memset(&r,0,sizeof r);for(int i=0;i<4;i++)r.m[i][i]=1;return r;}
static M4 mm(M4 a,M4 b){M4 r;for(int i=0;i<4;i++)for(int j=0;j<4;j++){float s=0;for(int k=0;k<4;k++)s+=a.m[i][k]*b.m[k][j];r.m[i][j]=s;}return r;}
static M4 mt(float x,float y,float z){M4 r=ident();r.m[0][3]=x;r.m[1][3]=y;r.m[2][3]=z;return r;}
static M4 ms(float x,float y,float z){M4 r=ident();r.m[0][0]=x;r.m[1][1]=y;r.m[2][2]=z;return r;}
static M4 ry(float a){M4 r=ident();r.m[0][0]=r.m[2][2]=cosf(a);r.m[0][2]=sinf(a);r.m[2][0]=-sinf(a);return r;}
static M4 rx(float a){M4 r=ident();r.m[1][1]=r.m[2][2]=cosf(a);r.m[1][2]=-sinf(a);r.m[2][1]=sinf(a);return r;}
static M4 rz(float a){M4 r=ident();r.m[0][0]=r.m[1][1]=cosf(a);r.m[0][1]=-sinf(a);r.m[1][0]=sinf(a);return r;}
static V3 xf(const M4*m,V3 p){return v3(m->m[0][0]*p.x+m->m[0][1]*p.y+m->m[0][2]*p.z+m->m[0][3],m->m[1][0]*p.x+m->m[1][1]*p.y+m->m[1][2]*p.z+m->m[1][3],m->m[2][0]*p.x+m->m[2][1]*p.y+m->m[2][2]*p.z+m->m[2][3]);}
// ------------------------------------------------------------------ 2D
static Vtx q2[6000];static int nq;static uint8_t col[4]={255,255,255,255};
static void flush2(void){if(nq)gfx_dyn(q2,nq,tex[TX_FONT],0,F_BLEND|F_NOTEST|F_NOWRITE);nq=0;}
static void color(int r,int g,int b,int a){col[0]=r;col[1]=g;col[2]=b;col[3]=a;}
static void quad(float x,float y,float w,float h,float u0,float v0,float u1,float v1){if(nq+6>6000)return;float X[4]={x,x+w,x+w,x},Y[4]={y,y,y+h,y+h},U[4]={u0,u1,u1,u0},V[4]={v0,v0,v1,v1};static const int o[6]={0,1,2,0,2,3};for(int i=0;i<6;i++){int k=o[i];q2[nq++]=(Vtx){X[k],Y[k],0,U[k],V[k],col[0],col[1],col[2],col[3]};}}
#define WU (506/512.f)
#define WV (252/256.f)
static void rect(float x,float y,float w,float h){quad(x,y,w,h,WU,WV,WU,WV);}
static void tri2(float ax,float ay,float bx,float by,float cx,float cy){if(nq+3>6000)return;float X[3]={ax,bx,cx},Y[3]={ay,by,cy};for(int k=0;k<3;k++)q2[nq++]=(Vtx){X[k],Y[k],0,WU,WV,col[0],col[1],col[2],col[3]};}
static void line2(float ax,float ay,float bx,float by,float w){float dx=bx-ax,dy=by-ay,l=sqrtf(dx*dx+dy*dy)+1e-4f;float nx=-dy/l*w/2,ny=dx/l*w/2;tri2(ax+nx,ay+ny,bx+nx,by+ny,bx-nx,by-ny);tri2(ax+nx,ay+ny,bx-nx,by-ny,ax-nx,ay-ny);}
static void disc(float x,float y,float r){for(int i=0;i<12;i++){float a=i*PI/6,b=(i+1)*PI/6;tri2(x,y,x+cosf(a)*r,y+sinf(a)*r,x+cosf(b)*r,y+sinf(b)*r);}}
static void box2(float x,float y,float w,float h,int r,int g,int b,int a){color(0,0,0,a*2/5);rect(x+1,y+2,w,h);color(r,g,b,a);rect(x+2,y,w-4,h);rect(x,y+2,2,h-4);rect(x+w-2,y+2,2,h-4);}
static float tw(const char*s,int big,float k){float w=0;for(;*s;s++)if(*s>=32&&*s<127)w+=met[(big?95:0)+*s-32].adv*k;return w;}
static void text(float x,float y,const char*s,int big,float k,int al){x-=tw(s,big,k)*al/2;x=(int)(x+.5f);for(;*s;s++){if(*s<32||*s>126)continue;Met*m=&met[(big?95:0)+*s-32];quad(x-k,y,m->w*k,m->h*k,m->x/512.f,m->y/256.f,(m->x+m->w)/512.f,(m->y+m->h)/256.f);x+=m->adv*k;}}
static void stext(float x,float y,const char*s,int big,float k,int al){uint8_t c[4];memcpy(c,col,4);color(0,0,0,c[3]*3/4);text(x+1,y+1,s,big,k,al);color(c[0],c[1],c[2],c[3]);text(x,y,s,big,k,al);}
// ------------------------------------------------------------------ 3D pieces
static M4 view;static V3 eye;static float fov=62*PI/180;
static void part(int id,const M4*m,const uint8_t*c,float k,int tx,float du,float dv,int fl){float t[4]={c[0]/255.f*k,c[1]/255.f*k,c[2]/255.f*k,1};gfx_draw(vbMod,mod[id*2],mod[id*2+1],tx,m,t,du,dv,fl);}
static const uint8_t WHT[3]={255,255,255};
static void drawmap(void){float th=tanf(fov/2),tx=th*400/240*1.08f;
  for(int i=0;i<nch;i++){Chunk*c=&ch[i];V3 m=v3((c->a[0]+c->b[0])/2,(c->a[1]+c->b[1])/2,(c->a[2]+c->b[2])/2);float r=len(v3(c->b[0]-m.x,c->b[1]-m.y,c->b[2]-m.z));V3 v=xf(&view,m);float d=-v.z;
    if(d<-r||fabsf(v.x)-d*tx>r*sqrtf(1+tx*tx)||fabsf(v.y)-d*th>r*sqrtf(1+th*th))continue;M4 I=ident();gfx_draw(vbMap,c->first,c->n,tex[c->tex],&I,0,0,0,c->tex==TX_SHIP?F_CULL|F_BLEND|F_NOWRITE:F_CULL);}}
static void sky(void){static const uint8_t C[2][4][3]={{{246,214,170},{190,216,226},{108,168,208},{70,132,190}},{{236,178,168},{146,164,204},{52,82,140},{22,34,78}}};static const float el[4]={-.12f,.12f,.45f,1.3f};static Vtx v[24*4*6];int n=0;const uint8_t(*c)[3]=C[game_map];
  for(int i=0;i<12;i++)for(int j=0;j<3;j++){static const int o[6][2]={{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}};for(int k=0;k<6;k++){float a=(i+o[k][0])*PI/6;int e=j+o[k][1];float r=60;v[n++]=(Vtx){eye.x+cosf(a)*cosf(el[e])*r,eye.y+sinf(el[e])*r,eye.z+sinf(a)*cosf(el[e])*r,0,0,c[e][0],c[e][1],c[e][2],255};}}
  gfx_dyn(v,n,tex[TX_WHITE],0,F_NOWRITE|F_NOTEST);if(!game_map)return;n=0; // the lights that gave the map its name: two curtains, bright at the hem, fading upward
  for(int b=0;b<2;b++)for(int i=0;i<24;i++)for(int j=0;j<2;j++){static const int o[6][2]={{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}};for(int k=0;k<6;k++){int q=i+o[k][0],h=j+o[k][1];float u=q/24.f,a=(b?2.2f:-1.0f)+(u-.5f)*(b?2.6f:3.4f)+.16f*sinf(u*9+T*.22f+b*2)+.07f*sinf(u*23-T*.35f),e=(b?.62f:.42f)+.10f*sinf(u*6+T*.13f+b)+(h==0?0:h==1?.07f:.42f+.1f*sinf(u*17+T*.5f)),f=sinf(u*PI)*(.55f+.45f*sinf(u*31+T*.8f+b))*(b?.55f:.85f),r=58;
      static const uint8_t g[3][3]={{120,255,190},{70,240,170},{120,90,230}};v[n++]=(Vtx){eye.x+sinf(a)*cosf(e)*r,eye.y+sinf(e)*r,eye.z-cosf(a)*cosf(e)*r,0,0,g[h][0],g[h][1],g[h][2],(uint8_t)(h==2?0:h==1?210*f:60*f)};}}
  gfx_dyn(v,n,tex[TX_WHITE],0,F_BLEND|F_ADD|F_NOWRITE|F_NOTEST);}
static void gun(int w,M4 m,int skin){int k=w<0?-1-w:0;if(w<0)w=0;if(skin<=0||skin>=(w?NSKIN:NSKALL)||w>=W_POPPER){part(k?M_K1+k-1:M_W0+w,&m,WHT,1,tex[TX_WHITE],0,0,F_CULL);return;} // below 0: one of the knives
  part(k?M_KP1+(k-1)*2:M_P0+w*2,&m,WHT,1.12f,stex[skin],skin==1?m.m[0][2]*.45f+m.m[1][2]*.3f:0,0,F_CULL);part(k?M_KQ1+(k-1)*2:M_Q0+w*2,&m,WHT,1,tex[TX_WHITE],0,0,F_CULL);} // gold catches the light as it turns
static bool visible(V3 p,float r){V3 v=xf(&view,p);float th=tanf(fov/2),tx=th*400/240*1.08f,d=-v.z;return d>-r&&fabsf(v.x)-d*tx<r*2&&fabsf(v.y)-d*th<r*1.6f;}
static bool is_talking(int who);
#include "paldraw.h"
static void dude(const Look*l,int team,V3 pos,float yaw,float pitch,float crouch,float walk,float speed,int w,float dead,float kick,bool keg,float raise){
  if(!visible(add(pos,v3(0,.9f,0)),1))return;float dist=len(sub(pos,eye))/dscale;
  M4 R=mm(mt(pos.x,pos.y,pos.z),mm(ry(yaw),ms(dscale,dscale,dscale)));if(dead>0){float a=clampf(dead*3.2f,0,1);a=a*a*PI/2;R=mm(R,mm(mt(0,.16f*sinf(a),0),rx(a)));}
  bool own=l->wear&&!(plain_&&dteam>=0);const uint8_t*tc=TEAMC[team],*sk=own?handcol(l):SKINC[l->skin%10];float bob=fabsf(sinf(walk))*.045f*clampf(speed/3,0,1),dn=.42f*crouch,ho=height_off(l),vs=(1.02f+ho)/1.02f,bw=l->build%3==0?.78f:l->build%3==2?.98f:.86f;
  for(int s=-1;s<=1;s+=2){float ph=sinf(walk+(s>0?PI:0))*clampf(speed/4,0,1);M4 m=mm(R,mm(mt(s*.103f*bw/.86f,ph>0?ph*.07f:0,-ph*.20f-crouch*.05f),mm(rx(ph*.5f),ms(.90f,(1-.35f*crouch)*vs,.90f))));if(own)outfit_leg(l,&m,dist);else{part(M_LEG,&m,LEGC[l->legs&3],1.15f,tex[TX_CAMO],0,0,F_CULL);part(M_BOOT,&m,BOOTC,1,tex[TX_WHITE],0,0,F_CULL);}}
  M4 B=mm(R,mm(mt(0,bob-dn*.55f,0),mm(rz(sinf(walk)*.05f*clampf(speed/4,0,1)),ms(bw,(1-.26f*crouch)*vs,bw))));if(own)outfit_body(l,&B,dist);else{part(M_BODY,&B,CAMOC[team],1.1f,tex[TX_CAMO],0,0,F_CULL);part(M_VEST,&B,VESTC[team],1.25f,tex[TX_WHITE],0,0,F_CULL);}
  if(dband>=0||!own)part(M_SCARF,&B,dband>=0&&(!own||dteam<0||dteam==team)?BANDC[dband]:tc,1.05f,tex[TX_WHITE],0,0,0); // somebody in own clothes: rivals see the color of the team on the bandana
  if(own&&dteam>=0){M4 k=mm(B,mm(mt(0,-.14f,0),ms(1.10f,1.10f,1.10f)));part(M_WAIST,&k,tc,1.15f,tex[TX_WHITE],0,0,F_CULL);}
  M4 H=mm(R,mm(mt(0,1.02f+ho+bob*1.4f-dn,0),mm(rx(clampf(pitch,-.9f,.9f)*.6f),mt(0,-1.02f,0))));ov_t=dface==1&&fmodf(T,.28f)<.16f;olive_=suit_of(l)==9;head(l,H,dist,dead>0?3:raise>0?1:0,own?outfit_hat(l):0,own?CLOTH[l->out[(l->wear-1)%O_N].c2%NCLOTH]:WHT);ov_t=olive_=false;
  // ball hands float beside the body; they hold whatever is out
  M4 A=mm(R,mm(mt(0,.95f+ho+bob-dn,0),mm(rx(pitch+kick*2),mt(0,-.95f,0))));bool two=w>=W_ZIPPER&&w<W_POPPER;
  V3 r=v3(.21f,.80f,-.36f),q=two?v3(.10f,.86f,-.62f):w==W_PIP||w==W_THUMPER?v3(.13f,.77f,-.38f):v3(-.30f,.62f,-.10f+sinf(walk)*.12f);if(w==0)r=v3(.27f,.74f,-.30f),r.z-=kick*2.2f;if(raise>0){r=v3(.36f,1.5f+sinf(T*9)*.08f,-.05f);q=v3(-.36f,1.5f+sinf(T*9+1)*.08f,-.05f);}
  if(dead>0){r=v3(.5f,.7f,.05f);q=v3(-.5f,.6f,.05f);w=-1;}
  M4 a=mm(A,mt(r.x,r.y,r.z)),b=mm(A,mt(q.x,q.y,q.z));part(M_HAND,&a,sk,1,tex[TX_WHITE],0,0,F_CULL);part(M_HAND,&b,sk,1,tex[TX_WHITE],0,0,F_CULL);
  if(w>=0&&raise<=0)gun(w==0?-1-l->knife:w,mm(A,mt(r.x,r.y+(w==0?0:.09f),r.z-.02f)),dskin);
  if(keg){M4 k=mm(B,mm(mt(0,.66f,.25f),mm(rx(PI/2),ms(.8f,.8f,.8f))));part(M_KEG,&k,WHT,1,tex[TX_WHITE],0,0,F_CULL);}}
static Vtx bv[160*6+64*6];
static int bill(int n,V3 p,float s,const uint8_t*c,float a){V3 r=v3(view.m[0][0],view.m[0][1],view.m[0][2]),u=v3(view.m[1][0],view.m[1][1],view.m[1][2]);static const float o[6][2]={{-1,-1},{1,-1},{1,1},{-1,-1},{1,1},{-1,1}};for(int k=0;k<6;k++){V3 q=add(p,add(mul(r,o[k][0]*s),mul(u,o[k][1]*s)));bv[n++]=(Vtx){q.x,q.y,q.z,o[k][0]*.5f+.5f,o[k][1]*.5f+.5f,c[0],c[1],c[2],(uint8_t)clampf(a,0,255)};}return n;}
static int flat(int n,V3 p,V3 nn,float s,int g,int a){V3 r=fabsf(nn.y)>.5f?v3(1,0,0):v3(-nn.z,0,nn.x),u=fabsf(nn.y)>.5f?v3(0,0,-1):v3(0,1,0);static const float o[6][2]={{-1,-1},{1,-1},{1,1},{-1,-1},{1,1},{-1,1}};for(int k=0;k<6;k++){V3 q=add(add(p,mul(nn,.015f)),add(mul(r,o[k][0]*s),mul(u,o[k][1]*s)));bv[n++]=(Vtx){q.x,q.y,q.z,o[k][0]*.5f+.5f,o[k][1]*.5f+.5f,g,g,g,a};}return n;}
static void setcam(V3 e,float yaw,float pitch,float f){eye=e;fov=f;view=mm(mm(rx(-pitch),ry(-yaw)),mt(-e.x,-e.y,-e.z));gfx_camera(&view,f);}
static void spawnp(V3 p,V3 v,float life,float size,int r,int g,int b,int kind){Part*q=&pt[pn++%160];*q=(Part){p,v,0,life,size,{r,g,b,255},kind};}
static float fr(float a){return a*(rand()%2001-1000)/1000.f;}
static const uint8_t HENC[4][3]={{250,246,236},{176,104,58},{72,62,66},{226,184,124}};
static void hen(int i){Chick*c=&G.chick[i];if(c->gone>0||!visible(c->pos,.4f))return;float d=len(sub(c->pos,eye));if(d>42)return;const uint8_t*f=HENC[c->col&3];bool run=c->panic>0;
  float pk=c->wait>0&&!run?fmaxf(0,sinf(T*3.1f+i*1.7f))*fabsf(sinf(T*9+i)):0;M4 R=mm(mt(c->pos.x,c->pos.y+(run?fabsf(sinf(c->walk))*.05f:0),c->pos.z),ry(c->yaw)),B=mm(R,mm(mt(0,.13f,0),mm(rx(-pk*.85f),mm(rz(sinf(c->walk)*.07f),mt(0,-.13f,0)))));
  part(M_CHICKEN,&B,f,1,tex[TX_WHITE],0,0,F_CULL);if(d<22)part(M_CHICKBITS,&B,WHT,1,tex[TX_WHITE],0,0,F_CULL);
  for(int s=-1;s<=1;s+=2){if(d<22||run){M4 w=mm(B,mm(mt(s*.112f,.285f,.01f),rz(s*(run?.9f+.8f*sinf(T*34+i):.06f))));part(M_CHICKWING,&w,f,1,tex[TX_WHITE],0,0,F_CULL);}if(d<22){M4 l=mm(R,mm(mt(s*.045f,.13f,.012f),mm(rx(sinf(c->walk+(s>0?PI:0))*(c->wait>0?0:.6f)),mt(0,-.13f,0))));part(M_CHICKFOOT,&l,WHT,1,tex[TX_WHITE],0,0,F_CULL);}}}
static void world(int hide){
  sky();drawmap();int n=0;dteam=G.human>=0?G.p[0].team:-1;plain_=S.plain;
  for(int i=0;i<48;i++)if(holes[i].t>0&&len(sub(holes[i].p,eye))<25)n=flat(n,holes[i].p,holes[i].n,.035f,20,200);
  for(int i=0;i<G.n;i++){Player*p=&G.p[i];if(i==hide||(!p->alive&&p->deadT>.5f))continue;if(visible(p->pos,1)){float y=p->pos.y;n=flat(n,v3(p->pos.x,y,p->pos.z),v3(0,1,0),.36f,0,130);}}
  for(int i=0;i<NCHICK;i++)if(G.chick[i].gone<=0&&visible(G.chick[i].pos,.4f)&&len(sub(G.chick[i].pos,eye))<25)n=flat(n,G.chick[i].pos,v3(0,1,0),.17f,0,120);
  if(n)gfx_dyn(bv,n,tex[TX_BLOB],0,F_BLEND|F_NOWRITE);
  for(int i=0;i<G.n;i++){Player*p=&G.p[i];if(i==hide)continue;if(!p->alive&&p->deadT>9)continue;if(G.human<0&&hypotf(p->pos.x-24,p->pos.z-28.6f)<4.6f)continue;float sp=sqrtf(p->vel.x*p->vel.x+p->vel.z*p->vel.z);dskin=p->cur>=0&&p->cur<W_POPPER?p->skin[p->cur]:0;dband=p->band%NBAND;dface=st==ST_GAME&&is_talking(i);bool cheer=G.phase>=PH_END&&p->alive&&p->team==G.winner;
    dude(&p->look,p->team,p->pos,p->yaw,p->useT>0?-.5f:p->pitch,p->alive?p->crouch:0,p->walk,p->ground?sp:0,p->cur,p->alive?0:p->deadT+.01f,p->kick,G.carrier==i,cheer?1:0);}dskin=0;dband=dteam=-1;dface=0;
  for(int i=0;i<NCHICK;i++)hen(i);
  for(int i=0;i<16;i++)if(G.drop[i].on){M4 m=mm(mt(G.drop[i].pos.x,G.drop[i].pos.y+.08f,G.drop[i].pos.z),mm(ry(i*2.1f),rz(PI/2)));if(visible(G.drop[i].pos,.6f))gun(G.drop[i].w,m,G.drop[i].skin);}
  for(int i=0;i<16;i++)if(G.nade[i].on){V3 q=G.nade[i].pos;M4 m=mm(mt(q.x,q.y,q.z),mm(rx(G.time*11),rz(G.time*7)));gun(G.nade[i].type,m,0);}
  if(G.planted||G.kegDown){M4 m=mm(mt(G.keg.x,G.keg.y,G.keg.z),mm(ry(.6f),ms(1.1f,1.1f,1.1f)));if(!(G.phase>=PH_END&&G.winner==RUSTLER&&G.reason==1)){part(M_KEG,&m,WHT,1,tex[TX_WHITE],0,0,F_CULL);if(G.planted){static const uint8_t on[3]={255,60,40},of[3]={110,30,26},ok[3]={80,230,110};part(M_LAMP,&m,G.defused?ok:G.beep>.12f&&G.beep<clampf(G.kegT/34,.12f,1)-.1f?of:on,1.3f,tex[TX_WHITE],0,0,0);}}}}
static void fx(void){int n=0; // smoke, sparks and tracers, after everything solid
  for(int i=0;i<6;i++)if(G.smoke[i].on){Smoke*s=&G.smoke[i];float in=clampf((16-s->t)*1.4f,0,1),out=clampf(s->t/2,0,1);for(int k=0;k<9;k++){float a=k*2.4f+i,h=(k%3)*.75f-.5f,r=(k==0?0:1.25f)*in;V3 p=add(s->pos,v3(cosf(a+T*.08f)*r,h*in+.15f*sinf(T*.6f+k),sinf(a+T*.08f)*r));uint8_t g=205+(k*13)%40;uint8_t c[3]={g,g,g};n=bill(n,p,(1.75f)*(.4f+.6f*in),c,250*out);}}
  if(n)gfx_dyn(bv,n,tex[TX_BLOB],0,F_BLEND|F_NOWRITE);n=0;
  for(int i=0;i<160;i++)if(pt[i].life>0){float k=pt[i].t/pt[i].life;n=bill(n,pt[i].p,pt[i].size*(pt[i].kind==1?1+k*1.6f:1-k*.6f),pt[i].c,255*(1-k)*(pt[i].kind==1?.75f:1));}
  for(int i=0;i<G.n;i++){Player*p=&G.p[i];if(p->alive&&p->flash>.3f&&p->cur>0&&!(i==G.human&&hitT>-99&&!spec&&st==ST_GAME)){static const uint8_t c[3]={255,226,130};n=bill(n,add(add(p->pos,v3(0,.9f+height_off(&p->look)-.42f*p->crouch,0)),mul(fwd(p->yaw,p->pitch),1.05f)),.24f,c,255);}}
  if(n)gfx_dyn(bv,n,tex[TX_BLOB],0,F_BLEND|F_NOWRITE);n=0;
  for(int i=0;i<24;i++)if(tr[i].t>0){V3 d=norm(sub(tr[i].b,tr[i].a)),s=mul(norm(v3(d.y*(eye.z-tr[i].a.z)-d.z*(eye.y-tr[i].a.y),d.z*(eye.x-tr[i].a.x)-d.x*(eye.z-tr[i].a.z),d.x*(eye.y-tr[i].a.y)-d.y*(eye.x-tr[i].a.x))),.012f);V3 v[6]={add(tr[i].a,s),sub(tr[i].a,s),sub(tr[i].b,s),add(tr[i].a,s),sub(tr[i].b,s),add(tr[i].b,s)};for(int k=0;k<6;k++)bv[n++]=(Vtx){v[k].x,v[k].y,v[k].z,0,0,255,232,160,(uint8_t)(tr[i].t/.08f*170)};}
  if(n)gfx_dyn(bv,n,tex[TX_WHITE],0,F_BLEND|F_NOWRITE);}
static void snowfall(void){if(!game_map||under_roof(eye))return;int n=0;for(int i=0;i<70;i++){float f=T*(.5f+(i%5)*.09f);V3 p=v3(fmodf(i*7.31f+T*.55f+sinf(T*.6f+i)*.3f,16),fmodf(i*3.77f+64000-f,7),fmodf(i*5.13f+T*.2f,16));p.x=eye.x-8+fmodf(p.x-eye.x+1600,16);p.z=eye.z-8+fmodf(p.z-eye.z+1600,16);p.y=eye.y-3+fmodf(p.y-eye.y+700,7);if(p.y<0||len(sub(p,eye))<.8f)continue;static const uint8_t w[3]={255,255,255};n=bill(n,p,.022f+(i%3)*.008f,w,200);}
  if(n)gfx_dyn(bv,n,tex[TX_BLOB],0,F_BLEND|F_NOWRITE);}
#define INSP 3.6f
static int whl;static float whT;static float inspT;static int inspW;   // looking at the thing in hand: seconds so far, 0: not
static float smo(float a,float b,float t){t=clampf((t-a)/(b-a),0,1);return t*t*(3-2*t);}static float mixf(float a,float b,float t){return a+(b-a)*t;}
static void viewmodel(Player*p){if(p->cur==W_STORK&&p->scoped)return;
  float dip=p->swap>0?p->swap/.45f*.3f:0;if(p->reload>0){float k=p->reload/WD[p->cur].reload;dip=.16f*sinf(k*PI);}float am=p->scoped?1:0;static float aim;aim+=(am-aim)*.25f;
  float s=.42f,bx=sinf(bobT)*.010f*(1-aim*.8f),by=-fabsf(cosf(bobT))*.010f*(1-aim*.8f);bool melee=p->cur==0,nade=p->cur>=W_POPPER;
  V3 o=v3(.095f*(1-aim*.98f)+bx+swayx,(p->cur<W_ZIPPER?-.082f:-.098f)+aim*(p->cur<W_ZIPPER?.03f:.045f)+by-dip*.5f+swayy,-.20f+p->kick*.35f+(melee?-.12f*p->flash:0));
  float I=inspT>0&&p==&G.p[0]?smo(0,.4f,inspT)*(1-smo(INSP-.4f,INSP,inspT)):0,yb=melee&&p->look.knife?.95f+p->flash*.9f:0,xb=melee?p->look.knife?.62f-p->flash*.5f:.7f-p->flash*1.1f:0; // I: how much it is held up to look at
  if(I>0){static const float LN[W_POPPER]={.40f,.30f,.45f,.74f,1.03f,1.06f,1.02f,1.37f};float t=smo(1.45f,2.05f,inspT);o=v3(mixf(o.x,mixf(.075f,-.075f,t)*LN[p->cur]*1.35f,I),mixf(o.y,-.045f,I),mixf(o.z,-.25f-.17f*LN[p->cur],I));yb=mixf(yb,mixf(1.28f,-1.28f,t)+sinf(inspT*2.2f)*.12f,I);xb=mixf(xb,.10f+(melee&&p->look.knife?2*PI*t:0),I);}
  M4 inv=mm(mt(eye.x,eye.y,eye.z),mm(ry(p->yaw),rx(p->pitch+p->kick*.75f)));
  M4 g=mm(inv,mm(mt(o.x,o.y,o.z),mm(mm(ry(yb),rx(xb+p->kick*1.6f+(melee&&p->look.knife?0:dip*1.6f))),mm(rz(p->reload>0?dip*2:0),ms(s,s,s)))));
  M4 h=mm(g,mt(0,-.075f,.02f));part(M_HAND,&h,handcol(&p->look),1,tex[TX_WHITE],0,0,F_CULL);
  if(!melee&&!nade&&I<.05f){bool two=p->cur>=W_ZIPPER;M4 h2=mm(g,two?mt(-.01f,-.055f-(p->reload>0?dip*1.2f:0),-.32f):mt(-.06f,-.10f,.0f));part(M_HAND,&h2,handcol(&p->look),1,tex[TX_WHITE],0,0,F_CULL);}
  gun(p->cur?p->cur:-1-p->look.knife,g,p->cur<W_POPPER?p->skin[p->cur]:0);
  if(p->flash>.3f&&p->cur>0&&!nade){static const float L[]={0,.24f,.37f,.43f,.64f,.67f,.68f,.96f};V3 m=xf(&g,v3(0,.035f,-L[p->cur]-.03f));static const uint8_t c[3]={255,226,130};int n=bill(0,m,.05f+.03f*p->flash,c,255);gfx_dyn(bv,n,tex[TX_BLOB],0,F_BLEND|F_NOWRITE);}}
// ------------------------------------------------------------------ setup
static const char*const MAPN[3]={"Mesa","Aurora","Surprise"};
static void loadmap(int m){static uint8_t*d[2];static int vb_[2],now=-1;m&=1;gfx_far=m?150:90;if(m==now)return;if(!d[m]){int n;d[m]=plat_load(m?"aurora.bin":"map.bin",&n);int*h=(int*)d[m];vb_[m]=gfx_vbuf((Vtx*)(d[m]+12+h[0]*24+h[1]*36),h[2]);}now=m;int*h=(int*)d[m];nch=h[1];ch=(Chunk*)(d[m]+12+h[0]*24);vbMap=vb_[m];map_use(m,(Box*)(d[m]+12),h[0]);}
static void migrate(void){Save5 o;SaveV1 v;if(plat_load_save(&o,sizeof o)&&o.magic==0x465A4B36){Look*l=ME;memcpy(l->name,o.me.name,10);
    // the old hat-or-hair number becomes hair or a hat of its own, the colors move to the new lists
    static const uint8_t TO[12]={15,15,10,1,11,2,13,12,0,6,9,4},HC[12]={0,1,2,3,4,5,6,7,8,9,10,11};l->skin=o.me.skin%10;l->eyes=o.me.eyes==4?0:o.me.eyes;l->mouth=o.me.mouth;l->top=o.me.top;l->iris=o.me.iris;l->nose=o.me.nose;l->lines=o.me.lines;l->glass=o.me.glass;l->glasscol=o.me.glasscol;l->mask=o.me.mask;l->maskcol=o.me.maskcol;l->brow=o.me.brow;l->browh=o.me.browh;l->beard=o.me.beard;l->beardcol=HC[o.me.beardcol%12];l->height=o.me.height;l->legs=o.me.legs;l->hair=0;
    int h=hair_index(l->top);if(h){l->hair=h;l->haircol=HC[o.me.topcol%12];l->top=0;}else l->topcol=TO[o.me.topcol%12];
    memcpy(&S.mode,o.f,sizeof o.f);S.owned=o.owned;S.split=o.split;S.wins=o.wins;S.crates[0]=o.crates;S.crates[1]=o.wins/5;S.crates[2]=o.wins/10;memcpy(S.paint,o.paint,W_POPPER);default_outfits(l);clean_look(l);}
  else{S.mode=plat_new3ds()?0:1;if(plat_load_save(&v,sizeof v)&&v.magic==0x465A4B31){memcpy(ME->name,v.me.name,10);ME->skin=v.me.f[0]%10;memcpy(&S.mode,v.rest,sizeof v.rest);}default_outfits(ME);clean_look(ME);}}
#include "talk.h"
void app_init(void){static const char*TN[TX_N]={"concrete","brick","corr","planks","crate","asphalt","tile","metal","plaster","signs","white","faces","font","blob","camo","iris","beard","snow","ice","hull","deck","ship","jersey","suits","letters","grape"};for(int i=0;i<TX_N;i++)tex[i]=gfx_tex(TN[i],i==TX_SHIP?2:i<11||i==TX_CAMO||(i>=TX_SNOW&&i<TX_SHIP));texLogo=gfx_tex("logo",false);for(int i=1;i<NSKALL;i++){char b[12];snprintf(b,12,"skin%d",i);stex[i]=gfx_tex(b,true);}
  int n;loadmap(0);void*hd;vbMod=gfx_vfile("models.bin",&hd);mod=(int*)hd+2;met=plat_load("font.met",&n);
  Save s;if(plat_load_save(&s,sizeof s)&&s.magic==S.magic){S=s;S.npals=S.npals<1?1:S.npals>NPALS?NPALS:S.npals;S.cur=S.cur<0||S.cur>=S.npals?0:S.cur;for(int i=0;i<S.npals;i++)clean_look(&S.pals[i]);}else migrate();
  dlg_init();G.rng=1234567;game_start(&G,5,0,1,7,0);plat_music(S.music);}
static void save(void){plat_save(&S,sizeof S);}
static void say(const char*s,float t){snprintf(msg,64,"%s",s);msgT=t;}
static void snd3(int s,V3 p,float v,float pitch){V3 d=xf(&view,p);float l=len(d);float k=v/(1+l*l*.012f);if(k<.02f)return;plat_play(s,k,clampf(d.x/(l+1),-1,1)*.8f,pitch);}
static int won[3];static int nown(void){int n=0;for(int i=1;i<NSKIN;i++)n+=S.owned>>i&1;return n;}
static bool PT_eat;
#include "crates.h"
#include "calls.h"
static void events(void){int me=G.human;static const int GS[]={S_SPANNER,S_PIP,S_THUMPER,S_ZIPPER,S_BARNDOOR,S_CLATTER,S_STEADY,S_STORK};bool inGame=st==ST_GAME||st==ST_PAUSE;
  for(int i=0;i<G.nev;i++){Event*e=&G.ev[i];bool mine=inGame&&e->a==me&&me>=0;float pv=.95f+.1f*(rand()%100)/100;
    if(e->type==EV_IMPACT){holes[hn++%48]=(Hole){e->p,e->q,12};for(int k=0;k<3;k++)spawnp(e->p,add(mul(e->q,1.5f),v3(fr(1),fr(1)+.8f,fr(1))),.3f,.05f,210,196,170,0);spawnp(e->p,mul(e->q,.4f),.4f,.10f,190,180,165,1);}
    if(e->type==EV_SHOT&&e->w){V3 a=e->p;if(!mine)a=add(a,add(mul(norm(sub(e->q,e->p)),.9f),v3(0,-.35f,0)));else a=add(a,add(v3(view.m[0][0]*.1f,-.1f,view.m[0][2]*.1f),mul(norm(sub(e->q,e->p)),.5f)));tr[tn++%24]=(Tracer){a,e->q,.08f};}
    if(e->type==EV_POP)for(int k=0;k<22;k++)spawnp(e->p,v3(fr(5),fr(3)+3,fr(5)),.6f,.28f,k%3?250:90,k%3?170:80,k%3?70:80,k&1);
    if(e->type==EV_BOOM){for(int k=0;k<80;k++)spawnp(add(e->p,v3(fr(1),fr(1),fr(1))),v3(fr(9),fr(6)+7,fr(9)),1.4f,.8f,k%2?255:240,k%2?240:150,k%2?210:70,k&1);shake=1;}
    if(e->type==EV_FLASH)spawnp(e->p,v3(0,0,0),.15f,1.5f,255,255,255,1);
    if(e->type==EV_HIT){for(int k=0;k<5;k++)spawnp(e->p,v3(fr(2),fr(1)+2,fr(2)),.45f,.07f,255,240,200,0);} // confetti puffs, no blood
    if(e->type==EV_KILL)for(int k=0;k<14;k++)spawnp(add(e->p,v3(0,.8f,0)),v3(fr(3),fr(2)+3,fr(3)),.8f,.09f,TEAMC[G.p[e->b].team][0],TEAMC[G.p[e->b].team][1],TEAMC[G.p[e->b].team][2],0);
    if(e->type==EV_FEATHER)for(int k=0;k<20;k++){const uint8_t*c=HENC[e->b&3];spawnp(add(e->p,v3(fr(.1f),fr(.1f),fr(.1f))),v3(fr(1.6f),fr(1)+1.9f,fr(1.6f)),1.1f,.075f,c[0],c[1],c[2],2);}
    if(!inGame)continue;
    switch(e->type){
      case EV_SHOT:if(mine)plat_play(GS[e->w],.75f,0,pv);else snd3(GS[e->w],e->p,.9f,pv);break;
      case EV_HIT:if(mine&&e->b!=me){plat_play(e->w?S_HEAD:S_HIT,.6f,0,1);hitT=.16f;}if(e->b==me){plat_play(S_HURT,.6f,0,pv);shake+=.12f;}break;
      case EV_KILL:if(mine&&e->b!=me){killT=1.6f;speak(0,SAY_GOOD,.5f);}else if(e->a>0&&e->a!=e->b&&rand()%3==0)speak(e->a,SAY_GOOD,.6f);else if(e->b>0&&rand()%4==0)speak(e->b,SAY_BAD,.2f);if(e->b==me)speak(0,SAY_BAD,.4f);if(e->b==me){spec=1;crouchT=false;shopOpen=0;}break;
      case EV_BOOM:plat_play(S_BOOM,1,0,1);break;case EV_POP:snd3(S_POP,e->p,1.2f,pv);break;case EV_SMOKE:snd3(S_SMOKE,e->p,.8f,1);break;case EV_FLASH:snd3(S_FLASH,e->p,1,1);break;
      case EV_STEP:if(mine)plat_play(S_STEP,.12f,0,pv);else snd3(S_STEP,e->p,.55f,pv);break;case EV_RELOAD:if(mine)plat_play(S_RELOAD,.5f,0,2.2f/WD[e->w].reload);else snd3(S_RELOAD,e->p,.3f,1);break;
      case EV_SWAP:if(mine)plat_play(S_SWAP,.4f,0,1);break;case EV_EMPTY:if(mine)plat_play(S_EMPTY,.5f,0,1);break;case EV_BUY:if(mine)plat_play(S_BUY,.6f,0,1);break;
      case EV_PLANT:if(e->b){plat_play(S_PLANT,.8f,0,1);char b[64];snprintf(b,64,"The bomb is planted on pad %d!",G.plantSite+1);say(b,3);}else snd3(S_SWAP,e->p,.8f,.7f);break;
      case EV_DEFUSE:if(e->b)plat_play(S_DEFUSE,.8f,0,1);else snd3(S_SWAP,e->p,.8f,1.3f);break;case EV_BEEP:snd3(S_BEEP,e->p,.7f,1+.3f*(1-clampf(G.kegT/40,0,1)));break;case EV_BOUNCE:snd3(S_BOUNCE,e->p,.5f,pv);break;
      case EV_KEG:if(e->b){if(mine)say("You have the bomb. Plant it on a pad.",3);}else if(G.p[me].team==RUSTLER)say("The bomb was dropped!",2.5f);break;
      case EV_ROUND:if(e->a>=0){speak(anyone(G.winner,true),SAY_WIN,.9f);speak(0,G.winner==G.p[me].team?SAY_WIN:SAY_LOSE,1.6f);}if(e->a<0){if(G.round==1)speak(0,SAY_START,.6f);else speak(anyone(-1,true),SAY_START,.6f);plat_play(S_GO,.6f,0,1);shopOpen=0;say(G.p[me].team==RUSTLER?(G.carrier==me?"Plant the bomb on pad 1 or pad 2":"Protect the bomb carrier"):"Guard both pads",3);}break;
      case EV_CLUCK:snd3(e->b?S_SQUAWK:S_CLUCK,e->p,e->b?.6f:.4f,pv*(1+.04f*(e->a%5)));break;case EV_CALL:heard(e->a,e->w,e->p);break;case EV_FEATHER:snd3(S_SQUAWK,e->p,.9f,1.25f*pv);break;
      case EV_WIN:earn();save();plat_play(S_WIN,.8f,0,1);break;case EV_LOSE:plat_play(S_LOSE,.8f,0,1);break;}}}
// ------------------------------------------------------------------ input and updates
static void tone(void){plat_play(S_MENU,.4f,0,1);}
static bool hit(const Pad*p,float x,float y,float w,float h){return p->touchDown&&p->tx>=x&&p->tx<x+w&&p->ty>=y&&p->ty<y+h;}
static int step(int v,int d,int n){return (v+d+n)%n;}
static bool hello;static Input H;static int lastPhase,lastRound;
static bool dragging;static int dx0,dy0;
static void begin_(void){memset(won,0,sizeof won);memset(bub,0,sizeof bub);hush_=3;hello=false;st=ST_GAME;spec=0;shopOpen=1;cursor=0;crouchT=false;lastRound=0;memset(pt,0,sizeof pt);memset(holes,0,sizeof holes);plat_music(false);}
static void start(void){save();loadmap(S.map==2?(int)(frames/7)&1:S.map);G.rng=(uint32_t)(T*1000)*2654435761u+frames;game_start(&G,S.per,S.side==2?(frames&1):S.side,S.skill,S.first,ME);memcpy(G.p[0].paint,S.paint,W_POPPER);G.p[0].skin[W_PIP]=S.paint[W_PIP];G.p[0].skin[0]=S.paint[0];begin_();lastPhase=-1;H=(Input){0,0,G.p[0].yaw,0,0,-1};net_match(&G);}
static void attract(void){loadmap(0);memset(bub,0,sizeof bub);G.rng+=99;game_start(&G,5,0,1,7,0);plat_music(S.music);}
static bool buy(int it){if(net_mode!=NET_GUEST)return game_buy(&G,0,it);if(can_buy(&G,0,it))return false;net_buy(it);return true;}
static bool autoin; // tests: the bot brain holds the buttons
static void play(const Pad*p,float dt){Player*me=&G.p[0];if(autoin){autoin=false;lastRound=G.round;return;}
  if(G.round!=lastRound){lastRound=G.round;H.yaw=me->yaw;H.pitch=0;spec=0;shopOpen=1;crouchT=false;memset(holes,0,sizeof holes);if(G.swapped==1&&G.round>1){G.swapped=2;say("Switching sides!",3);}}
  if(G.phase==PH_MATCH){if(net_mode==NET_GUEST){if(p->down&(K_B|K_START)){net_close(0);st=ST_TITLE;sel=0;attract();}}else if(p->down&(K_A|K_START)){if(net_mode){net_lobby();st=ST_LOBBY;sel=7;}else st=ST_TITLE,sel=0;attract();}return;}
  if(p->down&K_START){st=ST_PAUSE;sel=0;tone();return;}
  if(G.phase<=PH_PLANTED&&hush_<-9&&rand()%240==0)speak(anyone(rand()%3?me->team:-1,true),SAY_ARRIVE,0);if(G.round==1&&G.phase==PH_BUY&&!hello){hello=true;speak(0,SAY_ARRIVE,1);}
  H.want=-1;int b=0;H.mx=p->cx;H.mz=p->cy;float lx=0,ly=0;uint32_t d=p->down,h=p->held;bool m1=S.mode==1;
  bool shop=shopOpen&&can_buy(&G,0,W_POPPER)!=1;if(!shop)shopOpen=0;
  if(shop){ // buying uses the d-pad and A, or touch
    if(d&K_RIGHT)cursor=step(cursor,1,12);if(d&K_LEFT)cursor=step(cursor,-1,12);if(d&K_DOWN)cursor=step(cursor,4,12);if(d&K_UP)cursor=step(cursor,-4,12);
    if((d&K_A)&&!m1)if(!buy(cursor+1))plat_play(S_EMPTY,.5f,0,1);
    for(int i=0;i<12;i++)if(hit(p,4+(i%4)*79,34+(i/4)*58,75,54)){cursor=i;if(!buy(i+1))plat_play(S_EMPTY,.5f,0,1);}
    if(hit(p,230,210,86,28))shopOpen=0;
  }else{
    if(d&K_SELECT&&!m1&&can_buy(&G,0,W_POPPER)!=1)shopOpen=1;
    if(!whTouch){for(int i=0;i<6;i++)if(hit(p,204,4+i*26,112,24)){int w=i==0?me->primary:i==1?me->pistol:i==2?W_SPANNER:W_POPPER+i-3;if(w||i==2)H.want=w;}
    if(hit(p,204,162,112,24))b|=IN_RELOAD;if(hit(p,204,188,112,24)&&can_buy(&G,0,W_POPPER)!=1)shopOpen=1;else if(hit(p,204,214,112,24)){whTouch=true;PT_eat=true;}}
    if(!m1){if(h&K_A)b|=IN_USE;int nd=d&K_ZR?1:0;if(nd){int c=me->cur>=W_POPPER?me->cur-W_POPPER:(nd>0?-1:3);for(int k=0;k<3;k++){c=(c+nd+3)%3;if(me->nades[c]){H.want=W_POPPER+c;break;}}}}
  }
  bool wt=whTouch;if(PT_eat)PT_eat=false;else wheel(p,shop,m1,dt);if(wt)H.want=-1;
  if(m1){if(h&K_X)ly+=1;if(h&K_B)ly-=1;if(h&K_A)lx+=1;if(h&K_Y)lx-=1;if(!shop&&!wt){if(h&K_UP)b|=IN_USE;if(d&K_RIGHT)H.want=next_weapon(me,1);if(d&K_LEFT)b|=IN_RELOAD;if(d&K_DOWN)crouchT=!crouchT;}if(h&K_SELECT)b|=IN_JUMP;}
  else{lx=p->sx;ly=p->sy;if(h&K_B)b|=IN_JUMP;if(h&K_Y)b|=IN_RELOAD;if(d&K_X)H.want=next_weapon(me,1);if(h&K_ZL)b|=IN_CROUCH;}
  static bool rl;bool re=b&IN_RELOAD;if(re&&!rl&&can_look(me))look_at_it();rl=re;if(inspT>0){b&=~IN_RELOAD;if(h&(K_R|K_L))inspT=0;}
  if(h&K_R)b|=IN_FIRE;if(h&K_L)b|=IN_AIM;if(crouchT)b|=IN_CROUCH;if(b&IN_JUMP)crouchT=false;
  static float ramp;float mag=sqrtf(lx*lx+ly*ly);ramp=mag>.1f?clampf(ramp+dt*2.6f,.45f,1):.45f;
  float slow=me->scoped?(me->cur==W_STORK?.22f:.55f):1;float sens=(1.3f+S.sens*.38f)*slow*(m1?ramp:.5f+.5f*ramp);
  if(S.assist&&me->alive){V3 e=v3(me->pos.x,me->pos.y+eye_h(me),me->pos.z),f=fwd(H.yaw,H.pitch);float best=.985f;int bi=-1;for(int i=1;i<G.n;i++){Player*q=&G.p[i];if(!q->alive||q->team==me->team)continue;V3 t=sub(add(q->pos,v3(0,.95f-.3f*q->crouch,0)),e);float l=len(t),c=dot(mul(t,1/l),f);if(l<35&&c>best&&los(&G,e,add(e,t),true)){best=c;bi=i;}}
    if(bi>=0){sens*=.55f;if(mag>.1f||fabsf(p->cx)+fabsf(p->cy)>.3f){V3 t=sub(add(G.p[bi].pos,v3(0,.95f,0)),e);float ty=atan2f(-t.x,-t.z),dy=ty-H.yaw;while(dy>PI)dy-=2*PI;while(dy<-PI)dy+=2*PI;H.yaw+=clampf(dy,-.55f*dt,.55f*dt);}}}
  H.yaw-=lx*sens*dt;H.pitch+=ly*sens*.75f*dt*(S.invert?-1:1);
  if(S.gyro==2||(S.gyro==1&&me->scoped)){H.yaw+=p->gx*slow;H.pitch+=p->gy*slow;}
  if(p->touchDown){dragging=!shop&&!wt&&!whTouch&&p->tx<202;dx0=p->tx;dy0=p->ty;}if(p->touch&&dragging){float k=(.0035f+S.sens*.0011f)*slow;H.yaw-=(p->tx-dx0)*k;H.pitch-=(p->ty-dy0)*k*(S.invert?-1:1);dx0=p->tx;dy0=p->ty;}if(!p->touch)dragging=false;
  H.pitch=clampf(H.pitch,-1.4f,1.4f);H.buttons=b;swayx+=(clampf(lx*.02f,-.02f,.02f)-swayx)*.15f;swayy+=(clampf(-ly*.012f,-.02f,.02f)-swayy)*.15f;
  if(!me->alive&&spec&&me->deadT>1.5f&&(d&(K_R|K_A))){int k=spec;for(int j=0;j<G.n;j++){k=(k+1)%G.n;if(k&&G.p[k].alive&&G.p[k].team==me->team){spec=k;break;}}}
  float sp=sqrtf(me->vel.x*me->vel.x+me->vel.z*me->vel.z);if(me->ground&&sp>.5f)bobT+=dt*sp*2.4f;}
#include "maker.h"
#define NOPT 10
// the game browser: a quick way in, then the games, then back
static int bestroom(void){int b=-1,bs=0;for(int i=0;i<net_nrooms;i++){Room*r=&net_rooms[i];if(r->ver==NET_VERSION&&r->n<r->max){int s=r->n*2+!r->game;if(s>bs)bs=s,b=i;}}return b;}
static int findtop(void){int t=sel-2,m=net_nrooms+2-5;if(t>m)t=m;return t<0?0:t;}
static void menus(const Pad*p,float dt){if(st==ST_FIND&&sel>net_nrooms+1)sel=net_nrooms+1;uint32_t d=p->down;if(st==ST_SKINS||st==ST_CRATE||st==ST_BOXES){skins(p,dt);return;}if(st==ST_MAKER){if(!maker_update(p,dt)){st=ST_TITLE;sel=2;}return;}if(st==ST_SAY){if(!say_update(p,dt))st=ST_MAKER;return;}int n=st==ST_TITLE?8:st==ST_FIND?net_nrooms+2:st==ST_ONLINE?5:st==ST_LOBBY?(net_mode==NET_HOST&&net_state==NS_LOBBY?8:1):st==ST_SETUP?6:st==ST_OPT?NOPT:st==ST_PAUSE?3:1;int old=sel;
  if(d&K_DOWN)sel=step(sel,1,n);if(d&K_UP)sel=step(sel,-1,n);if(old!=sel)tone();int dir=(d&K_RIGHT)?1:(d&K_LEFT)?-1:0;bool ok=d&(K_A|K_START);bool back=d&K_B;
  float rh=st==ST_TITLE?26.5f:st==ST_OPT?20.5f:st==ST_SETUP?29:st==ST_LOBBY&&n>1?24:34,y0=st==ST_TITLE?26:st==ST_LOBBY&&n>1?26:30;
  for(int i=0;i<n;i++)if(st!=ST_HELP&&st!=ST_FIND&&hit(p,20,y0+i*rh,280,rh-3)){sel=i;tone();if(st==ST_TITLE||st==ST_PAUSE||st==ST_ONLINE||(st==ST_LOBBY&&n==1))ok=true;else dir=p->tx<160&&p->tx>110?-1:1;if((st==ST_SETUP&&i==5)||(st==ST_LOBBY&&i==7)||(st==ST_OPT&&i==NOPT-1))ok=true;}
  switch(st){
    case ST_TITLE:if(ok){tone();static const int to[8]={ST_SETUP,ST_ONLINE,ST_MAKER,ST_SKINS,ST_BOXES,ST_OPT,ST_HELP,-1};net_msg[0]=0;noteT=0;if(sel==7){menuT=-1;return;}int go=to[sel];if(go==ST_MAKER)maker_open(-1,false);st=go;sel=0;}break;
    case ST_SETUP:if(dir){if(sel==0)S.map=step(S.map,dir,3);if(sel==1)S.side=step(S.side,dir,3);if(sel==2)S.skill=step(S.skill,dir,3);if(sel==3)S.per=1+step(S.per-1,dir,5);if(sel==4){static const int f[3]={4,7,10};int k=S.first==4?0:S.first==7?1:2;S.first=f[step(k,dir,3)];}tone();}if(ok&&(sel==5||(d&(K_START))))start();else if(ok&&!dir)sel=step(sel,1,6);if(back){st=ST_TITLE;sel=0;save();}break;
    case ST_ONLINE:if(ok){tone();if(sel==0){net_find();st=ST_FIND;sel=0;}else if(sel<3){bool open_=sel==1;net_host(ME,S.paint);net_public=open_;if(open_)S.split=1;st=ST_LOBBY;sel=7;}else if(sel==3){char c[12]="";if(plat_ask(c,8,"Room code (6 letters and numbers)")){net_join(c,ME,S.paint);st=ST_LOBBY;sel=0;}}else back=true;}if(back){st=ST_TITLE;sel=1;}break;
    case ST_FIND:{int top=findtop();for(int i=0;i<5&&top+i<net_nrooms+2;i++)if(hit(p,12,28+i*35,296,33)){sel=top+i;ok=true;}
      if(back||(ok&&sel>net_nrooms)){net_close(0);st=ST_ONLINE;sel=0;tone();}else if(ok){int k=sel?sel-1:bestroom();tone();if(k>=0){Room r=net_rooms[k];if(r.ver==NET_VERSION){net_join(r.code,ME,S.paint);st=ST_LOBBY;sel=0;}}else{net_host(ME,S.paint);net_public=true;S.split=1;st=ST_LOBBY;sel=7;}}}break;
    case ST_LOBBY:{bool host=n==8;if(back||(!host&&ok)){net_close(0);save();st=ST_ONLINE;sel=0;tone();break;}if(!host)break;
      if(dir||(ok&&sel==6)){if(!dir)dir=1;if(sel==0)S.map=step(S.map,dir,3);if(sel==1)S.side=step(S.side,dir,3);if(sel==2)S.split^=1;if(sel==3)S.skill=step(S.skill,dir,3);if(sel==6)net_public=!net_public;if(sel==4){char nm[8][12];int k=(net_names(nm)+1)/2;S.per=k+step(S.per-k,dir,6-k);}if(sel==5){static const int f[3]={4,7,10};int k=S.first==4?0:S.first==7?1:2;S.first=f[step(k,dir,3)];}tone();}
      if(d&K_Y){net_public=!net_public;tone();}if(ok&&(sel==7||(d&K_START)))start();}break;
    case ST_OPT:if(dir||ok){int k=dir?dir:1;if(sel==0)S.mode^=1;if(sel==1)S.sens=1+step(S.sens-1,k,10);if(sel==2)S.gyro=step(S.gyro,k,3);if(sel==3)S.invert^=1;if(sel==4)S.assist^=1;if(sel==5){S.music^=1;if(G.human<0)plat_music(S.music);}if(sel==6)S.lines=step(S.lines,k,4);if(sel==7)S.novoice^=1;if(sel==8)S.plain^=1;if(sel==9&&ok)back=true;tone();}if(back){save();st=G.human>=0?ST_PAUSE:ST_TITLE;sel=G.human>=0?1:5;}break;
    case ST_HELP:if(ok||back||p->touchDown){st=ST_TITLE;sel=6;tone();}break;
    case ST_PAUSE:if(back||(ok&&sel==0))st=ST_GAME;else if(ok&&sel==1){st=ST_OPT;sel=0;}else if(ok&&sel==2){net_close(0);st=ST_TITLE;sel=0;attract();}break;}}
static void online(void){ // follow what the connection does
  if(net_mode==NET_HOST){char nm[8][12];int k=(net_names(nm)+1)/2;if(S.per<k)S.per=k;net_setup=(NetSetup){S.split,S.skill,S.per,S.first,st==ST_GAME||st==ST_PAUSE||(st==ST_OPT&&G.human>=0)?game_map:S.map};}
  bool ing=st==ST_GAME||st==ST_PAUSE||(st==ST_OPT&&G.human>=0);
  if(net_state==NS_FAIL){net_state=NS_IDLE;if(ing)attract();st=ST_ONLINE;sel=0;return;}
  if(net_mode==NET_GUEST&&net_state==NS_GAME&&st==ST_LOBBY){memset(&G,0,sizeof G);loadmap(net_setup.map&1);H=(Input){0,0,0,0,0,-1};begin_();net_client(&G,&H,.001f);if(G.round>1||G.phase>PH_BUY)say(G.p[0].alive?"You took over for a bot":"You play from the next round",4);}
  if(net_mode==NET_GUEST&&net_state==NS_LOBBY&&ing){attract();st=ST_LOBBY;sel=0;}}
bool app_update(const Pad*p,float dt){frames++;T+=dt;menuT=0;net_poll(dt);online();
  for(int i=0;i<160;i++)if(pt[i].life>0){pt[i].t+=dt;if(pt[i].t>=pt[i].life){pt[i].life=0;continue;}if(!pt[i].kind)pt[i].v.y-=9*dt;if(pt[i].kind==2){pt[i].v=mul(pt[i].v,1-2.2f*dt);pt[i].v.y-=2.6f*dt;}pt[i].p=add(pt[i].p,mul(pt[i].v,dt));if(pt[i].p.y<.03f){pt[i].p.y=.03f;pt[i].v=v3(0,0,0);}}
  for(int i=0;i<24;i++)tr[i].t-=dt;for(int i=0;i<48;i++)holes[i].t-=dt;msgT-=dt;hitT-=dt;killT-=dt;shake=shake>0?shake-dt*1.4f:0;
  talk_step(dt);calls_step(dt);if(st==ST_GAME)play(p,dt);else menus(p,dt);if(menuT<0)return false;
  bool held=st==ST_PAUSE||(st==ST_OPT&&G.human>=0);if(held&&net_mode){H.mx=H.mz=0;H.buttons=0;H.want=-1;}
  if(net_mode==NET_GUEST&&net_state==NS_GAME&&G.client){net_client(&G,&H,dt);events();}
  else if(!held||net_mode){int k=dt>.024f?2:1;static Event keep[MAXEV];int nk=0;for(int i=0;i<k;i++){game_step(&G,&H,dt/k);for(int j=0;j<G.nev&&nk<MAXEV;j++)keep[nk++]=G.ev[j];H.want=-1;}memcpy(G.ev,keep,nk*sizeof(Event));G.nev=nk;if(G.human>=0)net_after(&G);events();if(G.phase==PH_MATCH&&G.human<0)game_start(&G,5,0,1,7,0);}
  return true;}
// ------------------------------------------------------------------ top screen
static void icon(int w,float x,float y,float s){ // tiny weapon silhouettes for the feed and buttons
  if(w<0){line2(x,y+5*s,x+9*s,y+5*s,3.4f*s);line2(x+9*s,y+2*s,x+9*s,y+8*s,1.6f*s);tri2(x+10*s,y+2.6f*s,x+26*s,y+2.6f*s,x+10*s,y+7.4f*s);tri2(x+26*s,y+2.6f*s,x+10*s,y+7.4f*s,x+20*s,y+7.4f*s);return;} // any knife
  static const float I[11][5][4]={{{0,3,10,2},{10,1,4,2},{10,5,4,2}},{{0,1,10,3},{0,3,3,6}},{{0,0,13,4},{0,3,4,7}},{{0,1,16,4},{4,4,3,5},{9,4,4,4}},{{0,1,24,2},{0,3,18,2},{0,3,6,5}},{{0,2,26,2},{4,0,10,5},{0,2,5,5},{10,4,4,6}},{{0,2,24,2},{3,0,12,5},{0,2,5,5},{9,4,3,5},{6,-2,7,2}},{{0,3,32,1.6f},{0,2,14,4},{0,3,6,5},{7,-1,9,2}},{{2,1,7,9},{4,-1,3,2}},{{3,0,5,11},{4,-2,3,2}},{{2,1,7,6},{4,7,3,4}}};
  for(int i=0;i<5;i++)if(I[w][i][2]>0)rect(x+I[w][i][0]*s,y+I[w][i][1]*s,I[w][i][2]*s,I[w][i][3]*s);}
// a small bomb: case, two straps and a red lamp
static void bombicon(float x,float y,float k){color(255,255,255,255);rect(x-6*k,y-4.5f*k,12*k,9*k);color(40,44,36,255);rect(x-5*k,y-3.5f*k,10*k,7*k);color(200,70,44,255);rect(x-5*k,y-1.5f*k,10*k,3*k);color(255,60,40,255);rect(x-1.5f*k,y-6*k,3*k,2.5f*k);}
static void hud(Player*p){char b[64];bool me=p==&G.p[0];
  if(p->cur==W_STORK&&p->scoped){color(8,10,14,255);rect(0,0,82,240);rect(318,0,82,240);for(int i=0;i<24;i++){float a=i*PI/12,c=(i+1)*PI/12,r=118,R=190;float x=200,y=120;tri2(x+cosf(a)*r,y+sinf(a)*r,x+cosf(c)*r,y+sinf(c)*r,x+cosf(a)*R,y+sinf(a)*R);tri2(x+cosf(c)*r,y+sinf(c)*r,x+cosf(c)*R,y+sinf(c)*R,x+cosf(a)*R,y+sinf(a)*R);}color(10,14,18,220);rect(82,119.5f,236,1);rect(199.5f,2,1,236);color(220,60,40,255);rect(199,119,2,2);}
  else if(p->alive&&p->cur!=W_STORK){float sp=len(v3(p->vel.x,0,p->vel.z));float t=3+sp*1.5f+p->kick*90+(p->ground?0:9)+(p->cur==W_BARNDOOR?6:0)-p->crouch*1.5f;crossT+=(t-crossT)*.3f;color(0,0,0,130);rect(200-crossT-7,119,8,3);rect(200+crossT-1,119,8,3);rect(199,120-crossT-7,3,8);rect(199,120+crossT-1,3,8);color(190,255,210,240);rect(200-crossT-6,120,6,1);rect(200+crossT,120,6,1);rect(200,120-crossT-6,1,6);rect(200,120+crossT,1,6);}
  if(hitT>0&&me){color(255,255,255,240);for(int i=0;i<4;i++){float s=i&1?1:-1,t=i&2?1:-1;line2(200+s*5,120+t*5,200+s*10,120+t*10,1.6f);}}
  if(p->hurt>0){V3 d=p->hurtDir;float a=atan2f(-d.x,-d.z)-p->yaw;color(230,50,40,(int)(200*clampf(p->hurt,0,1)));float s=-sinf(a),c=-cosf(a);line2(200+s*60-c*22,120+c*60+s*22,200+s*60+c*22,120+c*60-s*22,5);}
  if(p->blind>0){color(255,255,255,(int)(255*clampf(p->blind/1.2f,0,1)));rect(-4,0,408,240);}
  // bottom row
  box2(6,212,112,22,30,31,34,190);color(236,80,66,255);rect(13,220,9,3);rect(16,217,3,9);color(255,255,255,255);snprintf(b,64,"%d",(int)ceilf(p->hp));text(27,214,b,0,1,0);color(p->hp>35?120:240,p->hp>35?214:90,130,255);rect(27,230,28*p->hp/100,2);
  color(130,190,240,255);tri2(66,217,76,217,71,227);rect(66,215,10,4);color(255,255,255,255);snprintf(b,64,"%d",(int)ceilf(p->armor));text(80,214,b,0,1,0);color(130,190,240,255);rect(80,230,28*p->armor/100,2);
  if(me){box2(6,190,58,18,30,31,34,160);color(250,206,90,255);snprintf(b,64,"%dc",p->money);text(12,190,b,0,1,0);}
  box2(296,206,98,28,30,31,34,190);color(255,255,255,255);if(p->cur>0&&p->cur<W_POPPER){snprintf(b,64,"%d",p->ammo[p->cur]);if(p->ammo[p->cur]*4<=WD[p->cur].mag)color(255,120,90,255);text(330,202,b,1,.9f,2);color(190,198,206,255);snprintf(b,64,"/%d",p->res[p->cur]);text(332,214,b,0,.9f,0);}color(255,255,255,220);if(p->cur!=W_STORK)icon(p->cur,364,217,.95f);else icon(p->cur,360,217,.95f);
  if(G.carrier==p-G.p){color(240,150,60,255);disc(284,223,8);color(30,32,36,255);rect(279,220,10,8);color(255,70,50,255);rect(282,222,4,2);}
  // clock and score
  int mt=G.p[0].team,sec=(int)ceilf(G.phase==PH_PLANTED?G.kegT:G.clock);box2(158,3,84,25,30,31,34,190);if(G.phase==PH_PLANTED){color(255,90,60,((int)(G.time*4)&1)?255:150);text(200,4,"PLANTED",0,1.15f,1);}else{color(255,255,255,255);if(G.phase==PH_LIVE&&sec<=15)color(255,120,90,255);snprintf(b,64,"%d:%02d",sec/60,sec%60);text(200,0,b,1,.8f,1);}
  for(int t=0;t<2;t++){int tm=t?!mt:mt;float x=t?246:124;box2(x,3,30,25,TEAMC[tm][0]*3/4,TEAMC[tm][1]*3/4,TEAMC[tm][2]*3/4,220);color(255,255,255,255);snprintf(b,64,"%d",G.score[tm]);text(x+15,0,b,1,.8f,1);int k=0;for(int i=0;i<G.n;i++)if(G.p[i].team==tm){const uint8_t*c=BANDC[G.p[i].band%NBAND];if(!G.p[i].alive)color(90,96,104,180);else if(t)color(255,255,255,235);else color(c[0],c[1],c[2],255);disc(t?284+k*10:116-k*10,15,3.6f);k++;}}
  for(int i=0;i<4;i++)if(G.feed[i].t>0&&G.time-G.feed[i].t<5){Feed*f=&G.feed[i];const char*v=pname(&G,f->victim),*a=f->who>=0&&f->who!=f->victim?pname(&G,f->who):"";float w=tw(v,0,.86f)+tw(a,0,.86f)+48+(f->head?10:0),x=396-w,y=32+i*17;box2(x,y,w,15,30,31,34,170);int ta=f->who>=0?G.p[f->who].team:0,tv=G.p[f->victim].team;color(TEAMC[ta][0],TEAMC[ta][1]+30,TEAMC[ta][2]+30,255);text(x+4,y-1,a,0,.86f,0);float m=x+8+tw(a,0,.86f);color(255,255,255,255);icon(f->w?f->w:f->who>=0&&G.p[f->who].look.knife?-1-G.p[f->who].look.knife:0,m,y+4,.9f);if(f->head){color(255,90,70,255);disc(m+36,y+7.5f,3.5f);}color(TEAMC[tv][0],TEAMC[tv][1]+30,TEAMC[tv][2]+30,255);text(396-4-tw(v,0,.86f),y-1,v,0,.86f,0);}
  // names over friends near the middle of the screen
  if(me&&p->alive&&G.phase!=PH_BUY)for(int i=1;i<G.n;i++){Player*q=&G.p[i];if(q->team!=p->team||!q->alive)continue;V3 v=xf(&view,add(q->pos,v3(0,1.95f,0)));if(v.z>-1)continue;float k=120/tanf(fov/2)/-v.z,x=200+v.x*k,y=120-v.y*k;if(fabsf(x-200)<70&&fabsf(y-120)<90&&-v.z<25&&los(&G,eye,add(q->pos,v3(0,1.5f,0)),true)){const uint8_t*c=BANDC[q->band%NBAND];color(c[0],c[1],c[2],235);stext(x,y-10,q->look.name,0,.8f,1);}}
  if(p->useT>0){float t=p->team==RUSTLER?3:p->kit?4.5f:9;box2(130,150,140,24,30,31,34,210);color(255,255,255,255);text(200,149,p->team==RUSTLER?"Planting the bomb...":"Defusing the bomb...",0,.86f,1);color(70,78,90,255);rect(138,166,124,4);color(250,206,90,255);rect(138,166,124*p->useT/t,4);}
  else if(me&&p->alive&&S.mode<2){const char*u=S.mode?"D-pad up":"A";b[0]=0;if(G.phase==PH_LIVE&&G.carrier==0&&in_pad(p->pos)>=0)snprintf(b,64,"Hold %s to plant the bomb",u);else if(G.phase==PH_PLANTED&&p->team==WARDEN&&len(sub(G.keg,p->pos))<1.5f)snprintf(b,64,"Hold %s to defuse the bomb",u);else for(int i=0;i<16;i++)if(G.drop[i].on&&p->primary&&G.drop[i].w>=W_ZIPPER&&len(sub(G.drop[i].pos,p->pos))<1)snprintf(b,64,"%s: take the %s",u,WD[G.drop[i].w].name);if(b[0]){color(255,240,200,255);stext(200,150,b,0,1,1);}}
  if(killT>0&&me){color(255,255,255,(int)(255*clampf(killT,0,1)));snprintf(b,64,"%s is out",G.feed[0].who==0?pname(&G,G.feed[0].victim):"Rival");stext(200,172,b,0,1,1);}
  if(G.phase==PH_BUY){color(255,240,200,255);snprintf(b,64,"Round %d  -  %s",G.round,TEAMN[mt]);stext(200,48,b,1,.72f,1);stext(200,74,"Buy gear on the touch screen",0,1,1);}
  else if(G.phase==PH_END){static const char*W[4]={"Everyone on the other side is out","The bomb went off","The bomb was defused","The insurgents ran out of time"};int w=G.winner;box2(80,52,240,52,TEAMC[w][0]*2/3,TEAMC[w][1]*2/3,TEAMC[w][2]*2/3,225);color(255,255,255,255);snprintf(b,64,"%s WIN",TEAMN[w]);text(200,52,b,1,.86f,1);text(200,82,W[G.reason],0,1,1);}
  else if(G.phase==PH_MATCH){int w=G.matchWinner;box2(60,60,280,100,30,31,34,235);color(TEAMC[w][0],TEAMC[w][1]+30,TEAMC[w][2]+30,255);text(200,62,w==mt?"YOU WIN THE MATCH":"MATCH LOST",1,.9f,1);color(255,255,255,255);snprintf(b,64,"%d - %d",G.score[mt],G.score[!mt]);text(200,90,b,1,1,1);snprintf(b,64,"You: %d knockouts, %d outs.  %s",G.p[0].kills,G.p[0].deaths,net_mode==NET_GUEST?"B: leave":"Press A");text(200,132,b,0,1,1);if(w==mt){box2(60,166,280,26,150,104,40,240);color(255,240,200,255);int k=won[0]+won[1]+won[2];char c[64];snprintf(c,64,"You won a %s%s%s crate%s!",won[0]?"skin":"",won[1]?won[0]?won[2]?", a hat":" and a hat":"hat":"",won[2]?won[0]||won[1]?" and a suit":"suit":"",k>1?"s":"");text(200,169,k?c:"No crate left for you: you have it all!",0,1,1);}}
  else if(msgT>0&&(whl<=0||whT<.13f)){color(255,240,200,(int)(255*clampf(msgT*2,0,1)));stext(200,48,msg,0,1.15f,1);}
  talk_hud();}
static void texq(float x,float y,float w,float h,int t,int a){flush2();Vtx v[6];static const int o[6]={0,1,2,0,2,3};float X[4]={x,x+w,x+w,x},Y[4]={y,y,y+h,y+h},U[4]={0,1,1,0},V_[4]={0,0,h/w,h/w};for(int i=0;i<6;i++){int k=o[i];v[i]=(Vtx){X[k],Y[k],0,U[k],V_[k],a,a,a,255};}gfx_dyn(v,6,t,0,F_NOTEST|F_NOWRITE);}
static void grad(float x0,float y0,float x1,float y1,int a,int b){int s=nq;rect(x0,y0,x1-x0,y1-y0);for(int i=s;i<nq;i++){int c=q2[i].y>y0+.5f?b:a;q2[i].r=c;q2[i].g=c+1;q2[i].b=c+3;q2[i].a=255;}}
// the grey backdrop: light in the middle, darker toward the edges
static void backdrop(void){gfx_2d();color(255,255,255,255);grad(-4,0,404,120,150,196);grad(-4,120,404,240,196,104);float cx=200,cy=92;for(int i=0;i<24;i++){float a=i*PI/12,b=(i+1)*PI/12;int s=nq;tri2(cx,cy,cx+cosf(a)*250,cy+sinf(a)*150,cx+cosf(b)*250,cy+sinf(b)*150);for(int k=s;k<nq;k++){q2[k].r=q2[k].g=q2[k].b=246;q2[k].a=k==s?215:0;}}flush2();}
static void logo(float x,float y,float w,int r,int g,int b){flush2();float h=w/3;Vtx v[6];static const int o[6]={0,1,2,0,2,3};float X[4]={x,x+w,x+w,x},Y[4]={y,y,y+h,y+h},U[4]={0,.75f,.75f,0},V_[4]={0,0,1,1};for(int i=0;i<6;i++){int k=o[i];v[i]=(Vtx){X[k],Y[k],0,U[k],V_[k],r,g,b,255};}gfx_dyn(v,6,texLogo,0,F_BLEND|F_NOTEST|F_NOWRITE);}
#ifdef NETSIM
float app_view[6];
#endif
void app_top(float eyeSide){(void)eyeSide;
  bool ing=(st==ST_GAME||st==ST_PAUSE||(st==ST_OPT&&G.human>=0));
#ifdef NETSIM
  extern float app_view[6];if(ing&&app_view[5]>0){setcam(v3(app_view[0],app_view[1],app_view[2]),app_view[3]*PI/180,app_view[4]*PI/180,app_view[5]*PI/180);world(-1);fx();snowfall();return;}
#endif
  if(ing){Player*p=&G.p[0];int hide=0;
    if(p->alive||p->deadT<1.5f){float dy=p->alive?0:clampf(p->deadT*2.5f,0,1)*1.05f;float z=p->scoped?20:62;static float fz=62;fz+=(z-fz)*.35f;app_depth=p->scoped&&p->cur==W_STORK?0:1;setcam(add(add(p->pos,net_smooth()),v3(fr(shake*.05f),fmaxf(eye_h(p)-dy,.22f)+fr(shake*.05f),fr(shake*.05f))),p->yaw,p->pitch+p->kick*.75f,fz*PI/180);if(!p->alive)hide=0;}
    else{app_depth=1;if(spec<1||!G.p[spec].alive||G.p[spec].team!=p->team)for(int i=1;i<G.n;i++)if(G.p[i].alive&&G.p[i].team==p->team){spec=i;break;}Player*q=&G.p[spec>0&&spec<G.n?spec:1];hide=-1;V3 at=add(q->pos,v3(0,1.55f,0)),bk=mul(fwd(q->yaw,-.12f),-1);float d=ray_world(at,bk,2.6f,0)-.25f;if(d<.3f)d=.3f;setcam(add(at,mul(bk,d)),q->yaw,-.12f,62*PI/180);}
    world(hide);if(p->alive)viewmodel(p);fx();snowfall();gfx_2d();ping_world();hud(p);wheel_top();if(inspT>.3f&&p->alive){int c=p->cur,k=p->skin[c];float a=fminf(1,fminf(inspT-.3f,INSP-inspT)*4);char n[64];snprintf(n,64,k?"%s, %s":"%s",c?WD[c].name:KNAME[p->look.knife],SKN[k]);float w=tw(n,0,1.05f)+24;box2(200-w/2,186,w,22,30,31,34,a*225);color(255,206,90,a*255);text(200,188,n,0,1.05f,1);}
    if(!p->alive&&p->deadT>1.5f&&G.phase<PH_END){char b[48];snprintf(b,48,"Watching %s   (R: next)",pname(&G,spec));color(255,255,255,255);stext(200,190,b,0,1,1);}
    if(st!=ST_GAME){color(10,14,20,150);rect(-4,0,408,240);color(255,240,200,255);stext(200,96,"PAUSED",1,1.2f,1);}
    flush2();return;}
  app_depth=1;
  if(st==ST_MAKER){maker_top();return;}if(st==ST_SAY){say_top();return;}if(st==ST_SKINS||st==ST_CRATE||st==ST_BOXES){skinstop();return;}
  // title: the bots play a match behind the logo, with a crew in front
  V3 c=v3(24+cosf(T*.05f)*17,7.6f,24+sinf(T*.05f)*8);if(st==ST_TITLE||1){setcam(v3(24.1f,1.75f,30.2f),PI*0+sinf(T*.25f)*.06f,.03f,56*PI/180);(void)c;}
  backdrop();setcam(v3(24.1f,1.0f,31.3f),0,.165f,50*PI/180);{int n=0;for(int i=0;i<4;i++)n=flat(n,v3(22.0f+i*1.4f,0,27.25f+(i==0||i==3?-.35f:0)),v3(0,1,0),.42f,0,120);gfx_dyn(bv,n,tex[TX_BLOB],0,F_BLEND|F_NOWRITE);}
  // the crew in front: your PAL second from the left, three others that stay the same while the game runs
  static Look cr[4];if(!cr[0].name[0]){srand(20);for(int i=0;i<4;i++){random_look(&cr[i],rlk,0);cr[i].wear=0;cr[i].height=2+i%3;cr[i].mask=i==0?0:i==3?2:0;cr[i].legs=i;}cr[2].top=15;cr[2].topcol=5;cr[2].hair=0;cr[0].hair=8;cr[0].top=0;cr[0].eyes=0;}
  static const int cw[4]={W_CLATTER,W_BARNDOOR,W_STEADY,W_STORK};
  for(int i=0;i<4;i++){float x=22.0f+i*1.4f;const Look*l=i==1?ME:&cr[i];if(i==1)dskin=S.paint[cw[i]];if(i==2)dskin=3;if(i==3)dskin=2;dude(l,i>1,v3(x,0,27.25f+(i==0||i==3?-.35f:0)),PI+(1.5f-i)*.16f+sinf(T*.9f+i)*.06f,sinf(T*.7f+i*2)*.05f,0,T*2+i,.25f,cw[i],0,0,i==0,0);dskin=0;}
  if(st==ST_LOBBY){gfx_2d();box2(50,14,300,212,30,31,34,232);char b[64],nm[8][12];bool in=net_state==NS_LOBBY;int n=in?net_names(nm):0;static const char*D[4]={"",".","..","..."};
    color(170,180,194,255);text(200,20,net_mode==NET_HOST?"Room code":"Room",0,1.05f,1);color(250,206,90,255);snprintf(b,64,"%.3s %.3s",net_code,net_code+3);text(200,36,b,1,1.7f,1);color(255,255,255,255);
    if(!net_meeting()&&(net_mode==NET_HOST?in&&n<2:net_state==NS_WAIT)){char d[96];color(150,160,174,255);for(int i=0;i<3;i++)if(net_diag(i,d,96))text(200,140+i*17,d,0,.86f,1);}
    if(!in){snprintf(b,64,"%s%s",net_state==NS_WAIT?"Looking for the host":"Connecting",D[(int)(T*2)&3]);text(200,110,b,0,1.1f,1);}
    else{for(int i=0;i<n;i++){float x=70+(i%2)*136,y=98+(i/2)*24;box2(x,y,128,21,i?84:120,i?87:84,i?93:36,255);color(255,255,255,255);text(x+8,y+1,nm[i],0,1,0);if(!i){color(255,220,150,255);text(x+122,y+1,"host",0,.86f,2);}}color(170,180,194,255);
      if(net_mode==NET_HOST){if(!net_meeting())text(200,200,"Same Wi-Fi only until the internet answers",0,.92f,1);else text(200,200,n<2?"Tell your friends the code":"Friends can also join during the match",0,.92f,1);}else text(200,200,"You're in!",0,1,1);}
    flush2();return;}
  gfx_2d();logo(8,10,384,26,26,28);flush2();}
// ------------------------------------------------------------------ touch screen
static void button(float x,float y,float w,float h,bool on,const char*s,const char*r){if(on)box2(x,y,w,h,232,150,56,255);else box2(x,y,w,h,88,91,97,255);color(255,255,255,255);text(x+10,y+h/2-9,s,0,1.05f,0);if(r){color(255,236,190,255);text(x+w-10,y+h/2-9,r,0,1.05f,2);}}
static void title_(const char*s){color(250,206,90,255);text(160,1,s,1,.8f,1);}
static void wrap2(float x,float y,const char*s,float w){char l[96];int n=0;l[0]=0;while(*s){char wd[40];int k=0;while(*s&&*s!=' '&&k<38)wd[k++]=*s++;wd[k]=0;while(*s==' ')s++;char t[140];snprintf(t,140,"%s%s%s",l,n?" ":"",wd);if(n&&tw(t,0,1)>w){text(x,y,l,0,1,1);y+=18;snprintf(l,96,"%s",wd);}else snprintf(l,96,"%s",t);n=1;}text(x,y,l,0,1,1);}
void app_bottom(void){gfx_2d();color(255,255,255,255);grad(0,0,320,240,78,30);char b[64];
  switch(st){
    case ST_TITLE:{static const char*I[8]={"Play","Play online","Your PALs","Gun skins and knives","Crates","Options","How to play","Quit"};color(180,190,204,255);text(160,3,"D-pad and A, or touch",0,1,1);int k=S.crates[0]+S.crates[1]+S.crates[2];for(int i=0;i<8;i++){snprintf(b,64,"%d to open",k);button(50,26+i*26.5f,220,24.5f,sel==i,I[i],i==4&&k?b:0);}}break;
    case ST_SETUP:{static const char*SD[3]={"Insurgents (plant)","Infidels (defend)","Random"},*K[3]={"Easy","Normal","Hard"};title_("New match");button(20,30,280,26,sel==0,"Map",MAPN[S.map%3]);button(20,59,280,26,sel==1,"Side",SD[S.side]);button(20,88,280,26,sel==2,"Bots",K[S.skill]);snprintf(b,64,"%d on %d",S.per,S.per);button(20,117,280,26,sel==3,"Team size",b);snprintf(b,64,"first to %d",S.first);button(20,146,280,26,sel==4,"Length",b);button(20,175,280,26,sel==5,"START THE MATCH",0);color(170,180,194,255);text(160,208,"Left/right: change   B: back",0,1,1);}break;
    case ST_MAKER:maker_bottom();break;case ST_SAY:say_bottom();break;
    case ST_ONLINE:{title_("Play online");static const char*I[5]={"Browse games","Host a game for anybody","Host a game for friends","Join with a code","Back"};for(int i=0;i<5;i++)button(20,30+i*30,280,28,sel==i,I[i],0);color(255,150,110,255);if(net_msg[0])wrap2(160,184,net_msg,280);else{color(170,180,194,255);wrap2(160,184,"Up to 8 players, each on their own 3DS. Players never see each other's address. Everyone needs the same version.",290);}}break;
    case ST_FIND:{title_("Games");int top=findtop();for(int i=0;i<5&&top+i<net_nrooms+2;i++){int k=top+i-1;float y=28+i*35;if(k==net_nrooms){button(12,y,296,33,sel==k+1,"Back",0);break;}if(k<0){button(12,y,296,33,sel==0,bestroom()>=0?"Quick join":"Host a game for anybody",0);continue;}
        Room*r=&net_rooms[k];bool on=sel==k+1,old=r->ver!=NET_VERSION;button(12,y,296,33,on,"",0);
        color(on?20:255,on?24:206,on?30:120,255);text(20,y+3,r->name,0,1.05f,0);color(on?40:200,on?46:208,on?56:220,255);if(old)snprintf(b,64,"%s version of the game",r->ver>NET_VERSION?"newer":"older");else snprintf(b,64,"%s, %d on %d, %s",MAPN[r->map],r->per,r->per,r->game?"match running":"waiting for players");text(20,y+18,b,0,.86f,0);snprintf(b,64,"%d of %d",r->n,r->max);text(300,y+9,b,0,1.05f,2);}
      if(!net_nrooms){color(200,208,220,255);wrap2(160,116,net_state==NS_START||!net_meeting()?"Looking for games...":"No open games right now. Host one, and others find it here. Bots play with you until somebody comes.",280);}
      color(150,160,174,255);text(160,208,net_nrooms?"You can join while a match is running":"B: back",0,1,1);}break;
    case ST_LOBBY:{static const char*SD[3]={"Insurgents (plant)","Infidels (defend)","Random"},*KK[3]={"Easy","Normal","Hard"};
      if(net_mode==NET_HOST&&net_state==NS_LOBBY){char pl[24],ln[24];snprintf(pl,24,"%d on %d",S.per,S.per);snprintf(ln,24,"first to %d",S.first);const char*R[8][2]={{"Map",MAPN[S.map%3]},{"Your side",SD[S.side]},{"Friends play",S.split?"split up":"with you"},{"Bots",KK[S.skill]},{"Team size",pl},{"Length",ln},{"Who can join (Y)",net_public?"anybody":"friends"},{"START THE MATCH",0}};color(170,180,194,255);text(160,4,"B: close the room",0,1,1);for(int i=0;i<8;i++)button(20,26+i*24,280,22,sel==i,R[i][0],R[i][1]);color(net_public?255:150,net_public?206:160,net_public?120:174,255);text(160,220,net_public?"Anybody finds this game in the list":"Only people with your code can join",0,.86f,1);}
      else{button(20,30,280,31,true,net_mode==NET_GUEST&&net_state==NS_LOBBY?"Leave the room":"Cancel",0);if(net_state==NS_LOBBY){snprintf(b,64,"%s, %d on %d, first to %d",MAPN[net_setup.map%3],net_setup.per,net_setup.per,net_setup.first);color(255,255,255,255);text(160,96,b,0,1.05f,1);snprintf(b,64,"%s bots, friends %s",KK[net_setup.skill%3],net_setup.split?"split up":"on one team");text(160,118,b,0,1.05f,1);color(170,180,194,255);text(160,150,"The host starts the match",0,1,1);}}}break;
    case ST_SKINS:case ST_BOXES:case ST_CRATE:skinsbottom();break;
    case ST_OPT:{static const char*GY[3]={"off","while scoped","always"};title_("Options");static const char*LN[4]={"all lines","now and then","only my PAL","nothing"};snprintf(b,64,"%d",S.sens);const char*A[NOPT][2]={{"Look with",S.mode?"A B X Y":"C-Stick"},{"Look speed",b},{"Tilt to aim",GY[S.gyro]},{"Flip up and down",S.invert?"on":"off"},{"Aim help",S.assist?"on":"off"},{"Menu music",S.music?"on":"off"},{"What PALs say",LN[S.lines&3]},{"Voices",S.novoice?"off":"on"},{"The others wear",S.plain?"combat uniforms":"what they like"},{"Done",0}};for(int i=0;i<NOPT;i++)button(20,30+i*20.5f,280,19,sel==i,A[i][0],A[i][1]);}break;
    case ST_HELP:{title_("How to play");static const char*A[2][11]={{"Circle Pad: move       C-Stick or touch: look","R: fire    L: scope (M24)    X: swap gun or knife","Y: reload, or look at a full gun or a knife","B: jump    ZL: crouch    ZR: throwables","A (hold): plant or defuse    D-pad: call out","SELECT: shop    START: pause",0},{"Circle Pad: move       A B X Y or touch: look","R: fire    L: scope (M24)    SELECT: jump","D-pad up (hold): plant or defuse","D-pad right: swap gun    left: reload","D-pad down: crouch    START: pause","Touch screen: throwables, shop, callouts",0}};color(255,255,255,255);for(int i=0;i<6;i++)text(160,30+i*18,A[S.mode][i],0,.92f,1);color(250,206,90,255);text(160,146,"Insurgents plant one bomb on a pad and guard it.",0,.92f,1);text(160,164,"Infidels stop them, or defuse it in time.",0,.92f,1);text(160,182,"Win matches for crates: skins, knives, hats, suits.",0,.92f,1);color(170,180,194,255);text(160,212,"Press B or touch to go back",0,1,1);}break;
    case ST_PAUSE:title_(net_mode?"The match goes on!":"Paused");button(20,30,280,31,sel==0,"Keep playing",0);button(20,64,280,31,sel==1,"Options",0);button(20,98,280,31,sel==2,"Leave the match",0);break;
    default:{Player*me=&G.p[0];bool shop=shopOpen&&can_buy(&G,0,W_POPPER)!=1;
      if(shop){color(250,206,90,255);snprintf(b,64,"%d caps",me->money);text(8,0,b,1,.8f,0);color(180,190,204,255);snprintf(b,64,"%ds",(int)ceilf(G.phase==PH_BUY?G.clock:G.clock-85));text(312,6,b,0,1,2);
        for(int i=0;i<12;i++){int it=i+1,c=can_buy(&G,0,it);float x=4+(i%4)*79,y=34+(i/4)*58;if(i==cursor)box2(x-2,y-2,79,58,250,206,90,255);if(c==0)box2(x,y,75,54,84,88,96,255);else if(c==2)box2(x,y,75,54,52,104,80,255);else box2(x,y,75,54,46,48,52,255);int a=c==0||c==2?255:110;color(255,255,255,a);text(x+5,y+1,it==BUY_ARMOR?"Padding":it==BUY_KIT?"Defuse kit":WD[it].name,0,.92f,0);if(it<W_COUNT)icon(it,x+8,y+23,1.3f);else if(it==BUY_ARMOR){rect(x+8,y+20,14,8);tri2(x+8,y+28,x+22,y+28,x+15,y+37);}else{for(int k=0;k<4;k++)line2(x+8+k*6,y+22+(k&1)*8,x+14+k*6,y+30-(k&1)*8,2);}color(250,206,90,a);if(c==2)snprintf(b,64,"yours");else if(c==4)snprintf(b,64,"rivals only");else snprintf(b,64,"%d",(int)item_price(it));text(x+70,y+36,b,0,.92f,2);}
        int it=cursor+1;color(200,208,218,255);text(6,214,it==BUY_ARMOR?"Soaks up part of each hit":it==BUY_KIT?"Defuses twice as fast":WD[it].what,0,1,0);button(230,210,86,26,false,"Close",0);break;}
      // map
      box2(4,4,196,152,24,25,28,255);int mw=map_w()/2,mh=map_h()/2;float k=game_map?2:3,ox=6,oz=game_map?16:8;for(int l=0;l<=game_map;l++)for(int r=0;r<mh;r++){int c0=-1;for(int c=0;c<=mw;c++){bool o=c<mw&&map_open(c,r)&&map_ship(c,r)==l;if(o&&c0<0)c0=c;if(!o&&c0>=0){if(l)color(150,72,62,255);else if(game_map)color(116,134,156,255);else color(74,88,106,255);rect(ox+c0*2*k,oz+r*2*k,(c-c0)*2*k,2*k);c0=-1;}}}
      bool up=game_map&&(me->alive?me->pos.y:G.p[spec>0&&spec<G.n?spec:0].pos.y)>2.5f; // on the ship the map shows the floor you are on
      for(int i=0;i<nboxes;i++){Box*q=&boxes[i];float a=up?5.1f:0,h=q->b[1]-a;if(q->a[1]>a+1||h<.55f||q->b[0]-q->a[0]<.45f&&q->b[2]-q->a[2]<.45f)continue;if(game_map){if(q->a[1]<a-.2f&&up)continue;if(q->b[1]==7&&q->b[0]-q->a[0]>1&&q->a[1]==0&&(q->a[0]==0||q->b[0]==96||q->a[2]==0||q->b[2]==64))continue;if(!up&&h>4.7f&&q->b[2]-q->a[2]>.6f&&q->b[0]-q->a[0]>.6f)continue;color(58,50,56,255);}else{if(q->a[1]<0||q->b[1]>=9||q->a[1]>=1.2f||q->b[0]-q->a[0]>=7)continue;color(120,104,78,255);}rect(ox+q->a[0]*k,oz+q->a[2]*k,fmaxf(1,(q->b[0]-q->a[0])*k),fmaxf(1,(q->b[2]-q->a[2])*k));}
      for(int i=0;i<2;i++){color(236,190,70,150);rect(ox+map_pad(i)[0]*k,oz+map_pad(i)[1]*k,(map_pad(i)[2]-map_pad(i)[0])*k,(map_pad(i)[3]-map_pad(i)[1])*k);color(255,255,255,255);text(ox+(map_pad(i)[0]+map_pad(i)[2])/2*k,oz+(map_pad(i)[1]+map_pad(i)[3])/2*k-9,i?"2":"1",0,1,1);}
      for(int i=0;i<6;i++)if(G.smoke[i].on){color(220,224,230,130);disc(ox+G.smoke[i].pos.x*k,oz+G.smoke[i].pos.z*k,6);}
            for(int i=G.n-1;i>=0;i--){Player*q=&G.p[i];if(!q->alive)continue;bool fr_=q->team==me->team;if(!fr_){bool seen=false;for(int j=0;j<G.n&&!seen;j++)seen=G.p[j].team==me->team&&G.p[j].alive&&(j?G.p[j].target==i:dot(norm(sub(q->pos,me->pos)),fwd(me->yaw,0))>.75f&&los(&G,v3(me->pos.x,me->pos.y+1.4f,me->pos.z),add(q->pos,v3(0,1.2f,0)),true));if(!seen)continue;}
        float x=ox+q->pos.x*k,y=oz+q->pos.z*k;V3 f=fwd(q->yaw,0);const uint8_t*c=BANDC[q->band%NBAND];bool lv=game_map&&fabsf(q->pos.y-me->pos.y)>2.5f;float rr=i==0?4.2f:lv?2.4f:3.6f;if(fr_){if(i==0)color(255,255,255,255);else color(12,14,18,255);disc(x,y,rr+(i?1:1.6f));line2(x,y,x+f.x*(i?9.5f:11),y+f.z*(i?9.5f:11),i?3.4f:4.2f);color(c[0],c[1],c[2],255);line2(x,y,x+f.x*8.5f,y+f.z*8.5f,1.8f);}else color(255,60,50,255);disc(x,y,fr_?rr:3);}
      ping_map(ox,oz,k);
      // the bomb: the attackers always see it, with whoever carries it; the others only once it is planted
      if(G.planted||me->team==RUSTLER){bool lie=G.planted||G.kegDown;if(lie||(G.carrier>=0&&G.p[G.carrier].alive)){V3 q=lie?G.keg:G.p[G.carrier].pos;float x=ox+q.x*k,y=oz+q.z*k;if(lie){float w=fmodf(G.time*1.4f,1);color(255,70,50,(int)(200*(1-w)));disc(x,y,5+w*9);}else{x+=7;y-=7;}bombicon(x,y,lie?1.25f:1);}}
      for(int i=0;i<6;i++){int w=i==0?me->primary:i==1?me->pistol:i==2?W_SPANNER:W_POPPER+i-3;bool has=i==2||(i<3?w>0:me->nades[i-3]>0);float y=4+i*26;if(has&&me->cur==w)box2(204,y,112,24,232,150,56,255);else box2(204,y,112,24,has?84:44,has?87:46,has?93:50,255);if(i==0&&!w){color(110,120,134,255);text(212,y+3,"no main gun",0,.92f,0);continue;}color(255,255,255,has?255:90);text(212,y+3,i==2?KNAME[me->look.knife]:WD[w].name,0,1,0);if(i<2)icon(w,280,y+7,1);else if(i>2){snprintf(b,64,"x%d",me->nades[i-3]);text(308,y+3,b,0,1,2);}}
      button(204,162,112,24,false,can_look(me)?"Look at it":"Reload",0);if(can_buy(&G,0,W_POPPER)!=1)button(204,188,112,24,true,"Shop",0);else{color(120,130,144,255);text(260,192,"Drag on the map",0,.86f,1);}button(204,214,112,24,false,"Callouts",0);
      for(int t=0;t<2;t++){int tm=t?!me->team:me->team;float x=4+t*100;box2(x,160,96,76,TEAMC[tm][0]/4,TEAMC[tm][1]/4,TEAMC[tm][2]/4,255);int n=0;for(int i=0;i<G.n;i++)if(G.p[i].team==tm){color(255,255,255,G.p[i].alive?255:110);text(x+(t?5:15),160+n*14.4f,G.p[i].look.name,0,.8f,0);if(!t){const uint8_t*c=BANDC[G.p[i].band%NBAND];color(c[0],c[1],c[2],G.p[i].alive?255:110);disc(x+8,168+n*14.4f,3.6f);color(255,255,255,G.p[i].alive?255:110);}snprintf(b,64,"%d/%d",G.p[i].kills,G.p[i].deaths);text(x+92,160+n*14.4f,b,0,.8f,2);n++;}}if(whTouch)wheel_bottom();}}
  flush2();}
#ifndef __3DS__
void app_cheat(int n){if(n==-2){S.owned=S.hats=0;S.suits=S.knives=0;S.wins=S.crates[0]=S.crates[1]=S.crates[2]=0;}else if(n<0){S.owned=0xffffffe;S.suits=S.knives=~0u;S.hats=~0ull;S.paint[W_STEADY]=3;S.paint[W_STORK]=1;S.paint[W_PIP]=2;S.paint[W_ZIPPER]=14;}else S.crates[0]=S.crates[1]=S.crates[2]=n;}
void app_name(const char*n){snprintf(ME->name,11,"%s",n);S.per=5;}
void app_call(int k){callout(k);}
void app_paint(int w,int k){S.paint[w]=k;}
void app_dress(int wear,int style,int knife){ME->wear=wear;if(wear){ME->out[wear-1].style=style;if(style>=NPLAIN){int h=suit_hat(style);ME->top=h;suit_color(ME,wear-1);}}ME->knife=knife;}
void app_auto(int on){if(on&&G.p[0].alive&&G.p[0].planned>=0){Player*p=&G.p[0];static int r;if(G.round!=r){r=G.round;p->planned=0;p->pathN=0;p->primary?0:buy(p->team==RUSTLER?W_CLATTER:W_STEADY)||buy(W_ZIPPER);}int s=G.skill;G.skill=1;G.p[0].planned?0:(G.p[0].goal.x=0);game_think(&G,0,1/60.f);G.skill=s;H=p->in;if(getenv("NET_AIM")){int b=-1;float bd=99;V3 e=add(p->pos,v3(0,eye_h(p),0));for(int i=1;i<G.n;i++)if(G.p[i].alive&&G.p[i].team!=p->team){V3 h=add(G.p[i].pos,v3(0,eye_h(&G.p[i])-.15f,0));float l=len(sub(h,e));if(l<bd&&los(&G,e,h,true)){bd=l;b=i;}}if(b>=0){V3 d=sub(add(G.p[b].pos,v3(0,eye_h(&G.p[b])-.15f,0)),e);H.yaw=atan2f(-d.x,-d.z);H.pitch=atan2f(d.y,hypotf(d.x,d.z))-p->kick*.75f;H.mx=H.mz=0;H.want=-1;H.buttons=frames%14<4?IN_FIRE:0;}}autoin=true;}}
void app_map(int m){S.map=m;}
void app_home(void){st=ST_TITLE;sel=0;}
int app_crates(void){return S.crates[0]+100*S.crates[1]+10000*S.crates[2];}

void app_faces(int k){static const int sty[]={0,1,3,4,5,6,NPLAIN,NPLAIN+1};float t=T;T=0;
  if(k<4){setcam(v3(24.15f,1.35f,31.9f),0,-.17f,40*PI/180);sky();drawmap();srand(k*7+3);for(int i=0;i<5;i++){Look l;if(k==1){special_look((i*7+2)%nspecial,&l,rlk,0);}else if(k==3)special_look((i*5+11)%nspecial,&l,rlk,0);else{random_look(&l,rlk,0);l.wear=k==0?0:1+(i*3)%O_N;l.knife=i;}dteam=0;dband=i;dude(&l,i&1,v3(22.5f+i*.82f,0,28.0f),PI+.35f-i*.17f,0,0,i*1.3f,0,k==2?0:W_ZIPPER+i,0,0,false,0);}dteam=dband=-1;}
  else if(k==4||k==5){gfx_2d();color(30,38,52,255);rect(-4,0,408,240);flush2();for(int i=0;i<8;i++)showgun(-2-i,k==5?1+i*2:0,104+(i%2)*192,32+(i/2)*58,130);}
  else if(k==6||k==7){gfx_2d();color(30,38,52,255);rect(-4,0,408,240);flush2();app_depth=0;for(int i=0;i<18;i++)showwear(k==6?C_SUIT:C_HAT,pool(k==6?C_SUIT:C_HAT,i%total(k==6?C_SUIT:C_HAT)),36+(i%6)*66,42+(i/6)*78,k==6?74:66,.35f);app_depth=1;}
  (void)sty;T=t;}
#endif
