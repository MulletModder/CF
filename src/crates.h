// Gun skins, knives, hats and suits, and the crates they come from. Part of app.c.
// Crates only come from winning matches: a skin crate every time, a hat crate every 5th win, a suit crate every 10th. Nothing ever comes twice.
static void tone(void);static bool hit(const Pad*p,float x,float y,float w,float h);static int step(int v,int d,int n);static void button(float x,float y,float w,float h,bool on,const char*s,const char*r);static void title_(const char*s);static void texq(float x,float y,float w,float h,int t,int a);static void icon(int w,float x,float y,float s);
static const char*SKN[NSKALL]={"Plain","Gold","Cheetah","Tiger","Woodland","Desert","Snow","City","Pixel","Midnight","Autumn","Duct tape","Cardboard","Bubble wrap","Picnic","Grandma's couch","Polka dots","Caution tape","Rust bucket","Homework","Old sock","Damascus","Sunset","Northern lights","Ruby","Galaxy","Frost","Icebreaker"};
enum{C_SKIN,C_HAT,C_SUIT};static const char*const CRN[3]={"Skin crate","Hat crate","Suit crate"},*const KIND[8]={"","RARE","CAMO","WRAP","KNIFE","HAT","SUIT","KNIFE SKIN"};static const uint8_t KINDC[8][3]={{120,132,148},{255,204,64},{120,200,96},{170,178,190},{240,84,72},{92,150,240},{186,112,236},{255,132,190}};
#define KNIFE 100 // a prize in a skin crate from here on is a knife
static bool owns(int k){return !k||(k>=KNIFE?S.knives>>(k-KNIFE)&1:S.owned>>k&1);}
static bool hat_free(int top){if(top<19)return true;for(int i=NPLAIN;i<NPLAIN+NSUIT;i++)if(suit_hat(i)==top)return false;return false;} // the everyday hats are free, the rest comes from crates
static int suit_of_hat(int top){if(top<19)return -1;for(int i=0;i<NSUIT;i++)if(suit_hat(NPLAIN+i)==top)return i;return -1;}
static bool hat_locked(int top){if(hat_free(top))return false;int s=suit_of_hat(top);if(s>=0&&(S.suits>>s&1))return false;return !(S.hats>>hat_index(top)&1);}
static bool style_locked(int st){return st>=NPLAIN&&st<FROBE&&!(S.suits>>(st-NPLAIN)&1);}
static const char*suit_name(int s){int c=cell_of(O_CLUB,NPLAIN+s);return c<0?"Suit":STYLEN[c];}
static const char*hat_name(int top);
// what a crate of type t can hold: the i-th thing, or -1
static int pool(int t,int i){if(t==C_SKIN)return i<NSKALL-1?i+1:i<NSKALL-1+NKNIFE-1?KNIFE+1+i-(NSKALL-1):-1;if(t==C_SUIT)return i<NSUIT?i:-1;for(int k=1;k<NHAT;k++)if(HATID[k]>18&&suit_of_hat(HATID[k])<0&&i--==0)return HATID[k];return -1;}
static bool have_(int t,int p){return t==C_SKIN?owns(p):t==C_SUIT?S.suits>>p&1:S.hats>>hat_index(p)&1;}
static int total(int t){int n=0;while(pool(t,n)>=0)n++;return n;}static int got_(int t){int n=0;for(int i=0;pool(t,i)>=0;i++)n+=have_(t,pool(t,i));return n;}
static int nknife(void){int n=0;for(int i=1;i<NKNIFE;i++)n+=S.knives>>i&1;return n;}
static void earn(void){S.wins++;static const int every[3]={1,5,10};for(int t=0;t<3;t++){won[t]=S.wins%every[t]==0&&got_(t)+S.crates[t]<total(t);S.crates[t]+=won[t];}}
static int kindof(int t,int p){return t==C_HAT?5:t==C_SUIT?6:p>=KNIFE?4:p>=NSKIN?7:!p?0:p<SK_CAMO?1:p<SK_WRAP?2:3;}
static const char*pname_(int t,int p){static char b[40];snprintf(b,40,"%s",t==C_HAT?hat_name(p):t==C_SUIT?suit_name(p):p>=KNIFE?KNAME[p-KNIFE]:SKN[p]);if(*b>='a'&&*b<='z')*b-=32;return b;}
#define KOPEN 99
static int gsel=W_CLATTER,ksel,strip[42],prize,ctype,cback;static float rollT,rollD;static char note[80];static float noteT;
#define ROLL 4.8f
static int rollkind(int t){if(t){int n=total(t);return pool(t,rand()%n);}int r=rand()%100;return r<6?KNIFE+1+rand()%(NKNIFE-1):r<14?NSKIN+rand()%(NSKALL-NSKIN):r<22?1+rand()%3:r<52?SK_CAMO+rand()%(SK_WRAP-SK_CAMO):SK_WRAP+rand()%(NSKIN-SK_WRAP);}
static int gcells(void){return gsel?NSKIN:NSKALL;}
static float rollpos(void){float k=1-clampf(rollT/ROLL,0,1);return 3+rollD*(1-k*k*k);}
static void opencrate(int t){int got=got_(t),all=total(t);if(S.crates[t]<=0||got>=all){static const char*const E[3]={"Win a match to earn a skin crate","Every 5th win brings a hat crate","Every 10th win brings a suit crate"};plat_play(S_EMPTY,.5f,0,1);snprintf(note,80,"%s",got>=all?"Everything in here is yours!":E[t]);noteT=2.5f;return;}
  srand((unsigned)(frames*2654435761u)^(unsigned)(T*4096));bool must=t==C_SKIN&&nknife()<NKNIFE-1&&S.dry>=9; // ten skin crates in a row never go by without a knife
  do prize=must?KNIFE+1+rand()%(NKNIFE-1):rollkind(t);while(have_(t,prize)||(t==C_SKIN&&prize>=NSKIN&&prize<KNIFE&&!nknife()));S.crates[t]--;if(t==C_SUIT)S.suits|=1u<<prize;else if(t==C_HAT)S.hats|=1ull<<hat_index(prize);else if(prize>=KNIFE)S.knives|=1u<<(prize-KNIFE),S.dry=0;else S.owned|=1u<<prize,S.dry++;save();
  ctype=t;cback=st;for(int i=0;i<42;i++)strip[i]=rollkind(t);strip[36]=prize;rollD=33+(rand()%70-35)*.01f;rollT=0;st=ST_CRATE;}
