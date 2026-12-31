// What the PALs say during a match, and what your own PAL says. Part of app.c. The lines are in romfs/dialogue.txt (tools/talk).
#define NSEC 260
#define NLINE 1500
static float inspT;typedef struct{char key[24];int first,n,last;}Sec;static Sec sec[NSEC];static int nsec,nline_;static const char*line_[NLINE];
static void dlg_init(void){int n;char*d=plat_load("dialogue.txt",&n),*t=malloc(n+1);memcpy(t,d,n);t[n]=0;free(d);Sec*s=0;while(t&&*t){char*e=strchr(t,'\n'),*nx=e?e+1:0;if(e)*e=0;
    if(*t=='['){char*q=strchr(t,']');if(q)*q=0;s=nsec<NSEC?&sec[nsec++]:0;if(s){snprintf(s->key,24,"%s",t+1);s->first=nline_;s->n=0;s->last=-1;}}else if(*t&&s&&nline_<NLINE){line_[nline_++]=t;s->n++;}t=nx;}}
static Sec*dlg_sec(const char*k){for(int i=0;i<nsec;i++)if(!strcmp(sec[i].key,k))return &sec[i];return 0;}
static const char*fill(const char*r){static char o[4][100];static int w;char*b=o[w=(w+1)&3];int n=0;while(*r&&n<98){const char*v=0;if(!strncmp(r,"{you}",5))v=ME->name,r+=5;else if(!strncmp(r,"{rival}",7))v="rival",r+=7;if(v)while(*v&&n<98)b[n++]=*v++;else b[n++]=*r++;}b[n]=0;return b;}
static const char*dlg(const char*k){Sec*s=dlg_sec(k);if(!s||!s->n)return "";int i=rand()%s->n;if(i==s->last)i=(i+1)%s->n;s->last=i;return fill(line_[s->first+i]);}
enum{SAY_ARRIVE,SAY_START,SAY_GOOD,SAY_BAD,SAY_WIN,SAY_LOSE};enum{SURPRISE,SILENT,OWN,FIRST};
static const char*const SKEY[NSAY]={"me.arrive","me.start","me.good","me.bad","me.win","me.lose"},*const SLBL[NSAY]={"In the shop","Match starts","I got one","I'm out","My team wins","My team loses"},*const MOOD[6]={"idle","start","good","bad","win","lose"};
static int say_opts(int k){Sec*s=dlg_sec(SKEY[k]);return FIRST+(s?s->n:0);}
static const char*me_line(int k){int v=S.say[k];if(v==SILENT)return "";if(v==OWN)return fill(S.mine[k]);if(v>=say_opts(k))v=SURPRISE;return v==SURPRISE?dlg(SKEY[k]):fill(line_[dlg_sec(SKEY[k])->first+v-FIRST]);}
static struct{int who;float t,wait;bool call;char s[100];}bub[3];static float hush_; // up to three speech bubbles: who, for how long, and how long until it shows
static void snd3(int s,V3 p,float v,float pitch);
static void wah(const char*s,int who,const V3*at){if(S.novoice||!*s)return;const Look*l=who<0?ME:&G.p[who].look;int n=strlen(s),k=who==0?0:kind_of(l);float p=who<=0?1:.84f+((who*7+l->name[0])%11)*.036f;if(k==K_CONQ)p=.76f;if(k==K_HUG)p=.72f;if(k==K_NERD)p=1.26f;int c=S_WAH1+(n<14?0:n<36?3:6)+rand()%3;if(at)snd3(c,*at,1,p);else plat_play(c,.6f,0,p);}
static bool is_talking(int who){for(int i=0;i<3;i++)if(bub[i].who==who&&bub[i].t>0&&bub[i].wait<=0)return true;return false;}
static void speak(int who,int mood,float wait){if(inspT>0||S.lines==3||(S.lines==2&&who)||who<0||who>=G.n||(who&&hush_>0)||(who&&S.lines==1&&rand()%3))return;const Look*l=&G.p[who].look;int k=kind_of(l);const char*s="";
  if(!who)s=me_line(mood);else if(G.p[who].isBot||net_mode==NET_GUEST){if(k==K_HAZ||k==K_THREE)return;char b[40];if(k<K_PHIL&&(rand()&1)){snprintf(b,40,"pal.%s",MOOD[mood]);s=dlg(b);}if(!*s){snprintf(b,40,"%s.%s",KINDN[k],MOOD[mood]);s=dlg(b);}if(!*s){snprintf(b,40,"%s.any",KINDN[k]);s=dlg(b);}}
  if(!*s)return;int j=0;for(int i=0;i<3;i++){if(bub[i].who==who&&bub[i].t>0){j=i;break;}if(bub[i].t<bub[j].t)j=i;}bub[j].who=who;bub[j].t=2.6f;bub[j].wait=wait;bub[j].call=false;snprintf(bub[j].s,100,"%s",s);if(who)hush_=5.5f;}
