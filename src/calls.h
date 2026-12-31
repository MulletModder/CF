// The callout wheel, and turning a gun or a knife around to look at it. Part of app.c.
static void ring2(float x,float y,float r,float w){for(int i=0;i<12;i++){float a=i*PI/6,b=(i+1)*PI/6;line2(x+cosf(a)*r,y+sinf(a)*r,x+cosf(b)*r,y+sinf(b)*r,w);}}
static bool project(V3 p,float*x,float*y){V3 v=xf(&view,p);if(v.z>-.1f)return false;float k=120/tanf(fov/2)/-v.z;*x=200+v.x*k;*y=120-v.y*k;return true;}
static const char*const CALLN[NCALL]={"Go, go, go!","Enemy here!","To pad 2!","Need help!","Hold here!","Nice one!","To pad 1!","Follow me!"},*const OKN[4]={"Got it.","On my way.","Copy that.","Will do."};
static const int8_t WX[NCALL]={0,72,100,72,0,-72,-100,-72},WY[NCALL]={-66,-36,0,36,66,36,0,-36};
static int wsel=-1,wcand=-1;static float wcT;static bool whTouch;   // whl: 1 the wheel is held open, -1 given up until the d-pad is free again
static struct{V3 p;float t;int k,band;}ping[4];
static void callout(int k){if(k<0||k>=NCALL)return;if(net_mode==NET_GUEST)net_buy(BUY_CALL+k);else game_call(&G,0,k);}
static void wheel(const Pad*p,bool shop,bool m1,float dt){uint32_t h=p->held;Player*me=&G.p[0];if(!me->alive||shop||G.phase>=PH_END){whl=0;whTouch=false;wsel=-1;return;}
  bool use=!m1||whTouch;int x=!use?0:((h&K_RIGHT)!=0)-((h&K_LEFT)!=0),y=!use?0:((h&K_DOWN)!=0)-((h&K_UP)!=0);int k=-1;for(int i=0;i<NCALL;i++)if((x||y)&&(WX[i]>0)-(WX[i]<0)==x&&(WY[i]>0)-(WY[i]<0)==y)k=i;
  if(k<0){if(whl>0){callout(wsel);whTouch=false;}whl=0;wsel=wcand=-1;whT=0;}
  else if(whl>=0){if(!whl){whl=1;whT=0;wsel=wcand=k;}whT+=dt;if(k!=wcand){wcand=k;wcT=0;}else wcT+=dt;if(k!=wsel&&(wcT>.09f||(k&1)||!(wsel&1))){wsel=k;plat_play(S_TICK,.3f,0,1);} // letting go of a corner lifts one side first
    if(h&K_R){whl=-1;wsel=-1;}}
  if(whTouch&&p->touchDown){int c=-1;for(int i=0;i<NCALL;i++)if(hit(p,160+WX[i]*1.06f-50,120+WY[i]*1.36f-15,100,30))c=i;if(c>=0)callout(c);whTouch=false;}}
