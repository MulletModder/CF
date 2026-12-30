// Counter Force: menus, drawing, HUD and the touch screen. Runs on the console and on a PC (host/) for testing.
#include "game.h"
#include "gfx.h"
#include "net.h"
#include "modelids.h"
#include "mapdata.h"
#include "sndids.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
Game G; float app_depth=1;
enum{ST_TITLE,ST_MAKER,ST_SETUP,ST_OPT,ST_HELP,ST_GAME,ST_PAUSE,ST_SKINS,ST_CRATE,ST_ONLINE,ST_LOBBY};
typedef struct{int magic;Look me;int mode,sens,gyro,invert,assist,music,small,skill,per,first,side;uint32_t owned;int crates,wins;uint8_t paint[W_POPPER];int split;}Save;
static Save S={0x465A4B36,{1,0,0,7,1,0,"Player",0,0,0,0,0,0,0,0,0,0,0,3},0,5,0,0,1,1,0,1,5,7,0};
typedef struct{int magic;struct{uint8_t f[6];char name[12];}me;int rest[10];}SaveV1; // v0.1 had no nose
static int st,sel,cursor,shopOpen,frames;static float T,shake,msgT,hitT,killT,crossT,bobT,swayx,swayy,menuT;static char msg[64];static int spec;static bool crouchT;
typedef struct{V3 p,v;float t,life,size;uint8_t c[4];int kind;}Part;static Part pt[160];static int pn;
typedef struct{V3 a,b;float t;}Tracer;static Tracer tr[24];static int tn;
typedef struct{V3 p,n;float t;}Hole;static Hole holes[48];static int hn;
typedef struct{int tex,first,n;float a[3],b[3];}Chunk;static Chunk*ch;static int nch,vbMap,vbMod,*mod;
enum{TX_FACES=11,TX_FONT,TX_BLOB,TX_CAMO,TX_IRIS,TX_BEARD};static int tex[17],stex[NSKIN],texLogo;
typedef struct{uint16_t x,y,w,h;float adv;}Met;static Met*met;
static const uint8_t SKIN[8][3]={{255,224,194},{240,190,146},{205,146,102},{146,96,66},{98,64,48},{156,206,150},{250,214,96},{176,186,236}};
static const uint8_t TOPC[NTOPCOL][3]={{58,42,36},{112,120,78},{196,166,116},{70,96,74},{66,84,122},{214,208,192},{140,86,54},{170,58,48},{30,28,32},{226,184,104},{198,98,46},{150,152,156}};
static const uint8_t LEGC[4][3]={{150,132,98},{104,112,78},{92,100,112},{66,66,70}};
static const uint8_t CAMOC[2][3]={{214,150,92},{92,142,140}},VESTC[2][3]={{112,78,50},{44,62,74}},BOOTC[3]={58,48,42};
static const uint8_t TEAMC[2][3]={{240,132,52},{44,156,164}};static const uint8_t IRISC[8][3]={{128,78,44},{178,112,52},{120,128,62},{62,142,84},{74,138,206},{132,150,164},{214,158,48},{142,98,190}};
static const uint8_t GLASC[8][3]={{44,44,48},{150,96,54},{214,176,92},{190,194,200},{186,52,46},{58,96,166},{84,116,72},{238,236,228}};
static const uint8_t MASKC[NMASKCOL][3]={{46,46,50},{104,114,74},{190,164,118},{58,76,112},{232,230,222},{176,52,46},{134,138,142},{52,140,140},{124,138,86},{208,176,122},{92,112,148}}; // the last three are camo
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
    if(d<-r||fabsf(v.x)-d*tx>r*sqrtf(1+tx*tx)||fabsf(v.y)-d*th>r*sqrtf(1+th*th))continue;M4 I=ident();gfx_draw(vbMap,c->first,c->n,tex[c->tex],&I,0,0,0,F_CULL);}}
static void sky(void){static const uint8_t c[4][3]={{246,214,170},{190,216,226},{108,168,208},{70,132,190}};static const float el[4]={-.12f,.12f,.45f,1.3f};static Vtx v[12*3*6];int n=0;
  for(int i=0;i<12;i++)for(int j=0;j<3;j++){static const int o[6][2]={{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}};for(int k=0;k<6;k++){float a=(i+o[k][0])*PI/6;int e=j+o[k][1];float r=60;v[n++]=(Vtx){eye.x+cosf(a)*cosf(el[e])*r,eye.y+sinf(el[e])*r,eye.z+sinf(a)*cosf(el[e])*r,0,0,c[e][0],c[e][1],c[e][2],255};}}
  gfx_dyn(v,n,tex[10],0,F_NOWRITE|F_NOTEST);}
static void gun(int w,M4 m,int skin){if(skin<=0||skin>=NSKIN||w>=W_POPPER){part(M_W0+w,&m,WHT,1,tex[10],0,0,F_CULL);return;}
  part(M_P0+w*2,&m,WHT,1.12f,stex[skin],skin==1?m.m[0][2]*.45f+m.m[1][2]*.3f:0,0,F_CULL);part(M_Q0+w*2,&m,WHT,1,tex[10],0,0,F_CULL);} // gold catches the light as it turns
static bool visible(V3 p,float r){V3 v=xf(&view,p);float th=tanf(fov/2),tx=th*400/240*1.08f,d=-v.z;return d>-r&&fabsf(v.x)-d*tx<r*2&&fabsf(v.y)-d*th<r*1.6f;}
static const uint8_t BANDC[NBAND][3]={{252,216,56},{72,144,250},{84,208,92},{196,98,240},{244,246,250}};
static float dscale=1;static int dskin,dband=-1; // size of the figure, and the skin on its gun
static void headp(const Look*l,M4 H,float dist,float dead){const uint8_t*face=SKIN[l->skin&7];part(M_HEAD,&H,face,1,tex[10],0,0,F_CULL);
  int e=dead>0?3:l->eyes%NEYES,mo=l->mouth%NMOUTHS;part(M_EYES,&H,WHT,1,tex[TX_FACES],(e%4)*.25f,(e/4)*.125f,F_BLEND);if(e==5||e==7||e==8)if(dist<16)part(M_IRIS,&H,IRISC[l->iris&7],1,tex[TX_IRIS],(e%4)*.25f,(e/4)*.125f,F_BLEND); // dot eyes stay plain black
  if(l->brow%NBROWS<7&&dist<30){static const float up[NBROWH]={0,-.07f,-.14f,-.21f,.06f};int w=l->brow%NBROWS;M4 bm=mm(H,mm(mt(0,1.30f,0),mm(rx(up[l->browh%NBROWH]),mt(0,-1.30f,0))));part(M_IRIS,&bm,TOPC[l->beardcol%NTOPCOL],.8f,tex[TX_IRIS],(w%4)*.25f,.375f+(w/4)*.125f,F_BLEND);}
  int mk=l->mask%NMASK,top=l->top%NTOPS;int bd=l->beard%NBEARDS;if(bd&&!mk&&dist<30){int c=bd==8?5:bd-1;part(M_BEARD,&H,TOPC[l->beardcol%NTOPCOL],1,tex[TX_BEARD],(c%4)*.25f,(c/4)*.5f,F_BLEND);if(bd==8)part(M_BUSH,&H,TOPC[l->beardcol%NTOPCOL],.95f,tex[10],0,0,F_CULL);}
  if(dist<30&&!mk){if(mo<8)part(M_MOUTH,&H,WHT,1,tex[TX_FACES],mo*.125f,l->lines==1?.625f:l->lines==2?.875f:.5f,F_BLEND);else{int c=mo-8+4*(l->lines%3);part(M_MOUTH,&H,WHT,1,tex[TX_IRIS],(c%8)*.125f,.625f+(c/8)*.125f,F_BLEND);}}if(dist<30&&(!mk||mk==3))part(M_NOSE,&H,WHT,1,tex[TX_FACES],(l->nose&7)*.125f,.75f,F_BLEND);
  bool hair=top==2||top==4||(top>=8&&top!=TOP_HEN);
  M4 HT=top==4?mm(H,mm(mt(0,1.33f,.02f),mm(rx(.5f),mt(0,-1.30f,0)))):hair?H:mm(H,mt(0,top==1||top==3||top==6||top==15?.075f:top==7?.085f:.03f,.02f)); // hats sit clear of the eyes
  if(top&&!(hair&&mk==3))part(M_TOP1+top-1,&HT,TOPC[l->topcol%NTOPCOL],1,tex[10],0,0,top==2||top==5||top==7||top==16?F_CULL:0); // a balaclava hides the hair
  if(top==TOP_HEN)part(M_HENBITS,&HT,WHT,1,tex[10],0,0,F_CULL);
  if(mk&&dist<45){int c=l->maskcol%NMASKCOL;part(M_F1+mk-1,&H,MASKC[c],1,c>7?tex[TX_CAMO]:tex[10],0,0,0);}
  int gl=l->glass%NGLASS;if(gl&&dist<30){static const uint8_t vis[3]={52,56,68};part(M_G1+gl-1,&H,GLASC[l->glasscol&7],1,tex[10],0,0,0);if(gl==5)part(M_L5,&H,vis,1,tex[10],0,0,0);else if(gl>2)part(gl==3?M_L3:M_L4,&H,WHT,1,tex[10],0,0,F_CULL);}}
static void dude(const Look*l,int team,V3 pos,float yaw,float pitch,float crouch,float walk,float speed,int w,float dead,float kick,bool keg,float raise){
  if(!visible(add(pos,v3(0,.9f,0)),1))return;float dist=len(sub(pos,eye));
  M4 R=mm(mt(pos.x,pos.y,pos.z),mm(ry(yaw),ms(dscale,dscale,dscale)));if(dead>0){float a=clampf(dead*3.2f,0,1);a=a*a*PI/2;R=mm(R,mm(mt(0,.16f*sinf(a),0),rx(a)));}
  float bob=fabsf(sinf(walk))*.045f*clampf(speed/3,0,1),dn=.42f*crouch;const uint8_t*tc=TEAMC[team],*sk=SKIN[l->skin&7];float ho=height_off(l),vs=(1.02f+ho)/1.02f;
  for(int s=-1;s<=1;s+=2){float ph=sinf(walk+(s>0?PI:0))*clampf(speed/4,0,1);M4 m=mm(R,mm(mt(s*.103f,ph>0?ph*.07f:0,-ph*.20f-crouch*.05f),mm(rx(ph*.5f),ms(.90f,(1-.35f*crouch)*vs,.90f))));part(M_LEG,&m,LEGC[l->legs&3],1.15f,tex[TX_CAMO],0,0,F_CULL);part(M_BOOT,&m,BOOTC,1,tex[10],0,0,F_CULL);}
  M4 B=mm(R,mm(mt(0,bob-dn*.55f,0),mm(rz(sinf(walk)*.05f*clampf(speed/4,0,1)),ms(.86f,(1-.26f*crouch)*vs,.86f))));part(M_BODY,&B,CAMOC[team],1.1f,tex[TX_CAMO],0,0,F_CULL);part(M_VEST,&B,VESTC[team],1.25f,tex[10],0,0,F_CULL);part(M_SCARF,&B,dband>=0?BANDC[dband]:tc,1.05f,tex[10],0,0,0);
  M4 H=mm(R,mm(mt(0,1.02f+ho+bob*1.4f-dn,0),mm(rx(clampf(pitch,-.9f,.9f)*.6f),mt(0,-1.02f,0))));headp(l,H,dist,dead);
  // ball hands float beside the body; they hold whatever is out
  M4 A=mm(R,mm(mt(0,.95f+ho+bob-dn,0),mm(rx(pitch+kick*2),mt(0,-.95f,0))));bool two=w>=W_ZIPPER&&w<W_POPPER;
  V3 r=v3(.21f,.80f,-.36f),q=two?v3(.10f,.86f,-.62f):w==W_PIP||w==W_THUMPER?v3(.13f,.77f,-.38f):v3(-.30f,.62f,-.10f+sinf(walk)*.12f);if(raise>0){r=v3(.36f,1.5f+sinf(T*9)*.08f,-.05f);q=v3(-.36f,1.5f+sinf(T*9+1)*.08f,-.05f);}
  if(dead>0){r=v3(.5f,.7f,.05f);q=v3(-.5f,.6f,.05f);w=-1;}
  M4 a=mm(A,mt(r.x,r.y,r.z)),b=mm(A,mt(q.x,q.y,q.z));part(M_HAND,&a,sk,1,tex[10],0,0,F_CULL);part(M_HAND,&b,sk,1,tex[10],0,0,F_CULL);
  if(w>=0&&raise<=0)gun(w,mm(A,mt(r.x,r.y+.09f,r.z-.02f)),dskin);
  if(keg){M4 k=mm(B,mm(mt(0,.66f,.25f),mm(rx(PI/2),ms(.8f,.8f,.8f))));part(M_KEG,&k,WHT,1,tex[10],0,0,F_CULL);}}
