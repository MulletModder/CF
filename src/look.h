// What a PAL looks like: the options, and everything that has to do with choosing them. The same PALs as in PAL Sports,
// so a PAL code from one game works in the other. No drawing here (that is paldraw.h).
#pragma once
#include <stdint.h>
#include <stdbool.h>
enum { O_TENNIS,O_BASEBALL,O_BOWLING,O_GOLF,O_BOXING,O_BASKET,O_CLUB,O_N };   // the seven sets of clothes
typedef struct { uint8_t style,c1,c2,shorts,shoes,hat; } Outfit;        // style: 0 the set's first uniform, 1 its second, 2 plain, 3.. casual ones, NPLAIN.. suits; hat: 0 off, 1 the uniform's
#define NTOP 52
#define NMOUTH 22 // 16 to 20 are lips, 21 crooked teeth
#define NEYES 9 // 4: one blind eye with a scar
#define NBEARD 10
#define NLIP 12
#define NBEAD 17 // the colors of the clothes, then all of them mixed
#define NHAIR 26
#define NHAT 41
#define NPLAIN 7
#define NSUIT 18
#define FROBE (NPLAIN+NSUIT) // fancy robe, coat suit (FROBE+1), suit and tie (FROBE+2), white shirt with a silly tie (FROBE+3): everyone has them
#define NSTYLE (FROBE+4)
#define NCLOTH 20 // 16 to 19 are army colors that only this game has
#define NM_FLAGS 11 // last byte of the name: how it blinks (0 a flat line, 1 never, 2 squeezed), 4 never moves the face, 8 always squeezed; from bit 4 the eyelids
#define LID(l) ((l)->name[NM_FLAGS]>>4&7) // 0 open, 1 light, 2 half, 3 sleepy, 4 stern, 5 sad
#define NKNIFE 9 // melee weapons, 0 is the wrench
typedef struct { uint8_t skin,eyes,iris,brow,browh,nose,nsize,ny,nx,mouth,msize,my,mx,top,topcol,beard,beardcol,lines,glass,glasscol,mask,maskcol,height,build; char name[12]; Outfit out[O_N]; uint8_t hair,haircol,beads,lipcol;
  uint8_t wear,legs,knife,kind; } Look; // wear: 0 the team's combat uniform, else out[wear-1]; legs: trousers of the combat uniform; kind: a special PAL
extern const uint8_t SKINC[10][3],HAIRC[12][3],CLOTH[NCLOTH][3],LIPC[NLIP][3],HAIRID[NHAIR],HATID[NHAT];
extern const char*const STYLEN[17+NSUIT+4]; int cell_of(int sport,int style); // which drawing of the uniform sheet, -1 plain
int hair_index(int top); int hat_index(int top); void norm_look(Look*l); int suit_hat(int style); int hat_color(int top); void suit_color(Look*l,int outfit); void default_outfits(Look*l);
typedef unsigned (*Rnd)(void*); void random_look(Look*l,Rnd r,void*u); // a whole PAL: face, hair, clothes; bots and "Surprise me" share this
bool pal_encode(const Look*l,char*out,int n); bool pal_decode(const char*s,Look*l); void clean_look(Look*l); // clean_look: something from outside may hold anything
// the special PALs of PAL Sports
enum{K_PHIL=8,K_HAZ,K_ITAL,K_HUG,K_GOLD,K_SKEL,K_ASTRO,K_HERO,K_BANANA,K_DISCO,K_KNIGHT,K_HOTDOG,K_CF,K_L2E,K_VIKING,K_COWBOY,K_PIRATE,K_WIZARD,K_NINJA,K_CHEF,K_DETECT,K_JESTER,K_SURFER,K_ANGEL,K_FARMER,K_FISHER,K_LORD,K_NERD,K_KERNEL,K_THREE,K_CONQ,K_MRX,K_GRAPE,K_DROOL,NKIND}; // 0 to 5: the tempers of ordinary PALs
extern const char*const KINDN[NKIND]; extern const int nspecial; void special_look(int i,Look*l,Rnd r,void*u); int kind_of(const Look*l); int pick_special(Rnd r,void*u);
// height only moves the head and the eyes with it, so what you see is what you can hit
#include <math.h>
static inline float height_off(const Look*l){static const float h[7]={-.24f,-.18f,-.13f,-.08f,-.03f,.02f,.07f};return h[l->height%7];}