static void useprize(void){if(ctype==C_SUIT){Outfit*o=&ME->out[O_CLUB];o->style=NPLAIN+prize;suit_color(ME,O_CLUB);int h=suit_hat(o->style);if(h)ME->top=h;ME->wear=1+O_CLUB;}else if(ctype==C_HAT){ME->top=prize;ME->topcol=hat_color(prize);if(ME->mask>2)ME->mask=0;}else if(prize>=KNIFE){ME->knife=prize-KNIFE;}else if(prize>=NSKIN){S.paint[0]=prize;for(int i=1;i<NKNIFE&&!ME->knife;i++)if(owns(KNIFE+i))ME->knife=i;}else S.paint[gsel]=prize;save();}
static void skins(const Pad*p,float dt){uint32_t d=p->down;noteT-=dt;
  if(st==ST_CRATE){int a=(int)(rollpos()+.5f);bool was=rollT>=ROLL;rollT+=dt;if((d&(K_A|K_B|K_START)||p->touchDown)&&!was&&rollT>.4f)rollT=ROLL;if(!was&&(int)(rollpos()+.5f)!=a)plat_play(S_TICK,.5f,0,1);if(!was&&rollT>=ROLL)plat_play(S_REVEAL,.8f,0,1);
    if(was&&rollT>ROLL+.3f){bool y=(d&K_A)||hit(p,20,150,280,34),n=(d&K_B)||hit(p,20,190,280,34);if(y)useprize();if(y||n){if(ctype==C_SKIN&&prize<KNIFE){if(prize>=NSKIN)gsel=0;ksel=prize;}st=cback;tone();}}return;}
  if(st==ST_BOXES){int o=sel;bool ok=d&(K_A|K_START);if(d&K_DOWN)sel=step(sel,1,4);if(d&K_UP)sel=step(sel,-1,4);for(int i=0;i<3;i++)if(hit(p,12,30+i*52,296,48))sel=i,ok=true;if(hit(p,20,206,280,30))sel=3,ok=true;if(o!=sel)tone();if((d&K_B)||(ok&&sel==3)){st=ST_TITLE;sel=4;tone();}else if(ok)opencrate(sel);return;}
  if((d&K_R)||hit(p,250,0,70,28)){gsel=step(gsel,1,W_POPPER);ksel=S.paint[gsel];tone();}if((d&K_L)||hit(p,0,0,70,28)){gsel=step(gsel,-1,W_POPPER);ksel=S.paint[gsel];tone();}
  if(gsel==0&&((d&K_Y)||hit(p,70,0,180,28))){noteT=0;do ME->knife=step(ME->knife,1,NKNIFE);while(ME->knife&&!owns(KNIFE+ME->knife));if(!nknife()){snprintf(note,80,"Knives hide in skin crates");noteT=2.5f;plat_play(S_EMPTY,.5f,0,1);}else plat_play(S_BUY,.5f,0,1);save();}
  int o=ksel,N=gcells(),R=N/7;bool pick=d&K_A;if(ksel<N){int c=ksel%7,r=ksel/7;if(d&K_RIGHT)c=step(c,1,7);if(d&K_LEFT)c=step(c,-1,7);if(d&K_UP)r=r?r-1:0;if(d&K_DOWN)r++;ksel=r>=R?KOPEN:r*7+c;}else if(d&K_UP)ksel=N-4;
  for(int i=0;i<N;i++)if(hit(p,8+(i%7)*44,32+(i/7)*(140/R),42,138/R)){ksel=i;pick=true;}if(o!=ksel)tone();if(hit(p,20,206,200,30)){ksel=KOPEN;pick=true;}
  if((d&K_X)||(pick&&ksel==KOPEN)){opencrate(C_SKIN);return;}
  if(pick){if(owns(ksel)){S.paint[gsel]=ksel;plat_play(S_BUY,.5f,0,1);snprintf(note,80,"%s is on your %s",SKN[ksel],gsel?WD[gsel].name:KNAME[ME->knife]);}else{plat_play(S_EMPTY,.5f,0,1);snprintf(note,80,"Locked: it comes from skin crates");}noteT=2.5f;}
  if((d&K_B)||hit(p,228,206,84,30)){save();st=ST_TITLE;sel=3;tone();}}
