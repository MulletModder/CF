// Choosing what a PAL looks like: random PALs, the special ones, and PAL codes. Pure C, taken over from PAL Sports.
#include "look.h"
#include <string.h>
#include <stdio.h>
#include <stddef.h>
static Rnd R_;static void*RU;static int irnd(int n){return R_(RU)%n;}
const uint8_t SKINC[10][3]={{255,224,194},{240,190,146},{205,146,102},{164,110,78},{140,94,70},{156,206,150},{250,214,96},{176,186,236},{250,160,170},{190,194,200}};
const uint8_t HAIRC[12][3]={{58,42,36},{30,28,32},{140,86,54},{198,98,46},{226,184,104},{250,232,170},{150,152,156},{236,236,240},{200,52,60},{70,110,210},{230,110,180},{80,170,110}};
const uint8_t CLOTH[NCLOTH][3]={{228,56,60},{250,140,46},{252,206,62},{112,196,84},{34,132,88},{52,186,190},{56,138,236},{34,62,142},{128,84,200},{240,124,180},{126,78,52},{214,188,146},{246,246,248},{162,168,178},{84,90,104},{34,36,46},{112,120,78},{196,166,116},{70,96,74},{66,84,122}};
const char*const STYLEN[17+NSUIT+4]={"polo","slant","pinstripes","raglan star","lane shirt","pin shirt","argyle vest","striped polo","trunks","robe","tank no. 7","chevron","hoodie","tuxedo","hoops","dots","plain","gold tuxedo","skeleton","astronaut","superhero","banana suit","disco suit","knight","hot dog","hazard armor","military outfit","imperial bodysuit","overalls","viking","cowboy","pirate","wizard","ninja","chef","fancy robe","coat suit","suit and tie","shirt, silly tie"};
int cell_of(int sp,int st){if(st>=NPLAIN)return 17+st-NPLAIN;static const int8_t o[4]={12,13,14,15},c[4]={14,15,0,4};if(st<2)return sp*2+st;return st==2?-1:sp==O_CLUB?c[(st-3)&3]:o[(st-3)&3];}
// hair and hats are two things. Looks and codes from before that have hair in `top`: norm_look moves it over
const uint8_t HAIRID[NHAIR]={0,2,4,8,9,10,11,12,13,14,16,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54},HATID[NHAT]={0,1,3,5,6,7,15,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,40,41,42,43,44,45,46,47,48,49,50,51};
int hair_index(int top){for(int i=1;i<11;i++)if(HAIRID[i]==top)return i;return 0;}int hat_index(int top){for(int i=1;i<NHAT;i++)if(HATID[i]==top)return i;return 0;}
void norm_look(Look*l){if(l->top==39)l->top=0;int h=l->top<19?hair_index(l->top):0;if(h){if(!l->hair){l->hair=h;l->haircol=l->topcol%12;}l->top=0;}l->hair%=NHAIR;l->haircol%=12;l->beads%=NBEAD;l->lipcol%=NLIP;}
const uint8_t LIPC[NLIP][3]={{206,36,52},{232,86,120},{250,110,180},{240,112,92},{206,134,116},{160,84,74},{146,40,96},{110,28,50},{236,130,60},{120,70,190},{40,120,200},{40,34,42}};
// helmets that cover the whole head: big hair is pressed flat, long hair still hangs out below
int suit_hat(int style){int k=style-NPLAIN;if(k>=NSUIT)return 0;static const uint8_t X[6]={24,25,42,22,49,29};return k>11?X[(k-12)%6]:k<0||k==8||k==10?0:k==9?7:k==11?41:31+k;} // the hazard armor has no helmet
void default_outfits(Look*l){static const Outfit d[O_N]={{0,12,6,12,12,1},{0,12,0,12,15,1},{0,5,2,15,12,0},{0,3,12,11,12,1},{0,0,12,0,12,0},{0,6,12,6,12,1},{0,8,2,7,12,0}};memcpy(l->out,d,sizeof d);}
void suit_color(Look*l,int i){Outfit*o=&l->out[i];if(o->style==NPLAIN+8)o->c1=1;if(o->style==NPLAIN+3)l->topcol=2,l->glasscol=4;if(o->style==NPLAIN+11)l->topcol=o->c1;if(o->style==FROBE+3)o->c1=12,o->c2=0,o->shorts=6;if(o->style>NPLAIN+11&&o->style<FROBE)l->topcol=hat_color(l->top);} // the first colors of the suits that can be colored
static void random_outfits(Look*l){int a=irnd(12),b=irnd(3)?12:irnd(16);if(a==b)b=15;for(int i=0;i<O_N;i++){Outfit*o=&l->out[i];int bot[6]={12,15,7,14,11,13};*o=(Outfit){irnd(2),a,b,i==O_TENNIS||i==O_BASKET?(irnd(2)?a:12):bot[irnd(6)],irnd(3)?12:irnd(16),i==O_BASEBALL||i==O_GOLF?1:irnd(3)==0};if(i==O_BOXING){o->style=irnd(4)==0;o->hat=irnd(4)==0;}if(i==O_CLUB){o->style=irnd(5);if(o->style>=NPLAIN){l->top=suit_hat(o->style);suit_color(l,i);}else if((a+b)%7==0)o->style=FROBE;else if((a*3+b)%9==1){o->style=FROBE+1;o->c2=b==12?a==12?15:12:b;}else if((a*3+b)%9==4){o->style=FROBE+2;o->c2=12;o->shorts=b==12?0:b;}else if((a*3+b)%9==6){o->style=FROBE+3;suit_color(l,i);}}}}
int hat_color(int top){if(top>49)return top==50?8:0;static const uint8_t d[8]={15,11,0,14,2,2,1,15};if(top>41&&top<50)return d[top-42];if(top==15)return 12;if(top==34)return 2;static const uint8_t c[20]={0,15,8,8,9,13,10,0,0,2,12,0};return top>18&&top<31?c[top-19]:top==41?1:0;} // a fitting first color
static void face_(Look*l){memset(l,0,offsetof(Look,name));int r=irnd(72);l->skin=irnd(20)==0?5+irnd(5):irnd(5);l->eyes=r%6==0?"\5\7\10"[r/6%3]:"\0\1\2\3\0\6"[r/6%6];l->iris=irnd(9);l->brow=irnd(20)==0?7:irnd(7);l->browh=irnd(5);l->nose=irnd(8);l->nsize=irnd(3)?2:irnd(5);l->ny=2+irnd(3);l->nx=2;l->mouth=irnd(6)?irnd(12):16+irnd(5);l->msize=irnd(3)?2:irnd(5);l->my=2+irnd(3);l->mx=irnd(8)?2:irnd(5);l->lines=l->mouth<6&&irnd(10)<4?1+irnd(2):0;
  l->hair=irnd(14)?1+irnd(24):0;l->haircol=irnd(9)==0?irnd(12):irnd(7);l->beads=irnd(3)?irnd(NBEAD):16;l->lipcol=irnd(NLIP-3);l->top=irnd(5)==0?HATID[1+irnd(30)]:0;l->topcol=l->top>18?hat_color(l->top):irnd(16);l->beard=irnd(10)<3&&l->mouth<16?1+irnd(9):0;if(irnd(500)==0){l->eyes=4;l->mouth=21;l->lines=0;if(irnd(2))l->hair=24;}l->beardcol=l->haircol;l->glass=irnd(10)<3?1+irnd(5):0;l->glasscol=irnd(8);l->mask=irnd(20)==0?1+irnd(4):0;l->maskcol=irnd(11);l->height=1+irnd(3)+irnd(3);l->build=irnd(4)==0?irnd(3):1;{static const uint8_t E_[12]={0,0,2,0,4,0,0,3,5,0,0,2};l->name[NM_FLAGS]=l->eyes==4?0:E_[(l->nose*5+l->skin*3+l->mouth+l->height)%12]<<4;}}
