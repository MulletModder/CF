#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include "look.h"
typedef struct { float x,y,z; } V3;
static inline V3 v3(float x,float y,float z){V3 r={x,y,z};return r;}
static inline V3 add(V3 a,V3 b){return v3(a.x+b.x,a.y+b.y,a.z+b.z);}
static inline V3 sub(V3 a,V3 b){return v3(a.x-b.x,a.y-b.y,a.z-b.z);}
static inline V3 mul(V3 a,float k){return v3(a.x*k,a.y*k,a.z*k);}
static inline float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline float len(V3 a){return sqrtf(dot(a,a));}
static inline V3 norm(V3 a){float l=len(a);return l>1e-6f?mul(a,1/l):v3(0,0,-1);}
static inline float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}
#define PI 3.14159265f
enum { RUSTLER, WARDEN };                       // attackers carry the Fizzkeg, wardens guard the pads
enum { W_SPANNER,W_PIP,W_THUMPER,W_ZIPPER,W_BARNDOOR,W_CLATTER,W_STEADY,W_STORK,W_POPPER,W_FOGGER,W_GLINT,W_COUNT };
enum { BUY_ARMOR=W_COUNT, BUY_KIT, BUY_COUNT };
typedef struct { const char *name,*what; int price,reward,dmg,mag,reserve,pellets,automatic,team; float delay,reload,spread,kick,pierce,speed,falloff; } WeaponDef;
extern const WeaponDef WD[W_COUNT];
enum { IN_FIRE=1, IN_AIM=2, IN_JUMP=4, IN_USE=8, IN_RELOAD=16, IN_CROUCH=32, IN_WALK=64 };
typedef struct { float mx,mz,yaw,pitch; int buttons, want; } Input;   // want: weapon to switch to, or -1
typedef struct {
  V3 pos,vel; float yaw,pitch,hp,armor; bool alive,ground,kit,isBot,remote; int team,slot;
  int cur,primary,pistol,ammo[W_COUNT],res[W_COUNT],nades[3]; bool scoped;
  float nextFire,reload,swap,kick,crouch,blind,step,walk,flash,hurt,deadT,useT; int prevButtons; V3 hurtDir;
  int money,kills,deaths,roundKills; Look look; Input in; uint8_t paint[W_POPPER],skin[W_POPPER];   // paint: the owner's choice for each gun, skin: what is on the gun now
  // bot brain
  int path[160],pathN,pathI; float think,repath,react,seenT,hold,burst,strafeT; int strafe,target,goalKind,job; V3 goal,lastSeen,aimErr,hear; float hearT,stuck; V3 stuckPos; int planned; float coverT,coverCd,aidT; uint8_t band;
  float callT,ordT; int ord,ordBy; V3 ordP;   // ord: what a team mate called for, until ordT
} Player;
#define NBAND 5   // every player on a team wears a bandana in one of these colors
typedef struct { V3 pos,vel; int type,owner; float fuse; bool on; } Nade;
typedef struct { V3 pos; float t; bool on; } Smoke;
typedef struct { V3 pos; int w,ammo,res,skin; bool on; } Drop;
#define NCHICK 7
typedef struct { V3 pos; float yaw,walk,wait,panic,gone; int cell,to,col; V3 hit; float yawto; } Chick;   // gone > 0: a cloud of feathers, back later
enum { EV_SHOT,EV_HIT,EV_KILL,EV_BOOM,EV_POP,EV_SMOKE,EV_FLASH,EV_STEP,EV_RELOAD,EV_PLANT,EV_DEFUSE,EV_BEEP,EV_ROUND,EV_WIN,EV_LOSE,EV_EMPTY,EV_SWAP,EV_BUY,EV_IMPACT,EV_BOUNCE,EV_KEG,EV_CLUCK,EV_FEATHER,EV_CALL };
// short calls to the team, clockwise from the top; CALL_OK is what a bot answers
enum { CALL_GO,CALL_ENEMY,CALL_PAD2,CALL_HELP,CALL_HOLD,CALL_NICE,CALL_PAD1,CALL_FOLLOW,NCALL,CALL_OK=NCALL };
#define BUY_CALL 100   // online a call travels as a purchase from here on
typedef struct { int type,a,b,w; V3 p,q; int x; } Event;   // x: a kill was a head shot
enum { PH_BUY,PH_LIVE,PH_PLANTED,PH_END,PH_MATCH };
#define MAXP 10
#define MAXEV 96
typedef struct { int who,victim,w,head; float t; } Feed;
typedef struct {
  Player p[MAXP]; int n,human,phase,round,score[2],loss[2],winner,reason,firstTo,skill; float time,clock,beep;
  int carrier; bool kegDown,planted,defused; V3 keg; float kegT; int plantSite,plan; float planT; int tac,go,called,ask[MAXP]; float goT;   // tac: how the rustlers play this round, go: they are on their way in (or the wardens are retaking)
 
  Nade nade[16]; Smoke smoke[6]; Drop drop[16]; Event ev[MAXEV]; int nev; Feed feed[5]; uint32_t rng; int swapped,matchWinner,alert; float alertT; Chick chick[NCHICK]; uint32_t crng; bool client;   // client: a copy of a match that another console runs
} Game;
typedef struct { float a[3],b[3]; } Box;
extern Box *boxes; extern int nboxes;
void map_use(int map,Box*b,int n); // after loading a map: sorts its boxes and works out where one can walk
extern int game_map; int map_w(void); int map_h(void); const float*map_pad(int i); bool map_open(int c,int r); bool map_ship(int c,int r); bool under_roof(V3 p);
void nav_build(void);
void game_start(Game*g,int perTeam,int humanTeam,int skill,int firstTo,const Look*me);
void game_step(Game*g,const Input*human,float dt);
// online: one player moved by a command, and the hook that runs the commands of remote players inside a step
void game_act(Game*g,int i,const Input*in,float dt,bool quiet);
void game_think(Game*g,int i,float dt);
extern void (*game_remote)(Game*g,float dt);
bool game_buy(Game*g,int who,int item);
void game_call(Game*g,int who,int call);
int  can_buy(Game*g,int who,int item);          // 0 yes, 1 not now, 2 owned, 3 too dear, 4 other team
float eye_h(const Player*p);
V3 fwd(float yaw,float pitch);
float ray_world(V3 o,V3 d,float max,V3*n);
bool los(Game*g,V3 a,V3 b,bool smokeToo);
int  in_pad(V3 p);
int  alive_n(Game*g,int team);
bool have(const Player*p,int w);
int next_weapon(const Player*p,int dir);
extern const char *BOTN[16]; const char*pname(Game*g,int i);
float item_price(int item);
float player_speed(const Player*p);
bool nav_walk(int c,int r);
// gun skins: 0 is the plain gun, 1-3 the rare ones, then camos, then wraps
#define NSKIN 21
#define NSKALL 28    // the last seven only fit knives (and the wrench)
#define SKIN_OK(slot,s) ((s)<((slot)?NSKIN:NSKALL)?(s):0)
#define SK_CAMO 4
#define SK_WRAP 11