// ---- pictures
static void showgun(int w,int skin,float px,float py,float size){static const float L[W_POPPER]={.52f,.30f,.45f,.74f,1.03f,1.06f,1.02f,1.37f},C[W_POPPER]={.21f,.09f,.14f,.05f,.12f,.14f,.17f,.27f},KL[NKNIFE]={0,.43f,.40f,.44f,.43f,.43f,.41f,.38f,.39f},KC[NKNIFE]={0,.07f,.03f,.04f,.06f,.07f,.07f,.05f,.04f};const float D=1.8f,k=2*D*tanf(19*PI/180)/240;float s=size*k/(w<0?KL[-1-w]:L[w]);app_depth=.4f;setcam(v3(0,0,0),0,0,38*PI/180);
  M4 m=mm(mt((px-200)*k,(120-py)*k,-D),mm(rx(.10f),mm(ry(-PI/2+sinf(T*.9f)*.55f),mm(ms(s,s,s),mt(0,-.01f,w<0?KC[-1-w]:C[w])))));gun(w,m,skin);app_depth=1;}
static int melee(void){return ME->knife?-1-ME->knife:0;}
static void showcrate(int t,float px,float py,float size,float yaw){const float D=1.8f,k=2*D*tanf(19*PI/180)/240;float s=size*k/.9f;setcam(v3(0,0,0),0,0,38*PI/180);M4 m=mm(mt((px-200)*k,(120-py)*k,-D),mm(rx(.32f),mm(ry(PI+yaw),mm(ms(s,s,s),mt(0,-.22f,0)))));part(M_CRATE0+t,&m,WHT,1,tex[TX_WHITE],0,0,F_CULL);}
// a hat on your own PAL's head, or your PAL in a suit
static void showwear(int t,int p,float px,float py,float size,float turn){Look l=*ME;l.mask=0;l.glass=0;const float D=1.8f,k=2*D*tanf(19*PI/180)/240;float x=(px-200)*k,y=(120-py)*k;setcam(v3(0,0,0),0,0,38*PI/180);turn+=PI+atan2f(-x,D);
  if(t==C_HAT){l.top=p;l.topcol=hat_color(p);float s=size*k/1.05f;M4 H=mm(mt(x,y,-D),mm(ry(turn),mm(ms(s,s,s),mt(0,-1.42f,0))));head(&l,H,2,0,0,WHT);}
  else{l.wear=1+O_CLUB;l.out[O_CLUB].style=NPLAIN+p;suit_color(&l,O_CLUB);int h=suit_hat(NPLAIN+p);l.top=h;dscale=size*k/1.95f;dude(&l,0,v3(x,y-.88f*dscale,-D),turn,0,0,0,0,-1,0,0,false,0);dscale=1;}}