static void pill(int i,float cx,float cy,float kx,float ky,float w,float h){bool on=i==wsel;float x=cx+WX[i]*kx-w/2,y=cy+WY[i]*ky-h/2;if(on)box2(x,y,w,h,232,150,56,240);else box2(x,y,w,h,40,42,47,215);color(255,255,255,255);text(cx+WX[i]*kx,cy+WY[i]*ky-9,CALLN[i],0,.95f,1);}
static void wheel_top(void){if(whl<=0||whT<.13f)return;color(16,18,22,90);disc(200,120,30);for(int i=0;i<NCALL;i++)pill(i,200,120,1,1,90,24);if(wsel>=0){float l=hypotf(WX[wsel],WY[wsel]);color(232,150,56,255);line2(200,120,200+WX[wsel]/l*24,120+WY[wsel]/l*24,4);}color(255,255,255,255);disc(200,120,4);}
static void wheel_bottom(void){color(10,12,16,190);rect(0,0,320,240);for(int i=0;i<NCALL;i++)pill(i,160,120,1.06f,1.36f,100,30);color(180,190,204,255);text(160,111,"Tap a call",0,.95f,1);}
static void heard(int who,int k,V3 at){if(who<0||who>=G.n||G.p[who].team!=G.p[0].team)return;bool ok=k==CALL_OK;if(k<0||k>CALL_OK)return;
  if(!ok&&k!=CALL_NICE&&k!=CALL_GO){int j=0;for(int i=1;i<4;i++)if(ping[i].t<ping[j].t)j=i;for(int i=0;i<4;i++)if(ping[i].t>0&&ping[i].band==G.p[who].band)j=i;ping[j].p=at;ping[j].t=5;ping[j].k=k;ping[j].band=G.p[who].band%NBAND;plat_play(S_TICK,.5f,0,1.3f);}
  int j=0;for(int i=0;i<3;i++){if(bub[i].who==who&&bub[i].t>0){j=i;break;}if(bub[i].t<bub[j].t)j=i;}bub[j].who=who;bub[j].t=2.2f;bub[j].wait=ok?.7f:.01f;bub[j].call=true;snprintf(bub[j].s,100,"%s",ok?OKN[rand()&3]:CALLN[k]);hush_=fmaxf(hush_,3);}
static void ping_world(void){Player*me=&G.p[0];for(int i=0;i<4;i++)if(ping[i].t>0){if(me->alive&&ping[i].k!=CALL_ENEMY&&ping[i].band==me->band%NBAND)continue;float x,y;V3 q=add(ping[i].p,v3(0,ping[i].k==CALL_ENEMY?1.9f:2.3f,0));if(!project(q,&x,&y)||x<14||x>386||y<34||y>200)continue;const uint8_t*c=BANDC[ping[i].band];int a=fminf(1,ping[i].t)*230;color(0,0,0,a/2);disc(x,y-8,8.5f);if(ping[i].k==CALL_ENEMY)color(236,60,48,a);else color(c[0],c[1],c[2],a);disc(x,y-8,7);tri2(x-5,y-4,x+5,y-4,x,y+4);color(255,255,255,a);if(ping[i].k==CALL_ENEMY){rect(x-1,y-13,2,6);rect(x-1,y-6,2,2);}else text(x,y-17,ping[i].k==CALL_PAD1?"1":ping[i].k==CALL_PAD2?"2":ping[i].k==CALL_HELP?"+":ping[i].k==CALL_HOLD?"H":"F",0,.8f,1);}}
static void ping_map(float ox,float oz,float k){for(int i=0;i<4;i++)if(ping[i].t>0){const uint8_t*c=BANDC[ping[i].band];static const uint8_t RED_[3]={255,60,50};if(ping[i].k==CALL_ENEMY)c=RED_;float w=fmodf(ping[i].t*1.6f,1);color(c[0],c[1],c[2],(int)(230*w));ring2(ox+ping[i].p.x*k,oz+ping[i].p.z*k,4+(1-w)*9,2);}}
static void calls_step(float dt){for(int i=0;i<4;i++)ping[i].t-=dt;Player*me=&G.p[0];if(inspT>0){inspT+=dt;if(inspT>INSP||!me->alive||me->cur!=inspW||me->reload>0||me->flash>.2f||me->scoped||me->useT>0||G.phase>=PH_END)inspT=0;}}
// is there nothing to reload? Then the reload button shows the thing off
static bool can_look(const Player*p){return p->alive&&p->cur>=0&&p->cur<W_POPPER&&p->reload<=0&&p->swap<=0&&!p->scoped&&(!p->cur||p->ammo[p->cur]>=WD[p->cur].mag||p->res[p->cur]<=0);}
static void look_at_it(void){if(inspT>0)return;inspT=.001f;inspW=G.p[0].cur;for(int i=0;i<3;i++)if(!bub[i].call)bub[i].t=0;} // nobody talks while it lasts