static Vtx bv[160*6+64*6];
static int bill(int n,V3 p,float s,const uint8_t*c,float a){V3 r=v3(view.m[0][0],view.m[0][1],view.m[0][2]),u=v3(view.m[1][0],view.m[1][1],view.m[1][2]);static const float o[6][2]={{-1,-1},{1,-1},{1,1},{-1,-1},{1,1},{-1,1}};for(int k=0;k<6;k++){V3 q=add(p,add(mul(r,o[k][0]*s),mul(u,o[k][1]*s)));bv[n++]=(Vtx){q.x,q.y,q.z,o[k][0]*.5f+.5f,o[k][1]*.5f+.5f,c[0],c[1],c[2],(uint8_t)clampf(a,0,255)};}return n;}
static int flat(int n,V3 p,V3 nn,float s,int g,int a){V3 r=fabsf(nn.y)>.5f?v3(1,0,0):v3(-nn.z,0,nn.x),u=fabsf(nn.y)>.5f?v3(0,0,-1):v3(0,1,0);static const float o[6][2]={{-1,-1},{1,-1},{1,1},{-1,-1},{1,1},{-1,1}};for(int k=0;k<6;k++){V3 q=add(add(p,mul(nn,.015f)),add(mul(r,o[k][0]*s),mul(u,o[k][1]*s)));bv[n++]=(Vtx){q.x,q.y,q.z,o[k][0]*.5f+.5f,o[k][1]*.5f+.5f,g,g,g,a};}return n;}
static void setcam(V3 e,float yaw,float pitch,float f){eye=e;fov=f;view=mm(mm(rx(-pitch),ry(-yaw)),mt(-e.x,-e.y,-e.z));gfx_camera(&view,f);}
static void spawnp(V3 p,V3 v,float life,float size,int r,int g,int b,int kind){Part*q=&pt[pn++%160];*q=(Part){p,v,0,life,size,{r,g,b,255},kind};}
static float fr(float a){return a*(rand()%2001-1000)/1000.f;}
static const uint8_t HENC[4][3]={{250,246,236},{176,104,58},{72,62,66},{226,184,124}};
static void hen(int i){Chick*c=&G.chick[i];if(c->gone>0||!visible(c->pos,.4f))return;float d=len(sub(c->pos,eye));if(d>42)return;const uint8_t*f=HENC[c->col&3];bool run=c->panic>0;
  float pk=c->wait>0&&!run?fmaxf(0,sinf(T*3.1f+i*1.7f))*fabsf(sinf(T*9+i)):0;M4 R=mm(mt(c->pos.x,c->pos.y+(run?fabsf(sinf(c->walk))*.05f:0),c->pos.z),ry(c->yaw)),B=mm(R,mm(mt(0,.13f,0),mm(rx(-pk*.85f),mm(rz(sinf(c->walk)*.07f),mt(0,-.13f,0)))));
  part(M_CHICKEN,&B,f,1,tex[10],0,0,F_CULL);if(d<22)part(M_CHICKBITS,&B,WHT,1,tex[10],0,0,F_CULL);
  for(int s=-1;s<=1;s+=2){if(d<22||run){M4 w=mm(B,mm(mt(s*.112f,.285f,.01f),rz(s*(run?.9f+.8f*sinf(T*34+i):.06f))));part(M_CHICKWING,&w,f,1,tex[10],0,0,F_CULL);}if(d<22){M4 l=mm(R,mm(mt(s*.045f,.13f,.012f),mm(rx(sinf(c->walk+(s>0?PI:0))*(c->wait>0?0:.6f)),mt(0,-.13f,0))));part(M_CHICKFOOT,&l,WHT,1,tex[10],0,0,F_CULL);}}}
static void world(int hide){
  sky();drawmap();int n=0;
  for(int i=0;i<48;i++)if(holes[i].t>0&&len(sub(holes[i].p,eye))<25)n=flat(n,holes[i].p,holes[i].n,.035f,20,200);
  for(int i=0;i<G.n;i++){Player*p=&G.p[i];if(i==hide||(!p->alive&&p->deadT>.5f))continue;if(visible(p->pos,1)){float y=p->pos.y;n=flat(n,v3(p->pos.x,y,p->pos.z),v3(0,1,0),.36f,0,130);}}
  for(int i=0;i<NCHICK;i++)if(G.chick[i].gone<=0&&visible(G.chick[i].pos,.4f)&&len(sub(G.chick[i].pos,eye))<25)n=flat(n,G.chick[i].pos,v3(0,1,0),.17f,0,120);
  if(n)gfx_dyn(bv,n,tex[TX_BLOB],0,F_BLEND|F_NOWRITE);
  for(int i=0;i<G.n;i++){Player*p=&G.p[i];if(i==hide)continue;if(!p->alive&&p->deadT>9)continue;if(G.human<0&&hypotf(p->pos.x-24,p->pos.z-28.6f)<4.6f)continue;float sp=sqrtf(p->vel.x*p->vel.x+p->vel.z*p->vel.z);dskin=p->cur>=0&&p->cur<W_POPPER?p->skin[p->cur]:0;dband=p->band%NBAND;bool cheer=G.phase>=PH_END&&p->alive&&p->team==G.winner;
    dude(&p->look,p->team,p->pos,p->yaw,p->useT>0?-.5f:p->pitch,p->alive?p->crouch:0,p->walk,p->ground?sp:0,p->cur,p->alive?0:p->deadT+.01f,p->kick,G.carrier==i,cheer?1:0);}dskin=0;dband=-1;
  for(int i=0;i<NCHICK;i++)hen(i);
  for(int i=0;i<16;i++)if(G.drop[i].on){M4 m=mm(mt(G.drop[i].pos.x,G.drop[i].pos.y+.08f,G.drop[i].pos.z),mm(ry(i*2.1f),rz(PI/2)));if(visible(G.drop[i].pos,.6f))gun(G.drop[i].w,m,G.drop[i].skin);}
  for(int i=0;i<16;i++)if(G.nade[i].on){V3 q=G.nade[i].pos;M4 m=mm(mt(q.x,q.y,q.z),mm(rx(G.time*11),rz(G.time*7)));gun(G.nade[i].type,m,0);}
  if(G.planted||G.kegDown){M4 m=mm(mt(G.keg.x,G.keg.y,G.keg.z),mm(ry(.6f),ms(1.1f,1.1f,1.1f)));if(!(G.phase>=PH_END&&G.winner==RUSTLER&&G.reason==1)){part(M_KEG,&m,WHT,1,tex[10],0,0,F_CULL);if(G.planted){static const uint8_t on[3]={255,60,40},of[3]={110,30,26},ok[3]={80,230,110};part(M_LAMP,&m,G.defused?ok:G.beep>.12f&&G.beep<clampf(G.kegT/34,.12f,1)-.1f?of:on,1.3f,tex[10],0,0,0);}}}}
static void fx(void){int n=0; // smoke, sparks and tracers, after everything solid
  for(int i=0;i<6;i++)if(G.smoke[i].on){Smoke*s=&G.smoke[i];float in=clampf((16-s->t)*1.4f,0,1),out=clampf(s->t/2,0,1);for(int k=0;k<9;k++){float a=k*2.4f+i,h=(k%3)*.75f-.5f,r=(k==0?0:1.25f)*in;V3 p=add(s->pos,v3(cosf(a+T*.08f)*r,h*in+.15f*sinf(T*.6f+k),sinf(a+T*.08f)*r));uint8_t g=205+(k*13)%40;uint8_t c[3]={g,g,g};n=bill(n,p,(1.75f)*(.4f+.6f*in),c,250*out);}}
  if(n)gfx_dyn(bv,n,tex[TX_BLOB],0,F_BLEND|F_NOWRITE);n=0;
  for(int i=0;i<160;i++)if(pt[i].life>0){float k=pt[i].t/pt[i].life;n=bill(n,pt[i].p,pt[i].size*(pt[i].kind==1?1+k*1.6f:1-k*.6f),pt[i].c,255*(1-k)*(pt[i].kind==1?.75f:1));}
  for(int i=0;i<G.n;i++){Player*p=&G.p[i];if(p->alive&&p->flash>.3f&&p->cur>0&&!(i==G.human&&hitT>-99&&!spec&&st==ST_GAME)){static const uint8_t c[3]={255,226,130};n=bill(n,add(add(p->pos,v3(0,.9f+height_off(&p->look)-.42f*p->crouch,0)),mul(fwd(p->yaw,p->pitch),1.05f)),.24f,c,255);}}
  if(n)gfx_dyn(bv,n,tex[TX_BLOB],0,F_BLEND|F_NOWRITE);n=0;
  for(int i=0;i<24;i++)if(tr[i].t>0){V3 d=norm(sub(tr[i].b,tr[i].a)),s=mul(norm(v3(d.y*(eye.z-tr[i].a.z)-d.z*(eye.y-tr[i].a.y),d.z*(eye.x-tr[i].a.x)-d.x*(eye.z-tr[i].a.z),d.x*(eye.y-tr[i].a.y)-d.y*(eye.x-tr[i].a.x))),.012f);V3 v[6]={add(tr[i].a,s),sub(tr[i].a,s),sub(tr[i].b,s),add(tr[i].a,s),sub(tr[i].b,s),add(tr[i].b,s)};for(int k=0;k<6;k++)bv[n++]=(Vtx){v[k].x,v[k].y,v[k].z,0,0,255,232,160,(uint8_t)(tr[i].t/.08f*170)};}
  if(n)gfx_dyn(bv,n,tex[10],0,F_BLEND|F_NOWRITE);}
static void viewmodel(Player*p){if(p->cur==W_STORK&&p->scoped)return;
  float dip=p->swap>0?p->swap/.45f*.3f:0;if(p->reload>0){float k=p->reload/WD[p->cur].reload;dip=.16f*sinf(k*PI);}float am=p->scoped?1:0;static float aim;aim+=(am-aim)*.25f;
  float s=.42f,bx=sinf(bobT)*.010f*(1-aim*.8f),by=-fabsf(cosf(bobT))*.010f*(1-aim*.8f);bool melee=p->cur==0,nade=p->cur>=W_POPPER;
  V3 o=v3(.095f*(1-aim*.98f)+bx+swayx,(p->cur<W_ZIPPER?-.082f:-.098f)+aim*(p->cur<W_ZIPPER?.03f:.045f)+by-dip*.5f+swayy,-.20f+p->kick*.35f+(melee?-.12f*p->flash:0));
  M4 inv=mm(mt(eye.x,eye.y,eye.z),mm(ry(p->yaw),rx(p->pitch+p->kick*.75f)));
  M4 g=mm(inv,mm(mt(o.x,o.y,o.z),mm(rx(p->kick*1.6f+dip*1.6f+(melee?.7f-p->flash*1.1f:0)),mm(rz(p->reload>0?dip*2:0),ms(s,s,s)))));
  M4 h=mm(g,mt(0,-.075f,.02f));part(M_HAND,&h,SKIN[p->look.skin&7],1,tex[10],0,0,F_CULL);
  if(!melee&&!nade){bool two=p->cur>=W_ZIPPER;M4 h2=mm(g,two?mt(-.01f,-.055f-(p->reload>0?dip*1.2f:0),-.32f):mt(-.06f,-.10f,.0f));part(M_HAND,&h2,SKIN[p->look.skin&7],1,tex[10],0,0,F_CULL);}
  gun(p->cur,g,p->cur<W_POPPER?p->skin[p->cur]:0);
  if(p->flash>.3f&&p->cur>0&&!nade){static const float L[]={0,.24f,.37f,.43f,.64f,.67f,.68f,.96f};V3 m=xf(&g,v3(0,.035f,-L[p->cur]-.03f));static const uint8_t c[3]={255,226,130};int n=bill(0,m,.05f+.03f*p->flash,c,255);gfx_dyn(bv,n,tex[TX_BLOB],0,F_BLEND|F_NOWRITE);}}