static void talk_step(float dt){if(inspT>0)return;hush_-=dt;for(int i=0;i<3;i++)if(bub[i].t>0){if(bub[i].wait>0){bub[i].wait-=dt;if(bub[i].wait<=0){Player*p=&G.p[bub[i].who];V3 m=add(p->pos,v3(0,1.4f,0));if(inspT<=0)wah(bub[i].s,bub[i].who,bub[i].who?&m:0);}}else bub[i].t-=dt;}}
static int anyone(int team,bool alive){int c=0,w=-1;for(int i=1;i<G.n;i++)if((team<0||G.p[i].team==team)&&G.p[i].alive>=alive&&rand()%++c==0)w=i;return w;}
static int wraptext(const char*s,float wmax,float k,char o[4][64]){int n=0,l=0;o[0][0]=0;while(*s&&n<4){char wd[40];int q=0;while(*s&&*s!=' '&&q<38)wd[q++]=*s++;wd[q]=0;while(*s==' ')s++;char t[110];snprintf(t,110,"%s%s%s",o[n],l?" ":"",wd);if(l&&(tw(t,0,k)>wmax||strlen(t)>62)){if(++n>3)return 4;snprintf(o[n],64,"%s",wd);}else snprintf(o[n],64,"%s",t);l=1;}return n+1;}
static void bubble(float x,float y,const char*s,float wmax,bool tail,const char*name,const uint8_t*c){char l[4][64];float k=.86f,w=0;int n=wraptext(s,wmax,k,l);for(int i=0;i<n;i++)w=fmaxf(w,tw(l[i],0,k));float nw=name?tw(name,0,k)+8:0;w+=14+nw;float h=n*15+5;x=clampf(x-w/2,4,396-w);y=clampf(y-h,34,186-h);color(0,0,0,70);rect(x+1,y+2,w,h);color(246,246,242,236);rect(x,y,w,h);if(tail)tri2(x+w/2-5,y+h,x+w/2+5,y+h,x+w/2,y+h+7);
  if(name){color(c[0]*2/3,c[1]*2/3,c[2]*2/3,255);text(x+7,y+1,name,0,k,0);}color(34,36,42,255);for(int i=0;i<n;i++)text(x+7+nw,y+1+i*15,l[i],0,k,0);}
static int whl;static float whT;
static void talk_hud(void){if(inspT>0||(whl>0&&whT>=.13f))return;int side=0;for(int i=0;i<3;i++)if(bub[i].t>0&&bub[i].wait<=0){int w=bub[i].who;if(w>=G.n)continue;Player*q=&G.p[w],*me=&G.p[0];V3 at=add(q->pos,v3(0,q->alive?1.78f+height_off(&q->look):.7f,0)),v=xf(&view,at);float d=-v.z,k=120/tanf(fov/2)/(d>.1f?d:.1f),x=200+v.x*k,y=120-v.y*k;bool see=w&&d>1&&d<28&&x>10&&x<390&&y>20&&y<200&&los(&G,eye,at,true);
    if(see)bubble(x,y-6,bub[i].s,170,true,0,0);else if(!w||q->team==me->team){bubble(88,150-side*34,bub[i].s,130,false,w?q->look.name:0,BANDC[q->band%NBAND]);side++;}}}