static void showprize(int t,int p,float x,float y,float size,float turn){if(t)showwear(t,p,x,y,size,turn);else if(p>=KNIFE)showgun(-1-(p-KNIFE),0,x,y,size);}
static void backroom(void){setcam(v3(24.2f,2.06f,27.3f),0,-.03f,38*PI/180);sky();drawmap();gfx_2d();color(26,27,30,205);rect(-4,0,408,240);}
static void skinstop(void){char b[96];backroom();
  if(st==ST_BOXES){color(255,255,255,255);stext(200,6,"Crates",1,.9f,1);flush2();app_depth=.5f;for(int i=0;i<3;i++)showcrate(i,74+i*126,122+(sel==i?-4+3*sinf(T*3):0),sel==i?112:92,sinf(T*.7f+i)*.35f+.35f);app_depth=1;gfx_2d();
    for(int i=0;i<3;i++){const uint8_t*c=i?KINDC[4+i]:KINDC[1];float x=74+i*126;color(c[0],c[1],c[2],255);stext(x,180,CRN[i],0,1.05f,1);color(255,255,255,255);snprintf(b,96,"%d to open",S.crates[i]);stext(x,196,b,0,1,1);snprintf(b,96,"%d of %d found",got_(i),total(i));color(190,198,210,255);stext(x,212,b,0,.86f,1);}flush2();return;}
  if(st==ST_CRATE&&rollT<ROLL){float pos=rollpos();color(250,206,90,255);stext(200,22,ctype==C_SKIN?"Opening a skin crate...":ctype==C_HAT?"Opening a hat crate...":"Opening a suit crate...",1,.9f,1);color(10,14,20,255);rect(-4,78,408,96);
    for(int i=(int)pos-4;i<=(int)pos+4;i++)if(i>=0&&i<42){float x=200+(i-pos)*78-36;int q=strip[i];const uint8_t*c=KINDC[kindof(ctype,q)];if(!ctype&&q<KNIFE)texq(x,84,72,72,stex[q],255);else{color(c[0]/3,c[1]/3,c[2]/3,255);rect(x,84,72,72);color(c[0],c[1],c[2],50);disc(x+36,120,32);}color(c[0],c[1],c[2],255);rect(x,158,72,8);}flush2();app_depth=0;
    for(int i=(int)pos-4;i<=(int)pos+4;i++)if(i>=0&&i<42&&(ctype||strip[i]>=KNIFE))showprize(ctype,strip[i],200+(i-pos)*78,ctype==C_HAT?122:120,ctype?64:60,.35f);app_depth=1;
    gfx_2d();color(255,255,255,255);rect(199,72,2,108);tri2(192,68,208,68,200,78);tri2(192,184,208,184,200,174);flush2();return;}
  bool pr=st==ST_CRATE;int t=pr?ctype:C_SKIN,k=pr?prize:ksel<gcells()?ksel:S.paint[gsel];const uint8_t*c=KINDC[kindof(t,k)];
  if(pr){for(int i=0;i<12;i++){float a=T*.25f+i*PI/6;color(c[0],c[1],c[2],34);tri2(200,112,200+cosf(a)*260,112+sinf(a)*260,200+cosf(a+.26f)*260,112+sinf(a+.26f)*260);}color(250,206,90,255);stext(200,8,t==C_HAT?"New hat!":t==C_SUIT?"New suit!":k>=KNIFE?"New knife!":k>=NSKIN?"New knife skin!":"New gun skin!",1,.8f,1);}
  else{color(255,255,255,255);stext(200,8,gsel?WD[gsel].name:KNAME[ME->knife],1,.9f,1);}
  color(c[0],c[1],c[2],255);if(k||t){stext(200,184,KIND[kindof(t,k)],0,1,1);}color(255,255,255,255);snprintf(b,64,"%s%s",pname_(t,k),pr||owns(k)?"":"  (locked)");stext(200,198,b,1,.8f,1);flush2();
  if(t||k>=KNIFE)showprize(t,k,200,t==C_HAT?116:112,t?t==C_HAT?120:138:230,sinf(T*.9f)*.6f);else showgun(gsel&&k<NSKIN?gsel:melee(),k,200,112,gsel==0||k>=NSKIN?(ME->knife?220:230):gsel==W_PIP?170:gsel==W_STORK?310:270);}