// ------------------------------------------------------------------ setup
void app_init(void){static const char*TN[17]={"concrete","brick","corr","planks","crate","asphalt","tile","metal","plaster","signs","white","faces","font","blob","camo","iris","beard"};for(int i=0;i<17;i++)tex[i]=gfx_tex(TN[i],i<11||i==TX_CAMO);texLogo=gfx_tex("logo",false);for(int i=1;i<NSKIN;i++){char b[12];snprintf(b,12,"skin%d",i);stex[i]=gfx_tex(b,true);}
  int n;uint8_t*d=plat_load("map.bin",&n);int*h=(int*)d;nboxes=h[0];boxes=(Box*)(d+12);nch=h[1];ch=(Chunk*)(d+12+nboxes*24);vbMap=gfx_vbuf((Vtx*)(d+12+nboxes*24+nch*36),h[2]);
  uint8_t*m=plat_load("models.bin",&n);mod=(int*)(m+8);vbMod=gfx_vbuf((Vtx*)(m+8+((int*)m)[0]*8),((int*)m)[1]);met=plat_load("font.met",&n);
  nav_build();Save s;SaveV1 o;if(plat_load_save(&s,sizeof s)&&s.magic==S.magic)S=s;else if(plat_load_save(&o,sizeof o)&&o.magic==0x465A4B31){memcpy(&S.me,&o.me,18);memcpy(&S.mode,o.rest,sizeof o.rest);}else S.mode=plat_new3ds()?0:1;
  G.rng=1234567;game_start(&G,5,0,1,7,0);plat_music(S.music);}
static void save(void){plat_save(&S,sizeof S);}
static void say(const char*s,float t){snprintf(msg,64,"%s",s);msgT=t;}
static void snd3(int s,V3 p,float v,float pitch){V3 d=xf(&view,p);float l=len(d);float k=v/(1+l*l*.012f);if(k<.02f)return;plat_play(s,k,clampf(d.x/(l+1),-1,1)*.8f,pitch);}
static int won;static int nown(void){int n=0;for(int i=1;i<NSKIN;i++)n+=S.owned>>i&1;return n;}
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
      case EV_KILL:if(mine&&e->b!=me){killT=1.6f;}if(e->b==me){spec=1;crouchT=false;shopOpen=0;}break;
      case EV_BOOM:plat_play(S_BOOM,1,0,1);break;case EV_POP:snd3(S_POP,e->p,1.2f,pv);break;case EV_SMOKE:snd3(S_SMOKE,e->p,.8f,1);break;case EV_FLASH:snd3(S_FLASH,e->p,1,1);break;
      case EV_STEP:if(mine)plat_play(S_STEP,.12f,0,pv);else snd3(S_STEP,e->p,.55f,pv);break;case EV_RELOAD:if(mine)plat_play(S_RELOAD,.5f,0,2.2f/WD[e->w].reload);else snd3(S_RELOAD,e->p,.3f,1);break;
      case EV_SWAP:if(mine)plat_play(S_SWAP,.4f,0,1);break;case EV_EMPTY:if(mine)plat_play(S_EMPTY,.5f,0,1);break;case EV_BUY:if(mine)plat_play(S_BUY,.6f,0,1);break;
      case EV_PLANT:if(e->b){plat_play(S_PLANT,.8f,0,1);char b[64];snprintf(b,64,"The bomb is planted on pad %d!",G.plantSite+1);say(b,3);}else snd3(S_SWAP,e->p,.8f,.7f);break;
      case EV_DEFUSE:if(e->b)plat_play(S_DEFUSE,.8f,0,1);else snd3(S_SWAP,e->p,.8f,1.3f);break;case EV_BEEP:snd3(S_BEEP,e->p,.7f,1+.3f*(1-clampf(G.kegT/40,0,1)));break;case EV_BOUNCE:snd3(S_BOUNCE,e->p,.5f,pv);break;
      case EV_KEG:if(e->b){if(mine)say("You have the bomb. Plant it on a pad.",3);}else if(G.p[me].team==RUSTLER)say("The bomb was dropped!",2.5f);break;
      case EV_ROUND:if(e->a<0){plat_play(S_GO,.6f,0,1);shopOpen=0;say(G.p[me].team==RUSTLER?(G.carrier==me?"Plant the bomb on pad 1 or pad 2":"Protect the bomb carrier"):"Guard both pads",3);}break;
      case EV_CLUCK:snd3(e->b?S_SQUAWK:S_CLUCK,e->p,e->b?.6f:.4f,pv*(1+.04f*(e->a%5)));break;case EV_FEATHER:snd3(S_SQUAWK,e->p,.9f,1.25f*pv);break;
      case EV_WIN:S.wins++;won=nown()+S.crates<NSKIN-1;S.crates+=won;save();plat_play(S_WIN,.8f,0,1);break;case EV_LOSE:plat_play(S_LOSE,.8f,0,1);break;}}}
// ------------------------------------------------------------------ input and updates
static void tone(void){plat_play(S_MENU,.4f,0,1);}
static bool hit(const Pad*p,float x,float y,float w,float h){return p->touchDown&&p->tx>=x&&p->tx<x+w&&p->ty>=y&&p->ty<y+h;}
static int step(int v,int d,int n){return (v+d+n)%n;}
static Input H;static int lastPhase,lastRound;static int tab;static const int mrows[3]={8,7,7};static unsigned rlk(void*u){(void)u;return (unsigned)rand();}
static bool dragging;static int dx0,dy0;
static void start(void){save();G.rng=(uint32_t)(T*1000)*2654435761u+frames;game_start(&G,S.per,S.side==2?(frames&1):S.side,S.skill,S.first,&S.me);memcpy(G.p[0].paint,S.paint,W_POPPER);G.p[0].skin[W_PIP]=S.paint[W_PIP];G.p[0].skin[0]=S.paint[0];won=0;st=ST_GAME;spec=0;shopOpen=1;cursor=0;crouchT=false;lastPhase=-1;lastRound=0;H=(Input){0,0,G.p[0].yaw,0,0,-1};memset(pt,0,sizeof pt);memset(holes,0,sizeof holes);plat_music(false);net_match(&G);}
static void attract(void){G.rng+=99;game_start(&G,5,0,1,7,0);plat_music(S.music);}
static bool buy(int it){if(net_mode!=NET_GUEST)return game_buy(&G,0,it);if(can_buy(&G,0,it))return false;net_buy(it);return true;}
static bool autoin; // tests: the bot brain holds the buttons
static void play(const Pad*p,float dt){Player*me=&G.p[0];if(autoin){autoin=false;lastRound=G.round;return;}
  if(G.round!=lastRound){lastRound=G.round;H.yaw=me->yaw;H.pitch=0;spec=0;shopOpen=1;crouchT=false;memset(holes,0,sizeof holes);if(G.swapped==1&&G.round>1){G.swapped=2;say("Switching sides!",3);}}
  if(G.phase==PH_MATCH){if(net_mode==NET_GUEST){if(p->down&(K_B|K_START)){net_close(0);st=ST_TITLE;sel=0;attract();}}else if(p->down&(K_A|K_START)){if(net_mode){net_lobby();st=ST_LOBBY;sel=5;}else st=ST_TITLE,sel=0;attract();}return;}
  if(p->down&K_START){st=ST_PAUSE;sel=0;tone();return;}
  H.want=-1;int b=0;H.mx=p->cx;H.mz=p->cy;float lx=0,ly=0;uint32_t d=p->down,h=p->held;bool m1=S.mode==1;
  bool shop=shopOpen&&can_buy(&G,0,W_POPPER)!=1;if(!shop)shopOpen=0;
  if(shop){ // buying uses the d-pad and A, or touch
    if(d&K_RIGHT)cursor=step(cursor,1,12);if(d&K_LEFT)cursor=step(cursor,-1,12);if(d&K_DOWN)cursor=step(cursor,4,12);if(d&K_UP)cursor=step(cursor,-4,12);
    if((d&K_A)&&!m1)if(!buy(cursor+1))plat_play(S_EMPTY,.5f,0,1);
    for(int i=0;i<12;i++)if(hit(p,4+(i%4)*79,34+(i/4)*58,75,54)){cursor=i;if(!buy(i+1))plat_play(S_EMPTY,.5f,0,1);}
    if(hit(p,230,210,86,28))shopOpen=0;
  }else{
    if(d&K_SELECT&&!m1&&can_buy(&G,0,W_POPPER)!=1)shopOpen=1;
    for(int i=0;i<6;i++)if(hit(p,204,4+i*26,112,24)){int w=i==0?me->primary:i==1?me->pistol:i==2?W_SPANNER:W_POPPER+i-3;if(w||i==2)H.want=w;}
    if(hit(p,204,162,112,24))b|=IN_RELOAD;if(hit(p,204,188,112,24)&&can_buy(&G,0,W_POPPER)!=1)shopOpen=1;
    if(!m1){if(h&K_A)b|=IN_USE;if(d&K_UP)b|=IN_USE;if(d&K_DOWN)crouchT=!crouchT;int nd=0;if(d&(K_RIGHT|K_ZR))nd=1;if(d&K_LEFT)nd=-1;if(nd){int c=me->cur>=W_POPPER?me->cur-W_POPPER:(nd>0?-1:3);for(int k=0;k<3;k++){c=(c+nd+3)%3;if(me->nades[c]){H.want=W_POPPER+c;break;}}}}
  }
  if(m1){if(h&K_X)ly+=1;if(h&K_B)ly-=1;if(h&K_A)lx+=1;if(h&K_Y)lx-=1;if(!shop){if(h&K_UP)b|=IN_USE;if(d&K_RIGHT)H.want=next_weapon(me,1);if(d&K_LEFT)b|=IN_RELOAD;if(d&K_DOWN)crouchT=!crouchT;}if(h&K_SELECT)b|=IN_JUMP;}
  else{lx=p->sx;ly=p->sy;if(h&K_B)b|=IN_JUMP;if(h&K_Y)b|=IN_RELOAD;if(d&K_X)H.want=next_weapon(me,1);if(h&K_ZL)b|=IN_CROUCH;}
  if(h&K_R)b|=IN_FIRE;if(h&K_L)b|=IN_AIM;if(crouchT)b|=IN_CROUCH;if(b&IN_JUMP)crouchT=false;
  static float ramp;float mag=sqrtf(lx*lx+ly*ly);ramp=mag>.1f?clampf(ramp+dt*2.6f,.45f,1):.45f;
  float slow=me->scoped?(me->cur==W_STORK?.22f:.55f):1;float sens=(1.3f+S.sens*.38f)*slow*(m1?ramp:.5f+.5f*ramp);
  if(S.assist&&me->alive){V3 e=v3(me->pos.x,me->pos.y+eye_h(me),me->pos.z),f=fwd(H.yaw,H.pitch);float best=.985f;int bi=-1;for(int i=1;i<G.n;i++){Player*q=&G.p[i];if(!q->alive||q->team==me->team)continue;V3 t=sub(add(q->pos,v3(0,.95f-.3f*q->crouch,0)),e);float l=len(t),c=dot(mul(t,1/l),f);if(l<35&&c>best&&los(&G,e,add(e,t),true)){best=c;bi=i;}}
    if(bi>=0){sens*=.55f;if(mag>.1f||fabsf(p->cx)+fabsf(p->cy)>.3f){V3 t=sub(add(G.p[bi].pos,v3(0,.95f,0)),e);float ty=atan2f(-t.x,-t.z),dy=ty-H.yaw;while(dy>PI)dy-=2*PI;while(dy<-PI)dy+=2*PI;H.yaw+=clampf(dy,-.55f*dt,.55f*dt);}}}
  H.yaw-=lx*sens*dt;H.pitch+=ly*sens*.75f*dt*(S.invert?-1:1);
  if(S.gyro==2||(S.gyro==1&&me->scoped)){H.yaw+=p->gx*slow;H.pitch+=p->gy*slow;}
  if(p->touchDown){dragging=!shop&&p->tx<202;dx0=p->tx;dy0=p->ty;}if(p->touch&&dragging){float k=(.0035f+S.sens*.0011f)*slow;H.yaw-=(p->tx-dx0)*k;H.pitch-=(p->ty-dy0)*k*(S.invert?-1:1);dx0=p->tx;dy0=p->ty;}if(!p->touch)dragging=false;
  H.pitch=clampf(H.pitch,-1.4f,1.4f);H.buttons=b;swayx+=(clampf(lx*.02f,-.02f,.02f)-swayx)*.15f;swayy+=(clampf(-ly*.012f,-.02f,.02f)-swayy)*.15f;
  if(!me->alive&&spec&&me->deadT>1.5f&&(d&(K_R|K_A))){int k=spec;for(int j=0;j<G.n;j++){k=(k+1)%G.n;if(k&&G.p[k].alive&&G.p[k].team==me->team){spec=k;break;}}}
  float sp=sqrtf(me->vel.x*me->vel.x+me->vel.z*me->vel.z);if(me->ground&&sp>.5f)bobT+=dt*sp*2.4f;}