void random_look(Look*l,Rnd r,void*u){R_=r;RU=u;char n[12];memcpy(n,l->name,11);face_(l);uint8_t f=l->name[NM_FLAGS];memcpy(l->name,n,11);l->name[NM_FLAGS]=f;random_outfits(l);l->wear=0;l->kind=0;l->knife=0;l->legs=irnd(4);if(l->top&&l->top<19&&l->top!=15&&irnd(3))l->topcol=16+irnd(4);if(!l->top&&irnd(3)==0){static const uint8_t H[5]={7,3,5,1,6};l->top=H[irnd(5)];l->topcol=16+irnd(4);}if(l->top>30)l->top=0;if(!l->mask&&irnd(12)==0)l->mask=1+irnd(5),l->maskcol=irnd(11);}
// ------------------------------------------------------------------ PAL codes: 5 bits a letter, no letters that look alike. The same codes as in PAL Sports
static const char AB[]="0123456789ABCDEFGHJKMNPQRSTVWXYZ",NC[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-";
static uint8_t OB[6]={5,4,4,4,4,1};static uint8_t FB[24]={4,4,4,3,3,3,3,3,3,5,3,3,3,6,4,4,4,2,3,3,3,4,3,2},FN[24]={10,NEYES,9,8,5,8,5,7,5,NMOUTH,5,7,5,NTOP,16,NBEARD,12,3,7,8,6,11,7,3},ON[6]={NSTYLE,16,16,16,16,2};
static int ARMY(int c){static const uint8_t m[4]={4,11,4,7};return c>15?m[c&3]:c;} // PAL Sports has no army colors
static uint8_t bits[64];static int bp;static void put(int v,int n){for(int i=n-1;i>=0;i--){if(v>>i&1)bits[bp>>3]|=128>>(bp&7);bp++;}}static int get(int n){int v=0;while(n--){v=v*2+(bits[bp>>3]>>(7-(bp&7))&1);bp++;}return v;}
static int check(int nb){unsigned h=7;for(int i=0;i<nb;i++)h=h*31+(bits[i>>3]>>(7-(i&7))&1)*13+1;return (h^h>>10^h>>20)&1023;}
bool pal_encode(const Look*l,char*o,int n){memset(bits,0,sizeof bits);bp=0;put(7,5);put(l->name[NM_FLAGS]&3,2);const uint8_t*f=(const uint8_t*)l;for(int i=0;i<24;i++)put((i==14?ARMY(f[i]):f[i])%FN[i],FB[i]);for(int i=0;i<10;i++){const char*q=i<(int)strlen(l->name)?strchr(NC,l->name[i]):NC;put(q?q-NC:0,6);}for(int k=0;k<O_N;k++){const uint8_t*c=(const uint8_t*)&l->out[k];for(int i=0;i<6;i++)put((i&&i<5?ARMY(c[i]):c[i])%ON[i],OB[i]);}
  put(l->hair%NHAIR,5);put(l->haircol%12,4);put(l->beads%NBEAD,5);put(l->lipcol%NLIP,4);put(LID(l)%7,3);
  int c=check(bp);put(c,10);while(bp%5)bp++;int m=bp/5;if(m+m/4+2>n)return false;bp=0;int j=0;for(int i=0;i<m;i++){if(i&&i%5==0)o[j++]='-';o[j++]=AB[get(5)];}o[j]=0;return true;}
bool pal_decode(const char*s,Look*l){memset(bits,0,sizeof bits);bp=0;for(;*s&&bp<500;s++){char c=*s;if(c>='a'&&c<='z')c-=32;if(c=='O')c='0';if(c=='I'||c=='L')c='1';const char*q=strchr(AB,c);if(c&&q)put(q-AB,5);else if(c!='-'&&c!=' ')break;}int total=bp;bp=0;Look r;memset(&r,0,sizeof r);int ver=get(5);if(ver<1||ver>7)return false;OB[0]=ver<3?3:ver<6?4:5;int fl=ver>3?get(2):ver>2?get(1):0;FB[2]=ver==1?3:4;FB[13]=ver<4?5:6;FB[9]=ver<5?4:5;uint8_t*f=(uint8_t*)&r;for(int i=0;i<24;i++)f[i]=get(FB[i])%FN[i];FB[2]=4;FB[13]=6;FB[9]=5;for(int i=0;i<10;i++)r.name[i]=NC[get(6)];r.name[10]=0;for(int i=9;i>=0&&r.name[i]==' ';i--)r.name[i]=0;for(int k=0;k<O_N;k++){uint8_t*c=(uint8_t*)&r.out[k];for(int i=0;i<6;i++)c[i]=get(OB[i])%ON[i];}OB[0]=5;r.name[NM_FLAGS]=fl;
  if(ver>3){r.hair=get(ver>4?5:4)%NHAIR;r.haircol=get(4)%12;}if(ver>4){r.beads=get(5)%NBEAD;r.lipcol=get(4)%NLIP;}if(ver>6)r.name[NM_FLAGS]|=(get(3)%7)<<4;int at=bp,c=get(10);if(bp>total||c!=check(at))return false;if(ver<4){static const uint8_t TO[12]={15,15,10,1,11,2,13,12,0,6,9,4};if(!hair_index(r.top)&&r.top<19)r.topcol=TO[r.topcol%12];}if(ver<7&&r.eyes==4)r.eyes=0;norm_look(&r);if(!r.name[0])strcpy(r.name,"Pal");*l=r;return true;}
// ------------------------------------------------------------------ the special PALs
const char*const KINDN[NKIND]={"cheerful","grumpy","shy","braggy","dreamy","brainy","","","philtrumite","silent","italian","headhugger","tycoon","skeleton","astronaut","hero","banana","disco","knight","hotdog","counterforce","left2extract","viking","cowboy","pirate","wizard","ninja","chef","detective","jester","surfer","angel","farmer","fisher","lord","nerd","kernel","threeman","conqueror","mrx","grape","drool"};
#define SU(k) (NPLAIN+(k))
typedef struct{const char*n;uint8_t kind,skill,style,c1,c2,c3,sh,top,tc,skin,eyes,iris,brow,mouth,beard,hair,hc,glass,gc,mask,mc,height,build;}Row_;
static const Row_ TB[]={
 // name        kind        lv style   c1 c2 c3 sh  top tc skin ey ir br mo be ha hc gl gc ma mc he bu gear
 {"Philtrex", K_PHIL,     2,SU(10), 12,13,12,12,  0, 0, 1, 1, 0, 3, 6, 9, 3, 1, 0, 0, 0, 0, 5, 1},
 {"Bristlor", K_PHIL,     2,SU(10), 12,13,12,12,  0, 0, 3, 3, 0, 6, 8, 9,11, 1, 0, 0, 0, 0, 6, 2},
 {"Stachion", K_PHIL,     2,SU(10), 12,13,12,12,  0, 0, 0, 2, 0, 3, 8, 9, 7, 3, 0, 0, 0, 0, 4, 1},
 {"Lord Lip", K_PHIL,     2,SU(10), 12,13,12,12,  0, 0, 2, 0, 0, 6, 6, 9, 2, 6, 0, 0, 0, 0, 5, 1},
 {"Silent Sam",K_HAZ,     1,SU(8),   1,15,12,15,  0, 0, 0, 1, 0, 3, 6, 1, 3, 1, 0, 0, 0, 0, 4, 1},
 {"Hush",     K_HAZ,      1,SU(8),   6,15,12,15,  0, 0, 3, 2, 0, 3, 8, 0,17, 1, 3, 0, 0, 0, 3, 0},
 {"Gino",     K_ITAL,     1,SU(11), 12, 5,12,10, 41, 5, 1, 0, 0, 2, 0, 2, 3, 1, 0, 0, 0, 0, 2, 2},
 {"Peppe",    K_ITAL,     0,SU(11),  2, 8,12,10, 41, 8, 1, 2, 0, 1, 1, 7,12, 1, 0, 0, 0, 0, 5, 0},
 {"Carlo",    K_ITAL,     2,SU(11),  6, 1,12,10, 41, 1, 2, 3, 0, 2, 5, 9, 1, 1, 0, 0, 0, 0, 1, 2},
 {"Mrrgh",    K_HUG,      0,4,       3,10,14,15, 40, 0, 2, 0, 0, 0, 6, 0, 3, 1, 0, 0, 0, 0, 3, 1},
 {"Unngh",    K_HUG,      1,6,      14, 0,15,15, 40, 0, 0, 0, 0, 0, 3, 1, 9, 2, 0, 0, 0, 0, 4, 2},
 {"Goldie",   K_GOLD,     1,SU(0),   2,15,15,15, 31, 0, 3, 6, 0, 1, 4, 0, 5, 1, 4, 2, 0, 0, 3, 1},
 {"Rattles",  K_SKEL,     1,SU(1),  12,15,15,15, 32, 0, 9, 1, 0, 7, 5, 0, 0, 0, 0, 0, 0, 0, 4, 0},
 {"Cosmo",    K_ASTRO,    1,SU(2),  12, 6,12,12, 33, 0, 1, 2, 0, 1, 1, 0, 4, 3, 0, 0, 0, 0, 3, 1},
 {"Captain OK",K_HERO,    1,SU(3),   6, 0, 0, 0, 34, 2, 1, 0, 0, 2, 5, 0, 7, 1, 0, 4, 0, 0, 6, 2},
 {"Peel",     K_BANANA,   0,SU(4),   2,10, 2,10, 35, 0, 0, 6, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 5, 0},
 {"Boogie",   K_DISCO,    1,SU(5),  12, 2,12,12, 36, 0, 3, 6, 0, 1, 5, 3, 13,1, 3, 2, 0, 0, 4, 1},
 {"Sir Clank",K_KNIGHT,   1,SU(6),  13,14,13,14, 37, 0, 0, 1, 0, 2, 6, 6, 3, 3, 0, 0, 0, 0, 5, 2},
 {"Frank",    K_HOTDOG,   0,SU(7),   1, 0, 1,10, 38, 0, 1, 3, 0, 5, 1, 0, 0, 0, 0, 0, 0, 0, 1, 2},
 {"Sgt Flash",K_CF,       2,SU(9),  11,10,11,10,  7, 0, 1, 1, 0, 3, 6, 1, 3, 1, 0, 0, 5, 1, 4, 1},
 {"Cpl Smoke",K_CF,       1,SU(9),  11,10,11,10,  7, 0, 3, 3, 0, 6, 8, 0, 9, 1, 0, 0, 3, 8, 3, 0},
 {"Riley",    K_L2E,      1,SU(9),  11,10,11,10,  3, 4, 0, 2, 0, 5, 9, 0,16, 2, 0, 0, 0, 0, 2, 0},
 {"Doc Moss", K_L2E,      2,SU(9),  11,10,11,10, 17, 4, 2, 1, 0, 3, 7, 6, 1, 6, 1, 0, 0, 0, 4, 2},
 {"Ulf",      K_VIKING,   1,SU(12), 10,11,10,10, 24,13, 0, 1, 0, 2, 5, 8,17, 3, 0, 0, 0, 0, 6, 2},
 {"Sigrid",   K_VIKING,   2,SU(12), 10,11,10,10, 24,13, 0, 3, 0, 3, 4, 0,21, 4, 0, 0, 0, 0, 4, 1},
 {"Bjorn",    K_VIKING,   0,SU(12), 10,11,10,10, 24,13, 1, 0, 0, 1, 1, 8,22, 8, 0, 0, 0, 0, 5, 2},
 {"Dusty",    K_COWBOY,   1,SU(13), 11, 0, 7,10, 25,11, 2, 1, 0, 2, 4, 3, 3, 1, 0, 0, 0, 0, 5, 0},
 {"Clay",     K_COWBOY,   2,SU(13), 11, 0, 7,10, 25,15, 1, 2, 0, 3, 6, 1,12, 2, 0, 0, 0, 0, 4, 1},
 {"June",     K_COWBOY,   0,SU(13), 11, 0, 7,10, 25, 9, 3, 0, 0, 1, 1, 0,22, 1, 0, 0, 0, 0, 2, 1},
 {"Red Bess", K_PIRATE,   1,SU(14), 12, 0,15,15, 42,15, 0, 3, 0, 1, 5, 0,18, 8, 0, 0, 0, 0, 4, 1},
 {"Salty",    K_PIRATE,   2,SU(14), 12, 0,15,15, 42, 0, 2, 2, 0, 2, 8, 6,12, 6, 0, 0, 0, 0, 3, 2},
 {"Merlo",    K_WIZARD,   2,SU(15),  8, 2, 8, 8, 22, 8, 0, 0, 0, 1, 0, 8,17, 7, 1, 2, 0, 0, 5, 0},
 {"Kage",     K_NINJA,    2,SU(16), 15, 0,15,15, 49,15, 1, 3, 0, 3, 6, 0, 0, 1, 0, 0, 0, 0, 3, 0},
 {"Basil",    K_CHEF,     1,SU(17), 12, 0,14,15, 29,12, 1, 2, 0, 1, 3, 2, 3, 1, 0, 0, 0, 0, 2, 2},
 {"Inspector",K_DETECT,   2,6,      11,10,10,10, 43,11, 0, 1, 0, 1, 4, 9, 4, 2, 1, 2, 0, 0, 4, 1},
 {"Jingles",  K_JESTER,   1,3,       8, 2, 8, 0, 44, 0, 6, 6, 0, 1, 5, 0, 0, 0, 0, 0, 0, 0, 1, 1},
 {"Finn",     K_SURFER,   0,1,       5,12, 6, 2, 45,14, 2, 0, 0, 0, 1, 1,18, 4, 0, 0, 0, 0, 4, 1},
 {"Celeste",  K_ANGEL,    1,0,      12, 2,12,12, 46, 0, 3, 6, 0, 1, 0, 0,17, 4, 0, 0, 0, 0, 3, 0},
 {"Maizie",   K_FARMER,   1,0,       0,12,10,10, 47, 2, 0, 2, 0, 0, 1, 0,22, 3, 0, 0, 0, 0, 2, 1},
 {"Gil",      K_FISHER,   0,5,       2, 7,14,15, 48, 6, 1, 0, 0, 0, 7, 8, 3, 6, 0, 0, 0, 0, 3, 2},
 {"Lord Monty",K_LORD,    2,FROBE,     8, 2,14,15, 20,15, 0, 7, 3, 2, 4, 2, 9, 5, 6, 2, 0, 0, 5, 1},
 {"Lady Plume",K_LORD,    1,FROBE,     9,12,14,15, 21, 0, 1, 7, 6, 4,16, 0,21, 6, 6, 2, 0, 0, 3, 0},
 {"Threeman", K_THREE,    2,SU(8),   1,15,12,15,  0, 0, 1, 5, 2, 2, 6, 4, 3, 2, 2, 0, 0, 0, 4, 1},
 {"The Kernel",K_KERNEL,  2,1,      12, 0, 0,12, 15,12, 1, 0, 0, 1, 3, 3,12, 7, 0, 0, 0, 0, 5, 1},
 {"Conqueror",K_CONQ,     2,SU(10), 12,13,12,12,  0, 0, 1, 4, 2, 3,21, 9, 24, 7, 0, 0, 0, 0, 6, 2},
 {"Handlebara",K_PHIL,     2,SU(10), 12,13,12,12,  0, 0, 1, 3, 3, 6, 8, 9,18, 3, 0, 0, 0, 0, 5, 1},
 {"Whiskar",   K_PHIL,     2,SU(10), 12,13,12,12,  0, 0, 3, 0, 0, 3, 6, 9,12, 1, 0, 0, 0, 0, 6, 2},
 {"Fuzzara",   K_PHIL,     2,SU(10), 12,13,12,12,  0, 0, 2, 2, 4, 3, 8, 9,20, 2, 0, 0, 0, 0, 3, 0},
 {"Tashmir",   K_PHIL,     2,SU(10), 12,13,12,12,  0, 0, 4, 1, 0, 6, 6, 9, 2, 1, 0, 0, 0, 0, 4, 1},
 {"Upperlip",  K_PHIL,     2,SU(10), 12,13,12,12,  0, 0, 0, 6, 5, 3, 6, 9, 7, 6, 0, 0, 0, 0, 5, 2},
 {"Milton",   K_NERD,     1,FROBE+3,  12, 0, 6,15,  0, 0, 0, 0, 0, 1, 1, 0, 4, 3, 2, 0, 0, 0, 2, 0},
 {"Dextra",   K_NERD,     2,FROBE+3,  12, 0, 6,15,  0, 0, 2, 2, 0, 0, 1, 0,20, 1, 1, 0, 0, 0, 3, 0},
 {"Poindex",  K_NERD,     0,FROBE+3,  12, 0, 6,10,  0, 0, 1, 6, 0, 4, 7, 0, 3, 1, 1, 1, 0, 0, 5, 0},
 {"Prof Quark",K_NERD,    2,FROBE+3,  12, 0, 6,15,  0, 0, 3, 1, 0, 2, 0, 1, 1, 6, 2, 5, 0, 0, 4, 2},
 {"Mr X",     K_MRX,      2,FROBE+2,   7,12,15,15,  0, 0, 0, 5, 4, 3, 6, 0,25, 1, 0, 0, 0, 0, 5, 0},
 {"Dr. Keliver",K_NERD,   2,FROBE+3,  12, 0, 6,15,  0, 0, 1, 3, 0, 5, 1, 0, 0, 6, 2, 0, 0, 0, 3, 1}, // bald, glasses, and very proud of his tie
 {"Vina",     K_GRAPE,    2,1,       8,12,12,12, 18, 8, 0, 0, 0, 0,18, 0,20, 2, 4, 0, 0, 0, 3, 1}, // the face of Grape Escape soda: purple visor, round shades
 {"Blaze",    K_DROOL,    2,1,       0, 2, 0,15, 17, 0, 0, 0, 3, 2,30, 8, 5, 3, 0, 0, 0, 0, 4, 2}, // the face of Dragon Drool hot sauce: ginger spikes, a big beard, red headband
};
const int nspecial=sizeof TB/sizeof*TB;
void special_look(int i,Look*l,Rnd r_,void*u){const Row_*r=&TB[i];random_look(l,r_,u);
  l->skin=r->skin;l->eyes=r->eyes;l->iris=r->iris;l->brow=r->brow;l->browh=0;l->lines=0;l->mouth=r->mouth;l->msize=2;l->my=3;l->mx=2;l->nsize=2;l->ny=3;l->nx=2;l->beard=r->beard;l->beardcol=r->hc;l->hair=r->hair;l->haircol=r->hc;l->beads=r->hc==4?0:16;l->top=r->top;l->topcol=r->tc;l->glass=r->glass;l->glasscol=r->gc;l->mask=r->mask;l->maskcol=r->mc;l->height=r->height;l->build=r->build;
  bool suit=(r->style>=NPLAIN&&r->style!=FROBE)||r->kind==K_KERNEL;for(int k=0;k<O_N;k++){if(suit)l->out[k]=(Outfit){r->style,r->c1,r->c2,r->c3,r->sh,0};else l->out[k]=(Outfit){k==O_CLUB?r->style:l->out[k].style%2,r->c1,r->c2,k==O_TENNIS||k==O_BASKET||k==O_BOXING?r->c2:r->c3,r->sh,0};}
  if(r->kind==K_KERNEL){for(int k=0;k<O_CLUB;k++)l->out[k].style=4;l->nose=1;l->browh=4;}
  if(r->kind==K_THREE){l->glasscol=0;l->browh=1;l->nose=3;l->my=2;l->lines=2;}
  if(r->kind==K_DROOL){for(int k=0;k<O_N;k++)l->out[k].style=0;l->nose=2;l->mouth=1;l->msize=3;l->my=4;}
  if(r->kind==K_GRAPE){for(int k=0;k<O_N;k++)l->out[k].style=0;l->beads=8;l->glasscol=0;l->nose=3;l->msize=1;l->lipcol=0;}
  if(r->kind==K_MRX){l->lines=2;l->nose=3;l->browh=2;}
  snprintf(l->name,11,"%s",r->n);l->name[NM_FLAGS]=r->kind==K_PHIL||r->kind==K_HAZ||r->kind==K_THREE||r->kind==K_MRX||r->kind==K_CONQ?4:r->kind==K_KERNEL?8:0;l->kind=r->kind;l->wear=r->kind==K_CF||r->kind==K_L2E?0:1+O_CLUB;}
// one of the special PALs: the Kernel, Threeman, the Conqueror and the other famous ones are rarer than the rest
int pick_special(Rnd r,void*u){for(int k=0;;k++){int i=r(u)%nspecial,d=TB[i].kind;if(k>40||!(d==K_KERNEL||d==K_THREE||d==K_CONQ||d==K_MRX||d==K_GRAPE||d==K_DROOL)||r(u)%5==0)return i;}}
int kind_of(const Look*l){if(l->kind)return l->kind<NKIND?l->kind:0;if(l->top==40)return K_HUG;int s=l->wear?l->out[(l->wear-1)%O_N].style-NPLAIN:-1;if(s==NSUIT+3)return K_NERD;static const uint8_t K[NSUIT]={K_GOLD,K_SKEL,K_ASTRO,K_HERO,K_BANANA,K_DISCO,K_KNIGHT,K_HOTDOG,K_HAZ,0,K_PHIL,K_ITAL,K_VIKING,K_COWBOY,K_PIRATE,K_WIZARD,K_NINJA,K_CHEF};
  if(s==9)return K_CF;if(s>=0&&s<NSUIT)return K[s];switch(l->top){case 42:return K_PIRATE;case 43:return K_DETECT;case 44:return K_JESTER;case 45:return K_SURFER;case 46:return K_ANGEL;case 47:return K_FARMER;case 48:return K_FISHER;case 24:return K_VIKING;case 25:return K_COWBOY;}return ((uint8_t)l->name[0]+l->skin+l->nose)%6;}
void clean_look(Look*l){static const uint8_t N[24]={10,NEYES,9,8,5,8,5,7,5,NMOUTH,5,7,5,NTOP,NCLOTH,NBEARD,12,3,7,8,6,11,7,3};uint8_t*f=(uint8_t*)l;for(int i=0;i<24;i++)f[i]%=N[i];if((l->name[NM_FLAGS]&15)>8||(uint8_t)l->name[NM_FLAGS]>>4>6)l->name[NM_FLAGS]=0;l->name[10]=0;for(char*c=l->name;*c;c++)if(*c<32||*c>126)*c='?';if(!l->name[0])strcpy(l->name,"Friend");
  for(int i=0;i<O_N;i++){Outfit*o=&l->out[i];o->style%=NSTYLE;o->c1%=NCLOTH;o->c2%=NCLOTH;o->shorts%=NCLOTH;o->shoes%=NCLOTH;o->hat&=1;}l->lipcol%=NLIP;l->beads%=NBEAD;l->wear%=O_N+1;l->legs&=3;l->knife%=NKNIFE;l->kind=0;norm_look(l);}