static void skinsbottom(void){char b[96];
  if(st==ST_BOXES){title_("Crates");for(int i=0;i<3;i++){float y=30+i*52;bool on=sel==i;static const int ev[3]={1,5,10};if(on)box2(12,y,296,48,232,150,56,255);else box2(12,y,296,48,74,77,84,255);const uint8_t*c=i?KINDC[4+i]:KINDC[1];color(c[0],c[1],c[2],255);rect(12,y,5,48);color(255,255,255,255);text(26,y+3,CRN[i],0,1.1f,0);snprintf(b,96,"%d",S.crates[i]);text(296,y+7,b,1,.8f,2);
      int left=ev[i]-S.wins%ev[i];if(got_(i)+S.crates[i]>=total(i))snprintf(b,96,"You have found everything");else if(!i)snprintf(b,96,"One for every match you win");else snprintf(b,96,"Every %dth win. The next in %d win%s",ev[i],left,left==1?"":"s");color(on?255:200,on?244:206,on?220:216,255);text(26,y+24,b,0,.9f,0);}
    if(noteT>0){color(255,240,200,255);text(160,186,note,0,1,1);}button(20,206,280,30,sel==3,"Back (B)",0);return;}
  if(st==ST_SKINS){color(250,206,90,255);text(160,1,gsel?WD[gsel].name:KNAME[ME->knife],1,.72f,1);button(8,3,54,24,false,"< L",0);button(258,3,54,24,false,"R >",0);
    int N=gcells(),R=N/7,ph=140/R,sh=ph-14;for(int i=0;i<N;i++){float x=8+(i%7)*44,y=32+(i/7)*ph;bool own=owns(i);if(ksel==i)box2(x-1,y-1,42,ph-2,250,206,90,255);else if(S.paint[gsel]==i)box2(x-1,y-1,42,ph-2,90,200,120,255);else box2(x-1,y-1,42,ph-2,62,64,70,255);
      if(i)texq(x+2,y+2,36,sh,stex[i],own?255:60);else{color(92,96,104,255);rect(x+2,y+2,36,sh);color(230,234,240,255);icon(gsel?gsel:melee(),x+5,y+sh/2-4,.95f);}const uint8_t*c=KINDC[kindof(0,i)];color(c[0],c[1],c[2],own?255:120);rect(x+2,y+sh+3,36,4);
      if(!own){float q=y+sh/2-7;color(220,226,234,255);rect(x+14,q+8,12,9);rect(x+16,q+2,2,6);rect(x+22,q+2,2,6);rect(x+16,q+1,8,2);}if(S.paint[gsel]==i){color(40,160,84,255);disc(x+32,y+8,6);color(255,255,255,255);line2(x+29,y+8,x+31.5f,y+11,2);line2(x+31.5f,y+11,x+35.5f,y+5,2);}}
    if(noteT>0){color(255,240,200,255);text(160,176,note,0,1,1);}else{color(180,190,204,255);if(gsel==0)snprintf(b,64,"Y: change the knife   (%d of %d found)",nknife(),NKNIFE-1);else if(ksel<NSKIN)snprintf(b,64,"%s   (%d of %d)",SKN[ksel],nown(),NSKIN-1);else snprintf(b,64,"Win a match, get a crate   (%d of %d)",nown(),NSKIN-1);text(160,176,b,0,1,1);}
    snprintf(b,64,"%d",S.crates[0]);button(20,206,200,30,ksel==KOPEN,"Open a crate (X)",b);button(228,206,84,30,false,"Back",0);return;}
  if(rollT<ROLL){title_("Good luck!");color(180,190,204,255);text(160,100,"Press A to skip",0,1,1);if(!ctype)for(int j=0;j<5;j++){int i=j<4?j+1:7;float x=j<3?56+j*76:78+(j-3)*84,y=j<3?160:184;color(KINDC[i][0],KINDC[i][1],KINDC[i][2],255);disc(x,y,6);text(x+11,y-9,KIND[i],0,.95f,0);}return;}
  title_(pname_(ctype,prize));if(ctype)snprintf(b,64,"%d of %d %s are yours",got_(ctype),total(ctype),ctype==C_HAT?"hats":"suits");else if(prize>=KNIFE)snprintf(b,64,"%d of %d knives are yours",nknife(),NKNIFE-1);else if(prize>=NSKIN){int n=0;for(int i=NSKIN;i<NSKALL;i++)n+=owns(i);snprintf(b,64,"%d of %d knife skins are yours",n,NSKALL-NSKIN);}else snprintf(b,64,"%d of %d skins are yours",nown(),NSKIN-1);color(255,255,255,255);text(160,50,b,0,1.05f,1);
  if(!ctype&&prize<KNIFE)texq(124,76,72,64,stex[prize],255);else{color(200,206,216,255);text(160,96,ctype==C_SUIT?"It is in your wardrobe now":ctype==C_HAT?"It is in the PAL maker now":"It hits just as hard as the wrench",0,1,1);}
  if(ctype)snprintf(b,64,"A: wear it now");else if(prize>=KNIFE)snprintf(b,64,"A: carry it from now on");else snprintf(b,64,"A: put it on the %s",gsel&&prize<NSKIN?WD[gsel].name:KNAME[ME->knife]);button(20,150,280,34,true,b,0);button(20,190,280,34,false,"B: keep it for later",0);}