// ---- your PAL: every line of the menu is a set of options that the grid can show
static bool gridOn;static Look sugg[12];static int suggT=-1,suggI;
static uint8_t*optf(Look*l,int t,int r,int*n){uint8_t*f[3][6]={{&l->skin,&l->eyes,&l->iris,&l->brow,&l->browh,&l->nose},{&l->top,&l->topcol,&l->beard,&l->beardcol,&l->lines,0},{&l->glass,&l->glasscol,&l->mask,&l->maskcol,&l->legs,&l->height}};static const int m[3][6]={{8,NEYES,8,NBROWS,NBROWH,8},{NTOPS,NTOPCOL,NBEARDS,NTOPCOL,3,0},{NGLASS,8,NMASK,NMASKCOL,4,NHEIGHT}};
  if(t==0&&r==6){*n=NMOUTHS;return &l->mouth;}if(r>5||!f[t][r]){*n=r==mrows[t]-1?12:1;return 0;}*n=m[t][r];return f[t][r];}
static int optn(int t,int r){int n;Look l;optf(&l,t,r,&n);return n;}
static const uint8_t BH[NBROWH]={4,0,1,2,3}; // eyebrow heights from high to low
static int optget(const Look*l,int t,int r){int n;uint8_t*f=optf((Look*)l,t,r,&n);if(!f)return suggI;if(t==0&&r==4){int k=0;while(k<NBROWH-1&&BH[k]!=*f)k++;return k;}return *f%n;}
static void mixin(Look*l,const Look*n,int t){if(t==0){l->skin=n->skin;l->eyes=n->eyes;l->iris=n->iris;l->brow=n->brow;l->browh=n->browh;l->nose=n->nose;l->mouth=n->mouth;}else if(t==1){l->top=n->top;l->topcol=n->topcol;l->beard=n->beard;l->beardcol=n->beardcol;l->lines=n->lines;}else{l->glass=n->glass;l->glasscol=n->glasscol;l->mask=n->mask;l->maskcol=n->maskcol;l->legs=n->legs;l->height=n->height;}}
static void suggest(void){for(int i=0;i<12;i++)random_look(&sugg[i],rlk,0);suggT=tab;suggI=0;}
static void optput(Look*l,int t,int r,int v){int n;uint8_t*f=optf(l,t,r,&n);if(f)*f=t==0&&r==4?BH[v]:v;else if(r==mrows[t]-1){if(suggT<0)suggest();suggI=v;mixin(l,&sugg[v],t);}}
static bool maker(const Pad*p){if(suggT<0)suggest();if(!gridOn)return false;uint32_t d=p->down;if(p->touchDown||(d&(K_L|K_R|K_X))){gridOn=false;return false;} // moving around inside the grid
  int n=optn(tab,sel),v=optget(&S.me,tab,sel),o=v;if(d&K_RIGHT)v=step(v,1,n);if(d&K_LEFT)v=step(v,-1,n);if((d&K_DOWN)&&v+4<n)v+=4;if((d&K_UP)&&v>=4)v-=4;if(v!=o){optput(&S.me,tab,sel,v);tone();}if(d&(K_A|K_B|K_START)){gridOn=false;tone();}return true;}
static void optput2(Look*l,int t,int r,int v){int n;uint8_t*f=optf(l,t,r,&n);if(f)*f=t==0&&r==4?BH[v]:v;else mixin(l,&sugg[v],t);} // for the previews
// ---- gun skins and crates. Crates only come from winning matches, and never hold a skin twice.
static const char*SKN[NSKIN]={"Plain","Gold","Cheetah","Tiger","Woodland","Desert","Snow","City","Pixel","Midnight","Autumn","Duct tape","Cardboard","Bubble wrap","Picnic","Grandma's couch","Polka dots","Caution tape","Rust bucket","Homework","Old sock"};
static const char*KIND[4]={"","RARE","CAMO","WRAP"};static const uint8_t KINDC[4][3]={{120,132,148},{255,204,64},{120,200,96},{170,178,190}};
static int kind(int k){return !k?0:k<SK_CAMO?1:k<SK_WRAP?2:3;}
static bool owns(int k){return !k||(S.owned>>k&1);}
static int gsel=W_CLATTER,ksel,strip[42],prize;static float rollT,rollD;static char note[48];static float noteT;
#define ROLL 4.8f
static int rollkind(void){int r=rand()%100;return r<10?1+rand()%3:r<45?SK_CAMO+rand()%(SK_WRAP-SK_CAMO):SK_WRAP+rand()%(NSKIN-SK_WRAP);}
static float rollpos(void){float k=1-clampf(rollT/ROLL,0,1);return 3+rollD*(1-k*k*k);}
static void opencrate(void){if(S.crates<=0||nown()>=NSKIN-1){plat_play(S_EMPTY,.5f,0,1);snprintf(note,48,nown()>=NSKIN-1?"Every skin is yours!":"Win a match to earn a crate");noteT=2.5f;return;}
  srand((unsigned)(frames*2654435761u)^(unsigned)(T*4096));do prize=rollkind();while(owns(prize));S.crates--;S.owned|=1u<<prize;save();for(int i=0;i<42;i++)strip[i]=rollkind();strip[36]=prize;rollD=33+(rand()%70-35)*.01f;rollT=0;st=ST_CRATE;}
static void skins(const Pad*p,float dt){uint32_t d=p->down;noteT-=dt;
  if(st==ST_CRATE){int a=(int)(rollpos()+.5f);bool was=rollT>=ROLL;rollT+=dt;if((d&(K_A|K_B|K_START)||p->touchDown)&&!was&&rollT>.4f)rollT=ROLL;if(!was&&(int)(rollpos()+.5f)!=a)plat_play(S_TICK,.5f,0,1);if(!was&&rollT>=ROLL)plat_play(S_REVEAL,.8f,0,1);
    if(was&&rollT>ROLL+.3f){if((d&K_A)||hit(p,20,150,280,34)){S.paint[gsel]=ksel=prize;save();st=ST_SKINS;tone();}else if((d&K_B)||hit(p,20,190,280,34)){ksel=prize;st=ST_SKINS;tone();}}return;}
  if((d&K_R)||hit(p,250,0,70,28)){gsel=step(gsel,1,W_POPPER);ksel=S.paint[gsel];tone();}if((d&K_L)||hit(p,0,0,70,28)){gsel=step(gsel,-1,W_POPPER);ksel=S.paint[gsel];tone();}
  int o=ksel;bool pick=d&K_A;if(ksel<NSKIN){int c=ksel%7,r=ksel/7;if(d&K_RIGHT)c=step(c,1,7);if(d&K_LEFT)c=step(c,-1,7);if(d&K_UP)r=r?r-1:0;if(d&K_DOWN)r++;ksel=r>2?NSKIN:r*7+c;}else if(d&K_UP)ksel=NSKIN-4;
  for(int i=0;i<NSKIN;i++)if(hit(p,8+(i%7)*44,32+(i/7)*46,42,44)){ksel=i;pick=true;}if(o!=ksel)tone();if(hit(p,20,206,200,30)){ksel=NSKIN;pick=true;}
  if((d&K_X)||(pick&&ksel==NSKIN)){opencrate();return;}
  if(pick){if(owns(ksel)){S.paint[gsel]=ksel;plat_play(S_BUY,.5f,0,1);snprintf(note,48,"%s is on your %s",SKN[ksel],WD[gsel].name);}else{plat_play(S_EMPTY,.5f,0,1);snprintf(note,48,"Locked: it comes from crates");}noteT=2.5f;}
  if((d&K_B)||hit(p,228,206,84,30)){save();st=ST_TITLE;sel=3;tone();}}
#define NOPT 7
static void menus(const Pad*p,float dt){uint32_t d=p->down;if(st==ST_SKINS||st==ST_CRATE){skins(p,dt);return;}if(st==ST_MAKER&&maker(p))return;int n=st==ST_TITLE?7:st==ST_ONLINE?3:st==ST_LOBBY?(net_mode==NET_HOST&&net_state==NS_LOBBY?6:1):st==ST_SETUP?5:st==ST_OPT?NOPT:st==ST_PAUSE?3:st==ST_MAKER?mrows[tab]:1;int old=sel;
  if(d&K_DOWN)sel=step(sel,1,n);if(d&K_UP)sel=step(sel,-1,n);if(old!=sel)tone();int dir=(d&K_RIGHT)?1:(d&K_LEFT)?-1:0;bool ok=d&(K_A|K_START);bool back=d&K_B;
  float rh=st==ST_TITLE?30:st==ST_MAKER?24:st==ST_OPT?28:34,y0=st==ST_TITLE?26:st==ST_MAKER?46:30;
  for(int i=0;i<n;i++)if(st!=ST_HELP&&hit(p,20,y0+i*rh,280,rh-3)){sel=i;tone();if(st==ST_TITLE||st==ST_PAUSE||st==ST_ONLINE||(st==ST_LOBBY&&n==1))ok=true;else dir=p->tx<160&&p->tx>110?-1:1;if((st==ST_SETUP&&i==4)||(st==ST_LOBBY&&i==5)||(st==ST_MAKER&&(i==mrows[tab]-1||(i==5&&tab==1)))||(st==ST_OPT&&i==NOPT-1))ok=true;}
  switch(st){
    case ST_TITLE:if(ok){tone();static const int to[7]={ST_SETUP,ST_ONLINE,ST_MAKER,ST_SKINS,ST_OPT,ST_HELP,-1};net_msg[0]=0;if(sel==6){menuT=-1;return;}st=to[sel];sel=0;}break;
    case ST_SETUP:if(dir){if(sel==0)S.side=step(S.side,dir,3);if(sel==1)S.skill=step(S.skill,dir,3);if(sel==2)S.per=1+step(S.per-1,dir,5);if(sel==3){static const int f[3]={4,7,10};int k=S.first==4?0:S.first==7?1:2;S.first=f[step(k,dir,3)];}tone();}if(ok&&(sel==4||(d&(K_START))))start();else if(ok&&!dir)sel=step(sel,1,5);if(back){st=ST_TITLE;sel=0;save();}break;
    case ST_ONLINE:if(ok){tone();if(sel==0){net_host(&S.me,S.paint);st=ST_LOBBY;sel=5;}else if(sel==1){char c[12]="";if(plat_ask(c,8,"Room code (6 letters and numbers)")){net_join(c,&S.me,S.paint);st=ST_LOBBY;sel=0;}}else back=true;}if(back){st=ST_TITLE;sel=1;}break;
    case ST_LOBBY:{bool host=n==6;if(back||(!host&&ok)){net_close(0);save();st=ST_ONLINE;sel=0;tone();break;}if(!host)break;
      if(dir){if(sel==0)S.side=step(S.side,dir,3);if(sel==1)S.split^=1;if(sel==2)S.skill=step(S.skill,dir,3);if(sel==3){char nm[8][12];int k=(net_names(nm)+1)/2;S.per=k+step(S.per-k,dir,6-k);}if(sel==4){static const int f[3]={4,7,10};int k=S.first==4?0:S.first==7?1:2;S.first=f[step(k,dir,3)];}tone();}
      if(ok&&(sel==5||(d&K_START)))start();}break;
    case ST_MAKER:{Look*l=&S.me;int pg=(d&(K_R|K_X))?1:(d&K_L)?-1:0;if(pg||hit(p,20,24,280,20)){tab=pg?step(tab,pg,3):(p->tx-20)/94;if(tab>2)tab=2;if(sel>=mrows[tab])sel=mrows[tab]-1;tone();break;}
      if(dir&&!(tab==1&&sel==5)){optput(l,tab,sel,step(optget(l,tab,sel),dir,optn(tab,sel)));tone();}
      if(ok&&sel==5&&tab==1)plat_name(l->name,11);else if(ok&&sel==mrows[tab]-1){suggest();optput(l,tab,sel,0);gridOn=!p->touchDown;tone();}else if(ok&&!p->touchDown){gridOn=true;tone();}
      if(back||(p->touchDown&&p->ty<22&&p->tx>240)){st=ST_TITLE;sel=2;save();}}break;
    case ST_OPT:if(dir||ok){int k=dir?dir:1;if(sel==0)S.mode^=1;if(sel==1)S.sens=1+step(S.sens-1,k,10);if(sel==2)S.gyro=step(S.gyro,k,3);if(sel==3)S.invert^=1;if(sel==4)S.assist^=1;if(sel==5){S.music^=1;if(G.human<0)plat_music(S.music);}if(sel==6&&ok)back=true;tone();}if(back){save();st=G.human>=0?ST_PAUSE:ST_TITLE;sel=G.human>=0?1:4;}break;
    case ST_HELP:if(ok||back||p->touchDown){st=ST_TITLE;sel=5;tone();}break;
    case ST_PAUSE:if(back||(ok&&sel==0))st=ST_GAME;else if(ok&&sel==1){st=ST_OPT;sel=0;}else if(ok&&sel==2){net_close(0);st=ST_TITLE;sel=0;attract();}break;}}
