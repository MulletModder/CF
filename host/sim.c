// bots only: checks the map and the round flow
#include "../src/game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){FILE*f=fopen("romfs/map.bin","rb");int h[3];if(!f||fread(h,4,3,f)!=3)return 1;nboxes=h[0];boxes=malloc(24*nboxes);if(fread(boxes,24,nboxes,f)!=(size_t)nboxes)return 1;fclose(f);nav_build();
 if(c>1){for(int z=0;z<48;z++){for(int x=0;x<64;x++)putchar(nav_walk(x,z)?'.':'#');putchar('\n');}}
 static Game g;int why[2][4]={0},plants=0,sites[2]={0},wk[W_COUNT]={0},heads=0,kills=0,rounds=0;double lt=0;int cl[3]={0};
 for(int m=0;m<12;m++){g.rng=m*7919+1;game_start(&g,5,0,m%3,7,0);int ph=-1;long n=0;double start=0;while(g.phase!=PH_MATCH&&n++<60*60*60){game_step(&g,0,1/60.f);
   for(int i=0;i<NCHICK;i++){Chick*c=&g.chick[i];if(c->gone<=0&&!nav_walk((int)c->pos.x,(int)c->pos.z)){printf("chicken off the map\n");return 1;}}
   for(int i=0;i<g.nev;i++){Event*e=&g.ev[i];if(e->type==EV_CLUCK)cl[e->b]++;if(e->type==EV_FEATHER)cl[2]++;if(e->type==EV_PLANT&&e->b==1){plants++;sites[g.plantSite]++;}if(e->type==EV_KILL){kills++;wk[e->w]++;heads+=g.feed[0].head;}}
   for(int i=0;i<g.n;i++)if(isnan(g.p[i].pos.x)||g.p[i].pos.y<-.1f){printf("bad pos\n");return 1;}
   if(g.phase!=ph){if(g.phase==PH_LIVE)start=g.time;if(g.phase==PH_END){why[g.winner][g.reason]++;rounds++;lt+=g.time-start;}ph=g.phase;}}
  printf("match %d skill %d: %d-%d rounds %d\n",m,m%3,g.score[0],g.score[1],g.round);}
 printf("rustlers: wiped %d keg %d | wardens: wiped %d defuse %d time %d | plants %d (%d/%d) avg round %.0fs kills %d heads %d\n",why[0][0],why[0][1],why[1][0],why[1][2],why[1][3],plants,sites[0],sites[1],lt/rounds,kills,heads);
 for(int i=0;i<W_COUNT;i++)printf("%s %d  ",WD[i].name,wk[i]);printf("\nchickens: clucks %d, scares %d, feathers %d\n",cl[0],cl[1],cl[2]);}