static void online(void){ // follow what the connection does
  if(net_mode==NET_HOST){char nm[8][12];int k=(net_names(nm)+1)/2;if(S.per<k)S.per=k;net_setup=(NetSetup){S.split,S.skill,S.per,S.first};}
  bool ing=st==ST_GAME||st==ST_PAUSE||(st==ST_OPT&&G.human>=0);
  if(net_state==NS_FAIL){net_state=NS_IDLE;if(ing)attract();st=ST_ONLINE;sel=0;return;}
  if(net_mode==NET_GUEST&&net_state==NS_GAME&&st==ST_LOBBY){memset(&G,0,sizeof G);H=(Input){0,0,0,0,0,-1};st=ST_GAME;spec=0;shopOpen=1;cursor=0;crouchT=false;lastRound=0;won=0;memset(pt,0,sizeof pt);memset(holes,0,sizeof holes);plat_music(false);net_client(&G,&H,.001f);}
  if(net_mode==NET_GUEST&&net_state==NS_LOBBY&&ing){attract();st=ST_LOBBY;sel=0;}}
bool app_update(const Pad*p,float dt){frames++;T+=dt;menuT=0;net_poll(dt);online();
  for(int i=0;i<160;i++)if(pt[i].life>0){pt[i].t+=dt;if(pt[i].t>=pt[i].life){pt[i].life=0;continue;}if(!pt[i].kind)pt[i].v.y-=9*dt;if(pt[i].kind==2){pt[i].v=mul(pt[i].v,1-2.2f*dt);pt[i].v.y-=2.6f*dt;}pt[i].p=add(pt[i].p,mul(pt[i].v,dt));if(pt[i].p.y<.03f){pt[i].p.y=.03f;pt[i].v=v3(0,0,0);}}
  for(int i=0;i<24;i++)tr[i].t-=dt;for(int i=0;i<48;i++)holes[i].t-=dt;msgT-=dt;hitT-=dt;killT-=dt;shake=shake>0?shake-dt*1.4f:0;
  if(st==ST_GAME)play(p,dt);else menus(p,dt);if(menuT<0)return false;
  bool held=st==ST_PAUSE||(st==ST_OPT&&G.human>=0);if(held&&net_mode){H.mx=H.mz=0;H.buttons=0;H.want=-1;}
  if(net_mode==NET_GUEST&&net_state==NS_GAME&&G.client){net_client(&G,&H,dt);events();}
  else if(!held||net_mode){int k=dt>.024f?2:1;static Event keep[MAXEV];int nk=0;for(int i=0;i<k;i++){game_step(&G,&H,dt/k);for(int j=0;j<G.nev&&nk<MAXEV;j++)keep[nk++]=G.ev[j];H.want=-1;}memcpy(G.ev,keep,nk*sizeof(Event));G.nev=nk;if(G.human>=0)net_after(&G);events();if(G.phase==PH_MATCH&&G.human<0)game_start(&G,5,0,1,7,0);}
  return true;}
// ------------------------------------------------------------------ top screen
static void icon(int w,float x,float y,float s){ // tiny weapon silhouettes for the feed and buttons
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
  for(int i=0;i<4;i++)if(G.feed[i].t>0&&G.time-G.feed[i].t<5){Feed*f=&G.feed[i];const char*v=pname(&G,f->victim),*a=f->who>=0&&f->who!=f->victim?pname(&G,f->who):"";float w=tw(v,0,.86f)+tw(a,0,.86f)+48+(f->head?10:0),x=396-w,y=32+i*17;box2(x,y,w,15,30,31,34,170);int ta=f->who>=0?G.p[f->who].team:0,tv=G.p[f->victim].team;color(TEAMC[ta][0],TEAMC[ta][1]+30,TEAMC[ta][2]+30,255);text(x+4,y-1,a,0,.86f,0);float m=x+8+tw(a,0,.86f);color(255,255,255,255);icon(f->w,m,y+4,.9f);if(f->head){color(255,90,70,255);disc(m+36,y+7.5f,3.5f);}color(TEAMC[tv][0],TEAMC[tv][1]+30,TEAMC[tv][2]+30,255);text(396-4-tw(v,0,.86f),y-1,v,0,.86f,0);}
  // names over friends near the middle of the screen
  if(me&&p->alive&&G.phase!=PH_BUY)for(int i=1;i<G.n;i++){Player*q=&G.p[i];if(q->team!=p->team||!q->alive)continue;V3 v=xf(&view,add(q->pos,v3(0,1.95f,0)));if(v.z>-1)continue;float k=120/tanf(fov/2)/-v.z,x=200+v.x*k,y=120-v.y*k;if(fabsf(x-200)<70&&fabsf(y-120)<90&&-v.z<25&&los(&G,eye,add(q->pos,v3(0,1.5f,0)),true)){const uint8_t*c=BANDC[q->band%NBAND];color(c[0],c[1],c[2],235);stext(x,y-10,q->look.name,0,.8f,1);}}
  if(p->useT>0){float t=p->team==RUSTLER?3:p->kit?4.5f:9;box2(130,150,140,24,30,31,34,210);color(255,255,255,255);text(200,149,p->team==RUSTLER?"Planting the bomb...":"Defusing the bomb...",0,.86f,1);color(70,78,90,255);rect(138,166,124,4);color(250,206,90,255);rect(138,166,124*p->useT/t,4);}
  else if(me&&p->alive&&S.mode<2){const char*u=S.mode?"D-pad up":"A";b[0]=0;if(G.phase==PH_LIVE&&G.carrier==0&&in_pad(p->pos)>=0)snprintf(b,64,"Hold %s to plant the bomb",u);else if(G.phase==PH_PLANTED&&p->team==WARDEN&&len(sub(G.keg,p->pos))<1.5f)snprintf(b,64,"Hold %s to defuse the bomb",u);else for(int i=0;i<16;i++)if(G.drop[i].on&&p->primary&&G.drop[i].w>=W_ZIPPER&&len(sub(G.drop[i].pos,p->pos))<1)snprintf(b,64,"%s: take the %s",u,WD[G.drop[i].w].name);if(b[0]){color(255,240,200,255);stext(200,150,b,0,1,1);}}
  if(killT>0&&me){color(255,255,255,(int)(255*clampf(killT,0,1)));snprintf(b,64,"%s is out",G.feed[0].who==0?pname(&G,G.feed[0].victim):"Rival");stext(200,172,b,0,1,1);}
  if(G.phase==PH_BUY){color(255,240,200,255);snprintf(b,64,"Round %d  -  %s",G.round,TEAMN[mt]);stext(200,48,b,1,.72f,1);stext(200,74,"Buy gear on the touch screen",0,1,1);}
  else if(G.phase==PH_END){static const char*W[4]={"Everyone on the other side is out","The bomb went off","The bomb was defused","The insurgents ran out of time"};int w=G.winner;box2(80,52,240,52,TEAMC[w][0]*2/3,TEAMC[w][1]*2/3,TEAMC[w][2]*2/3,225);color(255,255,255,255);snprintf(b,64,"%s WIN",TEAMN[w]);text(200,52,b,1,.86f,1);text(200,82,W[G.reason],0,1,1);}
  else if(G.phase==PH_MATCH){int w=G.matchWinner;box2(60,60,280,100,30,31,34,235);color(TEAMC[w][0],TEAMC[w][1]+30,TEAMC[w][2]+30,255);text(200,62,w==mt?"YOU WIN THE MATCH":"MATCH LOST",1,.9f,1);color(255,255,255,255);snprintf(b,64,"%d - %d",G.score[mt],G.score[!mt]);text(200,90,b,1,1,1);snprintf(b,64,"You: %d knockouts, %d outs.  %s",G.p[0].kills,G.p[0].deaths,net_mode==NET_GUEST?"B: leave":"Press A");text(200,132,b,0,1,1);if(w==mt){box2(60,166,280,26,150,104,40,240);color(255,240,200,255);text(200,169,won?"You won a crate! Open it in Gun skins.":"Every gun skin is already yours!",0,1,1);}}
  else if(msgT>0){color(255,240,200,(int)(255*clampf(msgT*2,0,1)));stext(200,48,msg,0,1.15f,1);}}
static void texq(float x,float y,float w,float h,int t,int a){flush2();Vtx v[6];static const int o[6]={0,1,2,0,2,3};float X[4]={x,x+w,x+w,x},Y[4]={y,y,y+h,y+h},U[4]={0,1,1,0},V_[4]={0,0,h/w,h/w};for(int i=0;i<6;i++){int k=o[i];v[i]=(Vtx){X[k],Y[k],0,U[k],V_[k],a,a,a,255};}gfx_dyn(v,6,t,0,F_NOTEST|F_NOWRITE);}
static const char*ROWN[3][8]={{"Face color","Eyes","Eye color","Eyebrows","Eyebrow height","Nose","Mouth","Surprise me"},{"Hat or hair","Its color","Facial hair","Beard and brow color","Smile lines","Name","Surprise me"},{"Glasses","Frame color","Face mask","Mask color","Trousers","Height","Surprise me"}};
static void makertop(void){Look*l=&S.me;char b[64];setcam(v3(25.02f,1.68f,28.0f),0,0,38*PI/180);sky();drawmap();dskin=S.paint[S.side==1?W_STEADY:W_CLATTER];dude(l,S.side==1,v3(24,.9f,24.95f),PI+atan2f(1.02f,3.05f)+sinf(T*.8f)*.35f,0,0,T*3,0,S.side==1?W_STEADY:W_CLATTER,0,0,false,0);dskin=0;
  // the grid beside the PAL: twelve small PALs, each with one of the options
  int r=sel<mrows[tab]?sel:0,n=optn(tab,r),cur=optget(l,tab,r),pg=cur/12,np=(n+11)/12;bool name=tab==1&&r==5,mix=r==mrows[tab]-1,full=(tab==2&&r>=4);gfx_2d();color(255,255,255,255);stext(84,213,l->name,1,.8f,1);
  box2(166,6,230,228,34,35,38,255);color(250,206,90,255);text(176,8,ROWN[tab][r],0,1.05f,0);if(np>1){snprintf(b,64,"%d/%d",pg+1,np);color(170,180,194,255);text(388,8,b,0,1,2);}
  if(name){color(200,208,218,255);text(281,104,"Press A to type a name",0,1,1);flush2();return;}
  for(int i=0;i<12&&pg*12+i<n;i++){float x=173+(i%4)*55,y=30+(i/4)*61;bool on=pg*12+i==cur;if(on)box2(x-2,y-2,55,61,250,206,90,255);box2(x,y,51,57,on?120:72,on?124:75,on?132:81,255);}
  color(170,180,194,255);text(281,214,gridOn?"D-pad: pick   A: done":mix?"A: new set   left/right: pick":"A: pick from the grid",0,.9f,1);flush2();
  app_depth=0;setcam(v3(0,0,0),0,0,38*PI/180);const float D=1.8f,k=2*D*tanf(19*PI/180)/240;
  for(int i=0;i<12&&pg*12+i<n;i++){Look t=*l;optput2(&t,tab,r,pg*12+i);if((tab==0&&r>=5)||(tab==1&&(r==0||r==2||r==4)))t.mask=0;if(tab==0&&r>=1&&r<=4)t.glass=0;bool on=pg*12+i==cur;
    float x=(173+(i%4)*55+25.5f-200)*k,y=(120-(30+(i/4)*61+(full?53:31)))*k;float turn=PI+atan2f(-x,D)+(on?sinf(T*2)*.3f:0);
    if(full){dscale=.165f;dude(&t,S.side==1,v3(x,y,-D),turn,0,0,0,0,-1,0,0,false,0);dscale=1;}
    else{bool hat=(tab==1&&r<2)||mix;float s=hat?.29f:.355f;if(tab==1&&r==0&&t.top==16)turn+=.9f;M4 H=mm(mt(x,y,-D),mm(ry(turn),mm(rx(-atan2f(y,D)),mm(ms(s,s,s),mt(0,hat?-1.38f:-1.31f,0)))));headp(&t,H,2,0);}}
  app_depth=1;}
static void showgun(int w,int skin,float px,float py,float size){static const float L[W_POPPER]={.52f,.30f,.45f,.74f,1.03f,1.06f,1.02f,1.37f},C[W_POPPER]={.21f,.09f,.14f,.05f,.12f,.14f,.17f,.27f};const float D=1.8f,k=2*D*tanf(19*PI/180)/240;float s=size*k/L[w];app_depth=.4f;setcam(v3(0,0,0),0,0,38*PI/180);
  M4 m=mm(mt((px-200)*k,(120-py)*k,-D),mm(rx(.10f),mm(ry(-PI/2+sinf(T*.9f)*.55f),mm(ms(s,s,s),mt(0,-.01f,C[w])))));gun(w,m,skin);app_depth=1;}
static void skinstop(void){char b[64];setcam(v3(24.2f,2.06f,27.3f),0,-.03f,38*PI/180);sky();drawmap();gfx_2d();color(26,27,30,205);rect(-4,0,408,240);
  if(st==ST_CRATE&&rollT<ROLL){float pos=rollpos();color(250,206,90,255);stext(200,22,"Opening a crate...",1,.9f,1);color(10,14,20,255);rect(-4,78,408,96);for(int i=(int)pos-4;i<=(int)pos+4;i++)if(i>=0&&i<42){float x=200+(i-pos)*78-36;const uint8_t*c=KINDC[kind(strip[i])];texq(x,84,72,72,stex[strip[i]],255);color(c[0],c[1],c[2],255);rect(x,158,72,8);}
    color(255,255,255,255);rect(199,72,2,108);tri2(192,68,208,68,200,78);tri2(192,184,208,184,200,174);flush2();return;}
  int k=st==ST_CRATE?prize:ksel<NSKIN?ksel:S.paint[gsel];const uint8_t*c=KINDC[kind(k)];
  if(st==ST_CRATE){for(int i=0;i<12;i++){float a=T*.25f+i*PI/6;color(c[0],c[1],c[2],34);tri2(200,112,200+cosf(a)*260,112+sinf(a)*260,200+cosf(a+.26f)*260,112+sinf(a+.26f)*260);}color(250,206,90,255);stext(200,8,"New gun skin!",1,.8f,1);}
  else{color(255,255,255,255);stext(200,8,WD[gsel].name,1,.9f,1);}
  color(c[0],c[1],c[2],255);if(k){stext(200,184,KIND[kind(k)],0,1,1);}color(255,255,255,255);snprintf(b,64,"%s%s",SKN[k],owns(k)?"":"  (locked)");stext(200,198,b,1,.8f,1);flush2();showgun(gsel,k,200,112,gsel==W_PIP?170:gsel==W_STORK?310:270);}
static void grad(float x0,float y0,float x1,float y1,int a,int b){int s=nq;rect(x0,y0,x1-x0,y1-y0);for(int i=s;i<nq;i++){int c=q2[i].y>y0+.5f?b:a;q2[i].r=c;q2[i].g=c+1;q2[i].b=c+3;q2[i].a=255;}}
// the grey backdrop: light in the middle, darker toward the edges
static void backdrop(void){gfx_2d();color(255,255,255,255);grad(-4,0,404,120,150,196);grad(-4,120,404,240,196,104);float cx=200,cy=92;for(int i=0;i<24;i++){float a=i*PI/12,b=(i+1)*PI/12;int s=nq;tri2(cx,cy,cx+cosf(a)*250,cy+sinf(a)*150,cx+cosf(b)*250,cy+sinf(b)*150);for(int k=s;k<nq;k++){q2[k].r=q2[k].g=q2[k].b=246;q2[k].a=k==s?215:0;}}flush2();}
static void logo(float x,float y,float w,int r,int g,int b){flush2();float h=w/3;Vtx v[6];static const int o[6]={0,1,2,0,2,3};float X[4]={x,x+w,x+w,x},Y[4]={y,y,y+h,y+h},U[4]={0,.75f,.75f,0},V_[4]={0,0,1,1};for(int i=0;i<6;i++){int k=o[i];v[i]=(Vtx){X[k],Y[k],0,U[k],V_[k],r,g,b,255};}gfx_dyn(v,6,texLogo,0,F_BLEND|F_NOTEST|F_NOWRITE);}
void app_top(float eyeSide){(void)eyeSide;
  bool ing=(st==ST_GAME||st==ST_PAUSE||(st==ST_OPT&&G.human>=0));
  if(ing){Player*p=&G.p[0];int hide=0;
    if(p->alive||p->deadT<1.5f){float dy=p->alive?0:clampf(p->deadT*2.5f,0,1)*1.05f;float z=p->scoped?20:62;static float fz=62;fz+=(z-fz)*.35f;app_depth=p->scoped&&p->cur==W_STORK?0:1;setcam(add(add(p->pos,net_smooth()),v3(fr(shake*.05f),eye_h(p)-dy+fr(shake*.05f),fr(shake*.05f))),p->yaw,p->pitch+p->kick*.75f,fz*PI/180);if(!p->alive)hide=0;}
    else{app_depth=1;if(spec<1||!G.p[spec].alive||G.p[spec].team!=p->team)for(int i=1;i<G.n;i++)if(G.p[i].alive&&G.p[i].team==p->team){spec=i;break;}Player*q=&G.p[spec>0&&spec<G.n?spec:1];hide=-1;V3 at=add(q->pos,v3(0,1.55f,0)),bk=mul(fwd(q->yaw,-.12f),-1);float d=ray_world(at,bk,2.6f,0)-.25f;if(d<.3f)d=.3f;setcam(add(at,mul(bk,d)),q->yaw,-.12f,62*PI/180);}
    world(hide);if(p->alive)viewmodel(p);fx();gfx_2d();hud(p);
    if(!p->alive&&p->deadT>1.5f&&G.phase<PH_END){char b[48];snprintf(b,48,"Watching %s   (R: next)",pname(&G,spec));color(255,255,255,255);stext(200,190,b,0,1,1);}
    if(st!=ST_GAME){color(10,14,20,150);rect(-4,0,408,240);color(255,240,200,255);stext(200,96,"PAUSED",1,1.2f,1);}
    flush2();return;}
  app_depth=1;
  if(st==ST_MAKER){makertop();return;}if(st==ST_SKINS||st==ST_CRATE){skinstop();return;}
  // title: the bots play a match behind the logo, with a crew in front
  V3 c=v3(24+cosf(T*.05f)*17,7.6f,24+sinf(T*.05f)*8);if(st==ST_TITLE||1){setcam(v3(24.1f,1.75f,30.2f),PI*0+sinf(T*.25f)*.06f,.03f,56*PI/180);(void)c;}
  backdrop();setcam(v3(24.1f,1.0f,31.3f),0,.165f,50*PI/180);{int n=0;for(int i=0;i<4;i++)n=flat(n,v3(22.0f+i*1.4f,0,27.25f+(i==0||i==3?-.35f:0)),v3(0,1,0),.42f,0,120);gfx_dyn(bv,n,tex[TX_BLOB],0,F_BLEND|F_NOWRITE);}
  static const Look cr[4]={{1,0,1,7,1,0,"",0,1,3,0,0,0,0},{3,5,0,4,2,1,"",3,0,0,0,0,0,0},{2,6,4,15,5,2,"",1,0,4,3,0,0,0},{0,3,5,9,0,3,"",2,0,2,0,0,2,1}};static const int cw[4]={W_CLATTER,W_BARNDOOR,W_STEADY,W_STORK};
  for(int i=0;i<4;i++){float x=22.0f+i*1.4f;Look l=i==1?S.me:cr[i];if(i!=1)l.height=2+i%3;else dskin=S.paint[cw[i]];if(i==2)dskin=3;if(i==3)dskin=2;dude(&l,i>1,v3(x,.9f*0,27.25f+(i==0||i==3?-.35f:0)),PI+(1.5f-i)*.16f+sinf(T*.9f+i)*.06f,sinf(T*.7f+i*2)*.05f,0,T*2+i,.25f,cw[i],0,0,i==0,0);dskin=0;}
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
static void head(const char*s){color(250,206,90,255);text(160,1,s,1,.8f,1);}
static void wrap2(float x,float y,const char*s,float w){char l[96];int n=0;l[0]=0;while(*s){char wd[40];int k=0;while(*s&&*s!=' '&&k<38)wd[k++]=*s++;wd[k]=0;while(*s==' ')s++;char t[140];snprintf(t,140,"%s%s%s",l,n?" ":"",wd);if(n&&tw(t,0,1)>w){text(x,y,l,0,1,1);y+=18;snprintf(l,96,"%s",wd);}else snprintf(l,96,"%s",t);n=1;}text(x,y,l,0,1,1);}
void app_bottom(void){gfx_2d();color(255,255,255,255);grad(0,0,320,240,78,30);char b[64];
  switch(st){
    case ST_TITLE:{static const char*I[7]={"Play","Play online","Your PAL","Gun skins","Options","How to play","Quit"};color(180,190,204,255);text(160,3,"D-pad and A, or touch",0,1,1);for(int i=0;i<7;i++){snprintf(b,64,"%d crate%s",S.crates,S.crates==1?"":"s");button(60,26+i*30,200,27,sel==i,I[i],i==3&&S.crates?b:0);}}break;
    case ST_SETUP:{static const char*SD[3]={"Insurgents (plant)","Infidels (defend)","Random"},*K[3]={"Easy","Normal","Hard"};head("New match");button(20,30,280,31,sel==0,"Side",SD[S.side]);button(20,64,280,31,sel==1,"Bots",K[S.skill]);snprintf(b,64,"%d on %d",S.per,S.per);button(20,98,280,31,sel==2,"Team size",b);snprintf(b,64,"first to %d",S.first);button(20,132,280,31,sel==3,"Length",b);button(20,166,280,31,sel==4,"START THE MATCH",0);color(170,180,194,255);text(160,208,"Left/right: change   B: back",0,1,1);}break;
    case ST_MAKER:{static const char*TP[NTOPS]={"none","watch cap","curls","field cap","bob","headset","boonie hat","helmet","crew cut","side part","spikes","flat top","slicked back","afro","mohawk","chicken hat","ponytail"},*LN[3]={"none","mouth corners","cheeks"},*GN[NGLASS]={"none","round","square","sunglasses","wire shades","visor"},*MN[NMASK]={"none","cloth mask","bandana","balaclava","filter mask"};
      static const char*BN[NBROWS]={"soft","arched","thick","stern","worried","thin","furious","none"},*HN[NBROWH]={"normal","low","lower","lowest","high"},*FN[NBEARDS]={"none","stubble","mustache","horseshoe","goatee","chin strap","full beard","mustache and patch","big beard"},*HT[NHEIGHT]={"tiny","short","shortish","medium","tallish","tall","towering"},*PG[3]={"Face","Hair","Gear, body"};Look*l=&S.me;
      color(250,206,90,255);text(20,-1,"Your PAL",1,.66f,0);color(170,180,194,255);text(116,6,"Personal Artillery Loser",0,.74f,0);text(312,3,"Done (B)",0,1,2);
      for(int t=0;t<3;t++){box2(20+t*94,24,92,19,tab==t?250:62,tab==t?206:64,tab==t?90:70,255);if(tab==t)color(40,30,20,255);else color(200,208,218,255);text(66+t*94,24,PG[t],0,1,1);}
      const char*nm[3][7]={{0,0,0,BN[l->brow%NBROWS],HN[l->browh%NBROWH],0,0},{TP[l->top%NTOPS],0,FN[l->beard%NBEARDS],0,LN[l->lines%3],l->name,0},{GN[l->glass%NGLASS],0,MN[l->mask%NMASK],0,0,HT[l->height%NHEIGHT],0}};int v[3][7]={{l->skin,l->eyes,l->iris,0,0,l->nose,l->mouth},{0,l->topcol,0,l->beardcol},{0,l->glasscol,0,l->maskcol,l->legs}};
      const uint8_t*cl[3][7]={{SKIN[l->skin&7],0,IRISC[l->iris&7]},{0,TOPC[l->topcol%NTOPCOL],0,TOPC[l->beardcol%NTOPCOL]},{0,GLASC[l->glasscol&7],0,MASKC[l->maskcol%NMASKCOL],LEGC[l->legs&3]}};
      bool dots=!(l->eyes==5||l->eyes==7||l->eyes==8);for(int i=0;i<mrows[tab];i++){const uint8_t*c=0;b[0]=0;if(i<mrows[tab]-1){const char*q=nm[tab][i];c=cl[tab][i];if(tab==0&&i==2&&dots){c=0;snprintf(b,64,"white eyes only");}else if(tab==1&&i==5)snprintf(b,64,"%s",q);else if(q)snprintf(b,64,"< %s >",q);else if(tab==2&&i==3&&l->maskcol>7)snprintf(b,64,"< camo %d >",l->maskcol-7);else snprintf(b,64,"< %d >",v[tab][i]+1);}
        button(20,46+i*24,280,21,sel==i,ROWN[tab][i],b);if(c){color(c[0],c[1],c[2],255);disc(tab==1&&i==3?222:196,56.5f+i*24,7);}}}break;
    case ST_ONLINE:{head("Play online");static const char*I[3]={"Host a match","Join with a code","Back"};for(int i=0;i<3;i++)button(20,30+i*34,280,31,sel==i,I[i],0);color(255,150,110,255);if(net_msg[0])wrap2(160,140,net_msg,280);else{color(170,180,194,255);wrap2(160,140,"Up to 4 over the internet, 8 on one Wi-Fi, each on their own 3DS. Players never see each other's address. Everyone needs the same version.",290);}}break;
    case ST_LOBBY:{static const char*SD[3]={"Insurgents (plant)","Infidels (defend)","Random"},*KK[3]={"Easy","Normal","Hard"};
      if(net_mode==NET_HOST&&net_state==NS_LOBBY){color(170,180,194,255);text(160,6,"B: close the room",0,1,1);button(20,30,280,31,sel==0,"Your side",SD[S.side]);button(20,64,280,31,sel==1,"Friends play",S.split?"split up":"with you");button(20,98,280,31,sel==2,"Bots",KK[S.skill]);snprintf(b,64,"%d on %d",S.per,S.per);button(20,132,280,31,sel==3,"Team size",b);snprintf(b,64,"first to %d",S.first);button(20,166,280,31,sel==4,"Length",b);button(20,200,280,31,sel==5,"START THE MATCH",0);}
      else{button(20,30,280,31,true,net_mode==NET_GUEST&&net_state==NS_LOBBY?"Leave the room":"Cancel",0);if(net_state==NS_LOBBY){snprintf(b,64,"%d on %d, first to %d",net_setup.per,net_setup.per,net_setup.first);color(255,255,255,255);text(160,96,b,0,1.05f,1);snprintf(b,64,"%s bots, friends %s",KK[net_setup.skill%3],net_setup.split?"split up":"on one team");text(160,118,b,0,1.05f,1);color(170,180,194,255);text(160,150,"The host starts the match",0,1,1);}}}break;
    case ST_SKINS:{color(250,206,90,255);text(160,1,WD[gsel].name,1,.72f,1);button(8,3,54,24,false,"< L",0);button(258,3,54,24,false,"R >",0);
      for(int i=0;i<NSKIN;i++){float x=8+(i%7)*44,y=32+(i/7)*46;bool own=owns(i);if(ksel==i)box2(x-1,y-1,42,44,250,206,90,255);else if(S.paint[gsel]==i)box2(x-1,y-1,42,44,90,200,120,255);else box2(x-1,y-1,42,44,62,64,70,255);
        if(i)texq(x+2,y+2,36,32,stex[i],own?255:60);else{color(92,96,104,255);rect(x+2,y+2,36,32);color(230,234,240,255);icon(gsel,x+5,y+12,.95f);}const uint8_t*c=KINDC[kind(i)];color(c[0],c[1],c[2],own?255:120);rect(x+2,y+35,36,4);
        if(!own){color(220,226,234,255);rect(x+14,y+17,12,9);rect(x+16,y+11,2,6);rect(x+22,y+11,2,6);rect(x+16,y+10,8,2);}if(S.paint[gsel]==i){color(40,160,84,255);disc(x+32,y+8,6);color(255,255,255,255);line2(x+29,y+8,x+31.5f,y+11,2);line2(x+31.5f,y+11,x+35.5f,y+5,2);}}
      if(noteT>0){color(255,240,200,255);text(160,176,note,0,1,1);}else{color(180,190,204,255);if(ksel<NSKIN)snprintf(b,64,"%s   (%d of %d)",SKN[ksel],nown(),NSKIN-1);else snprintf(b,64,"Win a match, get a crate   (%d of %d)",nown(),NSKIN-1);text(160,176,b,0,1,1);}
      snprintf(b,64,"%d",S.crates);button(20,206,200,30,ksel==NSKIN,"Open a crate (X)",b);button(228,206,84,30,false,"Back",0);}break;
    case ST_CRATE:if(rollT<ROLL){head("Good luck!");color(180,190,204,255);text(160,100,"Press A to skip",0,1,1);for(int i=1;i<4;i++){color(KINDC[i][0],KINDC[i][1],KINDC[i][2],255);disc(48+(i-1)*88,170,6);text(60+(i-1)*88,161,KIND[i],0,1,0);}}
      else{head(SKN[prize]);snprintf(b,64,"%d of %d skins are yours",nown(),NSKIN-1);color(255,255,255,255);text(160,50,b,0,1.05f,1);texq(124,76,72,64,stex[prize],255);snprintf(b,64,"A: put it on the %s",WD[gsel].name);button(20,150,280,34,true,b,0);button(20,190,280,34,false,"B: keep it for later",0);}break;
    case ST_OPT:{static const char*GY[3]={"off","while scoped","always"};head("Options");button(20,30,280,25,sel==0,"Look with",S.mode?"A B X Y":"C-Stick");snprintf(b,64,"%d",S.sens);button(20,58,280,25,sel==1,"Look speed",b);button(20,86,280,25,sel==2,"Tilt to aim",GY[S.gyro]);button(20,114,280,25,sel==3,"Flip up and down",S.invert?"on":"off");button(20,142,280,25,sel==4,"Aim help",S.assist?"on":"off");button(20,170,280,25,sel==5,"Menu music",S.music?"on":"off");button(20,198,280,25,sel==6,"Done",0);}break;
    case ST_HELP:{head("How to play");static const char*A[2][11]={{"Circle Pad: move       C-Stick or touch: look","R: fire    L: scope (M24)    Y: reload    X: swap gun","B: jump    ZL: crouch    D-pad down: stay low","A (hold): plant or defuse, take a gun","ZR or D-pad left/right: throwables","SELECT: shop    START: pause",0},{"Circle Pad: move       A B X Y or touch: look","R: fire    L: scope (M24)    SELECT: jump","D-pad up (hold): plant or defuse","D-pad right: swap gun    left: reload","D-pad down: crouch    START: pause","Throwables and shop: touch screen",0}};color(255,255,255,255);for(int i=0;i<6;i++)text(160,30+i*18,A[S.mode][i],0,.92f,1);color(250,206,90,255);text(160,146,"Insurgents plant one bomb on a pad and guard it.",0,.92f,1);text(160,164,"Infidels stop them, or defuse it in time.",0,.92f,1);text(160,182,"Win rounds for caps, win matches for crates.",0,.92f,1);color(170,180,194,255);text(160,212,"Press B or touch to go back",0,1,1);}break;
    case ST_PAUSE:head(net_mode?"The match goes on!":"Paused");button(20,30,280,31,sel==0,"Keep playing",0);button(20,64,280,31,sel==1,"Options",0);button(20,98,280,31,sel==2,"Leave the match",0);break;
    default:{Player*me=&G.p[0];bool shop=shopOpen&&can_buy(&G,0,W_POPPER)!=1;
      if(shop){color(250,206,90,255);snprintf(b,64,"%d caps",me->money);text(8,0,b,1,.8f,0);color(180,190,204,255);snprintf(b,64,"%ds",(int)ceilf(G.phase==PH_BUY?G.clock:G.clock-85));text(312,6,b,0,1,2);
        for(int i=0;i<12;i++){int it=i+1,c=can_buy(&G,0,it);float x=4+(i%4)*79,y=34+(i/4)*58;if(i==cursor)box2(x-2,y-2,79,58,250,206,90,255);if(c==0)box2(x,y,75,54,84,88,96,255);else if(c==2)box2(x,y,75,54,52,104,80,255);else box2(x,y,75,54,46,48,52,255);int a=c==0||c==2?255:110;color(255,255,255,a);text(x+5,y+1,it==BUY_ARMOR?"Padding":it==BUY_KIT?"Defuse kit":WD[it].name,0,.92f,0);if(it<W_COUNT)icon(it,x+8,y+23,1.3f);else if(it==BUY_ARMOR){rect(x+8,y+20,14,8);tri2(x+8,y+28,x+22,y+28,x+15,y+37);}else{for(int k=0;k<4;k++)line2(x+8+k*6,y+22+(k&1)*8,x+14+k*6,y+30-(k&1)*8,2);}color(250,206,90,a);if(c==2)snprintf(b,64,"yours");else if(c==4)snprintf(b,64,"rivals only");else snprintf(b,64,"%d",(int)item_price(it));text(x+70,y+36,b,0,.92f,2);}
        int it=cursor+1;color(200,208,218,255);text(6,214,it==BUY_ARMOR?"Soaks up part of each hit":it==BUY_KIT?"Defuses twice as fast":WD[it].what,0,1,0);button(230,210,86,26,false,"Close",0);break;}
      // map
      box2(4,4,196,152,24,25,28,255);float ox=6,oz=8,k=3;for(int r=0;r<24;r++){int c0=-1;for(int c=0;c<=32;c++){bool o=c<32&&MAPG[r][c]!='#';if(o&&c0<0)c0=c;if(!o&&c0>=0){color(74,88,106,255);rect(ox+c0*2*k,oz+r*2*k,(c-c0)*2*k,2*k);c0=-1;}}}
      color(120,104,78,255);for(int i=0;i<nboxes;i++){Box*q=&boxes[i];if(q->a[1]>=0&&q->a[1]<1.2f&&q->b[1]>.8f&&q->b[1]-q->a[1]>.5f&&q->b[0]-q->a[0]<7)rect(ox+q->a[0]*k,oz+q->a[2]*k,(q->b[0]-q->a[0])*k,(q->b[2]-q->a[2])*k);}
      for(int i=0;i<2;i++){color(236,190,70,150);rect(ox+PADS[i][0]*k,oz+PADS[i][1]*k,(PADS[i][2]-PADS[i][0])*k,(PADS[i][3]-PADS[i][1])*k);color(255,255,255,255);text(ox+(PADS[i][0]+PADS[i][2])/2*k,oz+(PADS[i][1]+PADS[i][3])/2*k-9,i?"2":"1",0,1,1);}
      for(int i=0;i<6;i++)if(G.smoke[i].on){color(220,224,230,130);disc(ox+G.smoke[i].pos.x*k,oz+G.smoke[i].pos.z*k,6);}
            for(int i=G.n-1;i>=0;i--){Player*q=&G.p[i];if(!q->alive)continue;bool fr_=q->team==me->team;if(!fr_){bool seen=false;for(int j=0;j<G.n&&!seen;j++)seen=G.p[j].team==me->team&&G.p[j].alive&&(j?G.p[j].target==i:dot(norm(sub(q->pos,me->pos)),fwd(me->yaw,0))>.75f&&los(&G,v3(me->pos.x,me->pos.y+1.4f,me->pos.z),add(q->pos,v3(0,1.2f,0)),true));if(!seen)continue;}
        float x=ox+q->pos.x*k,y=oz+q->pos.z*k;V3 f=fwd(q->yaw,0);const uint8_t*c=BANDC[q->band%NBAND];float rr=i==0?4.2f:3.6f;if(fr_){if(i==0)color(255,255,255,255);else color(12,14,18,255);disc(x,y,rr+(i?1:1.6f));line2(x,y,x+f.x*(i?9.5f:11),y+f.z*(i?9.5f:11),i?3.4f:4.2f);color(c[0],c[1],c[2],255);line2(x,y,x+f.x*8.5f,y+f.z*8.5f,1.8f);}else color(255,60,50,255);disc(x,y,fr_?rr:3);}
      // the bomb: the attackers always see it, with whoever carries it; the others only once it is planted
      if(G.planted||me->team==RUSTLER){bool lie=G.planted||G.kegDown;if(lie||(G.carrier>=0&&G.p[G.carrier].alive)){V3 q=lie?G.keg:G.p[G.carrier].pos;float x=ox+q.x*k,y=oz+q.z*k;if(lie){float w=fmodf(G.time*1.4f,1);color(255,70,50,(int)(200*(1-w)));disc(x,y,5+w*9);}else{x+=7;y-=7;}bombicon(x,y,lie?1.25f:1);}}
      for(int i=0;i<6;i++){int w=i==0?me->primary:i==1?me->pistol:i==2?W_SPANNER:W_POPPER+i-3;bool has=i==2||(i<3?w>0:me->nades[i-3]>0);float y=4+i*26;if(has&&me->cur==w)box2(204,y,112,24,232,150,56,255);else box2(204,y,112,24,has?84:44,has?87:46,has?93:50,255);if(i==0&&!w){color(110,120,134,255);text(212,y+3,"no main gun",0,.92f,0);continue;}color(255,255,255,has?255:90);text(212,y+3,WD[w].name,0,1,0);if(i<2)icon(w,280,y+7,1);else if(i>2){snprintf(b,64,"x%d",me->nades[i-3]);text(308,y+3,b,0,1,2);}}
      button(204,162,112,24,false,"Reload",0);if(can_buy(&G,0,W_POPPER)!=1)button(204,188,112,24,true,"Shop",0);else{color(120,130,144,255);text(260,192,"Drag on the map",0,.86f,1);text(260,206,"to look around",0,.86f,1);}
      for(int t=0;t<2;t++){int tm=t?!me->team:me->team;float x=4+t*100;box2(x,160,96,76,TEAMC[tm][0]/4,TEAMC[tm][1]/4,TEAMC[tm][2]/4,255);int n=0;for(int i=0;i<G.n;i++)if(G.p[i].team==tm){color(255,255,255,G.p[i].alive?255:110);text(x+(t?5:15),160+n*14.4f,G.p[i].look.name,0,.8f,0);if(!t){const uint8_t*c=BANDC[G.p[i].band%NBAND];color(c[0],c[1],c[2],G.p[i].alive?255:110);disc(x+8,168+n*14.4f,3.6f);color(255,255,255,G.p[i].alive?255:110);}snprintf(b,64,"%d/%d",G.p[i].kills,G.p[i].deaths);text(x+92,160+n*14.4f,b,0,.8f,2);n++;}}}}
  flush2();}
#ifndef __3DS__
void app_cheat(int n){if(n==-2)S.owned=0,S.crates=0;else if(n<0)S.owned=0x1ffffe,S.paint[W_STEADY]=3,S.paint[W_STORK]=1,S.paint[W_PIP]=2,S.paint[W_ZIPPER]=14;else S.crates=n;}
void app_name(const char*n){snprintf(S.me.name,12,"%s",n);S.per=5;}
void app_auto(int on){if(on&&G.p[0].alive&&G.p[0].planned>=0){Player*p=&G.p[0];static int r;if(G.round!=r){r=G.round;p->planned=0;p->pathN=0;p->primary?0:buy(p->team==RUSTLER?W_CLATTER:W_STEADY)||buy(W_ZIPPER);}int s=G.skill;G.skill=1;G.p[0].planned?0:(G.p[0].goal.x=0);game_think(&G,0,1/60.f);G.skill=s;H=p->in;if(getenv("NET_AIM")){int b=-1;float bd=99;V3 e=add(p->pos,v3(0,eye_h(p),0));for(int i=1;i<G.n;i++)if(G.p[i].alive&&G.p[i].team!=p->team){V3 h=add(G.p[i].pos,v3(0,eye_h(&G.p[i])-.15f,0));float l=len(sub(h,e));if(l<bd&&los(&G,e,h,true)){bd=l;b=i;}}if(b>=0){V3 d=sub(add(G.p[b].pos,v3(0,eye_h(&G.p[b])-.15f,0)),e);H.yaw=atan2f(-d.x,-d.z);H.pitch=atan2f(d.y,hypotf(d.x,d.z))-p->kick*.75f;H.mx=H.mz=0;H.want=-1;H.buttons=frames%14<4?IN_FIRE:0;}}autoin=true;}}
void app_home(void){st=ST_TITLE;sel=0;}
int app_crates(void){return S.crates;}

void app_faces(int k){
  if(k==7){setcam(v3(24.15f,1.3f,31.3f),0,-.1f,40*PI/180);sky();drawmap();static const Look M[5]={{1,0,0,9,0,0,"",0},{2,2,1,16,8,0,"",1,0,0,0,0,0,0,0,1},{0,0,0,15,5,1,"",0},{3,1,2,8,8,0,"",3,0,0,0,0,0,0,1},{1,2,0,7,1,0,"",2,0,0,0,0,0,0,3}};
    for(int i=0;i<5;i++){Look l=M[i];l.height=3;dband=i;dude(&l,0,v3(22.65f+i*.76f,0,28.2f),i==3?.5f:PI+.3f-i*.15f,0,0,0,0,W_CLATTER,0,0,false,0);}dband=-1;return;}
  if(k==4){setcam(v3(24.15f,1.35f,31.9f),0,-.17f,40*PI/180);sky();drawmap();static const Look M[5]={{1,0,0,9,0,0,"",0},{2,2,1,16,8,0,"",1,0,0,0,0,0,0,0,1},{0,0,0,15,5,1,"",0},{3,1,2,8,8,0,"",3,0,0,0,0,0,0,1},{1,2,0,7,1,0,"",2,0,0,0,0,0,0,3}};static const int hh[5]={0,2,3,4,6},gs[5]={2,1,3,17,14},w[5]={W_CLATTER,W_THUMPER,W_STEADY,W_BARNDOOR,W_ZIPPER};
    for(int i=0;i<5;i++){Look l=M[i];l.height=hh[i];dskin=gs[i];dude(&l,i&1,v3(22.5f+i*.82f,0,28.0f),PI+.35f,0,0,i*1.3f,0,w[i],0,0,false,0);}dskin=0;
    for(int i=0;i<NCHICK;i++){Chick*c=&G.chick[i];*c=(Chick){v3(22.85f+i*.43f,0,28.75f+(i%2)*.4f),PI+(i*2.1f),i*1.1f,i==2?1:0,i==4?1:0,0,0,0,i%4};hen(i);}return;}
  if(k==5||k==6){setcam(v3(24.2f,2.06f,27.3f),0,-.03f,38*PI/180);gfx_2d();color(30,38,52,255);rect(-4,0,408,240);flush2();static const int w[8]={W_CLATTER,W_STEADY,W_STORK,W_BARNDOOR,W_ZIPPER,W_THUMPER,W_PIP,W_SPANNER},sk[2][8]={{2,3,1,4,8,1,2,9},{11,12,13,14,15,16,17,18}};T=0;for(int i=0;i<8;i++)showgun(w[i],sk[k-5][i],104+(i%2)*192,32+(i/2)*58,w[i]==W_PIP?75:w[i]==W_STORK?180:w[i]==W_THUMPER?100:150);return;}
eye=v3(24.1f,1.42f,30.9f);setcam(eye,0,0,42*PI/180);sky();drawmap(); // {skin,eyes,mouth,top,topcol,legs,name,nose,lines,iris,glass,glasscol,mask,maskcol}
  static const Look L[4][4]={
   {{0,0,0,8,0,0,"",0,0,0,0,0,0,0,0,0,0,0},{0,0,0,8,0,0,"",0,0,0,0,0,0,0,0,2,0,0},{2,2,8,9,8,0,"",2,0,0,0,0,0,0,3,1,0,8},{3,5,10,13,8,0,"",3,0,6,0,0,0,0,6,2,0,8}},
   {{1,7,0,16,10,0,"",0,1,3,0,0,0,0,1,0,0,10},{2,2,1,16,8,0,"",1,0,0,0,0,0,0,0,0,0,8},{0,8,4,16,9,0,"",4,0,4,1,2,0,0,5,0,0,0},{3,0,2,16,11,0,"",7,0,0,0,0,0,0,2,1,0,11}},
   {{0,2,0,8,0,0,"",0,0,0,0,0,0,0,0,0,1,0},{1,0,6,9,9,0,"",1,0,0,0,0,0,0,2,1,2,0},{2,3,2,11,8,0,"",2,0,0,0,0,0,0,3,0,3,8},{3,0,0,12,8,0,"",3,0,0,0,0,0,0,0,0,4,8}},
   {{0,1,3,10,10,0,"",4,0,0,0,0,0,0,1,0,5,10},{1,0,1,9,0,0,"",0,0,0,0,0,0,0,2,1,6,0},{2,4,0,0,0,0,"",1,0,0,3,0,0,0,0,0,7,8},{1,2,9,7,1,0,"",6,0,0,0,0,0,0,6,2,8,11}}};
  for(int i=0;i<4;i++){float x=22.95f+i*.76f;Look l=L[k][i];l.height=k==0?1+i*5/3:3;dude(&l,k&1,v3(x,0,28.4f),PI+atan2f(24.1f-x,2.5f)+(k==1?1.15f:0),0,0,0,0,k==3?W_STEADY:W_PIP,0,0,false,0);}}
#endif
