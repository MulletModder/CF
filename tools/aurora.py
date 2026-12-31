# Aurora: a huge old icebreaker that ran dry on land in the Arctic, bought up and rebuilt. An original map and an original ship.
# python3 tools/aurora.py romfs src/aurora.h   writes aurora.bin (same layout as map.bin)
# x runs from the stern (10) to the bow (88), the ship's middle lies at z=32, the main deck at 5.1 m, the hold at ground level.
import numpy as np, struct, sys
T=dict(concrete=0,brick=1,corr=2,planks=3,crate=4,asphalt=5,tile=6,metal=7,plaster=8,signs=9,white=10,snow=17,ice=18,hull=19,deck=20,ship=21)
RN=np.random.RandomState(11); DK=5.1; W_,H_=96,64
boxes=[] # x0,y0,z0,x1,y1,z1, tex, fit, tint, drawn, texture on top
def B(x0,y0,z0,x1,y1,z1,t='hull',tint=(1,1,1),fit=0,draw=1,top=None,step=3.0): boxes.append((x0,y0,z0,x1,y1,z1,T[t],fit,tint,draw,None if top is None else T[top],step))
quads=[]
def Q(t,P,uv,tint=(1,1,1),n=None,glow=0):
    P=[np.array(p,float) for p in P]
    if n is None: n=np.cross(P[1]-P[0],P[3]-P[0]); 
    n=np.array(n,float); n/=np.linalg.norm(n)+1e-9; quads.append((T[t] if isinstance(t,str) else t,P,uv,n,tint,glow))
RED=(1.0,.36,.27); DRED=(.74,.25,.20); GRY=(.62,.66,.72); DGR=(.36,.38,.43); CRM=(1.0,.97,.90); ORG=(1.05,.56,.20); STL=(.80,.84,.90); BLK=(.24,.25,.29); YEL=(1.05,.80,.22); TEA=(.36,.72,.74); BLU=(.45,.60,.90)
Z0,Z1,XS,XB=24.,40.,10.,70.   # sides, stern, where the bow begins
# ---- hull sides with their holes: (from, to, height)
def side(z,s,holes,gaps):
    x=XS
    def wall(a,b,y0,y1):
        # plates: black belt at the ice, red above, a few newer grey patches
        z0,z1=(z,z+.5) if s<0 else (z-.5,z); 
        if y0<1.2: B(a,y0,z0,b,min(y1,1.2),z1,'hull',BLK)
        if y1>1.2: B(a,max(y0,1.2),z0,b,y1,z1,'hull',RED)
    for a,b,h in holes+[(XB,XB,0)]:
        if a>x: wall(x,a,0,DK)
        if b>a: wall(a,b,h,DK)
        x=b
    x=XS
    for a,b in gaps+[(XB,XB)]: # bulwark
        if a>x: B(x,DK,z if s<0 else z-.22,a,DK+1.1,z+.22 if s<0 else z,'hull',RED); B(x,DK+1.1,(z if s<0 else z-.22)-.05,a,DK+1.2,(z+.22 if s<0 else z)+.05,'metal',DGR)
        x=b
side(Z0,-1,[(66,69,3.3)],[(25.5,28)]); side(Z1,1,[(41,45,3.5)],[(12,15),(35.5,38)])
# stern with the big door
for a,b,y0 in ((Z0,30,0),(30,34,3.4),(34,Z1,0)):
    if y0<1.2: B(XS,0,a,XS+.5,1.2,b,'hull',BLK)
    B(XS,max(1.2,y0),a,XS+.5,DK,b,'hull',RED)
B(XS,DK,Z0,XS+.22,DK+1.1,Z1,'hull',RED)
for z in (29.8,34.2): B(XS-.25,0,z-.25,XS,3.7,z+.25,'metal',YEL)
B(XS-.25,3.4,29.6,XS,3.8,34.4,'metal',YEL)
# torn plates around the holes: bent outwards
def torn(x0,x1,h,z,s):
    n=7
    for i in range(n):
        a=x0+(x1-x0)*i/n; b=x0+(x1-x0)*(i+1)/n; m=(a+b)/2; l=RN.uniform(.5,1.0); o=RN.uniform(.3,.8)*s
        for f in (1,-1):
            P=[(a,h,z+.02*s),(b,h,z+.02*s),(m+RN.uniform(-.1,.1),h-l*.55,z+o)]; P=P if f*s>0 else [P[1],P[0],P[2]]; Q('hull',P+[P[2]],[(0,0),(.4,0),(.2,.4),(.2,.4)],DRED if f>0 else DGR)
    for x,d in ((x0,-1),(x1,1)):
        for i in range(4):
            a=h*i/4; b=h*(i+1)/4; m=(a+b)/2; o=RN.uniform(.3,.8)*s; l=RN.uniform(.2,.55)
            for f in (1,-1):
                P=[(x,a,z+.02*s),(x,b,z+.02*s),(x+d*l*-.3+d*.1,m,z+o)]; P=P if f*s*d>0 else [P[1],P[0],P[2]]; Q('hull',P+[P[2]],[(0,0),(.4,0),(.2,.4),(.2,.4)],DRED if f>0 else DGR)
torn(66,69,3.3,Z0,-1); torn(41,45,3.5,Z1,1)
# ---- the main deck, with a hole for the stair and an open cargo hatch
def slab(x0,z0,x1,z1): B(x0,4.8,z0,x1,DK,z1,'metal',(.55,.58,.62),top='deck')
slab(XS+.5,Z0+.5,31.2,Z1-.5); slab(31.2,Z0+.5,36.5,25); slab(31.2,27,36.5,Z1-.5); slab(36.5,Z0+.5,58,Z1-.5); slab(58,Z0+.5,64,29.5); slab(58,34.5,64,Z1-.5); slab(64,Z0+.5,XB,Z1-.5)
B(31.1,DK,27,36.5,DK+.95,27.12,'metal',YEL); B(31.08,DK,25,31.2,DK+.95,27.12,'metal',YEL)
for a,b,c,d in ((57.75,29.25,64.25,29.5),(57.75,34.5,64.25,34.75),(57.75,29.5,58,34.5),(64,29.5,64.25,34.5)): B(a,DK,b,c,DK+.5,d,'metal',YEL)
# hatch covers folded up against each other
B(65.2,DK,29.6,65.6,DK+2.3,34.4,'metal',GRY); B(65.9,DK,29.6,66.3,DK+2.3,34.4,'metal',GRY)
# ---- inside: bulkheads with two doors each
def bulk(x,d):
    z=Z0+.5
    for a,b in d+[(Z1-.5,Z1-.5)]:
        if a>z: B(x-.15,0,z,x+.15,4.8,a,'metal',STL)
        if b>a: B(x-.15,2.7,a,x+.15,4.8,b,'metal',STL); B(x-.2,2.6,a-.1,x+.2,2.8,b+.1,'metal',YEL)
        z=b
bulk(37.5,[(28.4,30.9),(35,37.5)]); bulk(54,[(26.4,28.9),(35,37.5)]); B(XB-.4,0,Z0+.5,XB,4.8,Z1-.5,'metal',STL)
def steps(n,x0,z0,x1,z1,axis,up,tint=(.7,.73,.78),t='metal',draw=1): # solid stairs, rising toward up along the axis
    for i in range(n):
        y=(i+1)*DK/n
        if axis=='x': l=(x1-x0)/n; a=x0+i*l if up>0 else x1-(i+1)*l; B(a,0,z0,a+l,y,z1,t,tint,draw=draw,top='deck' if draw else None)
        else: l=(z1-z0)/n; a=z0+i*l if up>0 else z1-(i+1)*l; B(x0,0,a,x1,y,a+l,t,tint,draw=draw)
steps(17,28,25,36.5,27,'x',1)
steps(17,27,Z1,35.5,Z1+2,'x',1,ORG); B(35.5,4.8,Z1,38,DK,Z1+2,'metal',ORG,top='deck'); B(37.7,0,Z1+1.6,38,4.8,Z1+2,'metal',ORG); B(35.5,DK,Z1+1.9,38,DK+1,Z1+2,'metal',YEL); B(37.9,DK,Z1,38,DK+1,Z1+2,'metal',YEL)
steps(17,28,Z0-2,36.5,Z0,'x',-1,ORG); B(25.5,4.8,Z0-2,28,DK,Z0,'metal',ORG,top='deck'); B(25.5,0,Z0-2,25.8,4.8,Z0-1.6,'metal',ORG); B(25.5,DK,Z0-2,28,DK+1,Z0-1.9,'metal',YEL); B(25.5,DK,Z0-2,25.6,DK+1,Z0,'metal',YEL)
# the snowdrift that reaches the helideck
steps(17,11,Z1,16,51,'z',-1,draw=0)
def drift():
    zz=np.linspace(Z1,51.6,8); prof=[(-2.9,0),(-1.7,.6),(-1,1),(4,1),(4.8,.6),(6.2,0)]
    for a,b in zip(zz,zz[1:]):
        ya,yb=[max(0,DK*(1-(z-Z1)/11.0))+.16*(z<51) for z in (a,b)]
        for (xa,ha),(xb,hb) in zip(prof,prof[1:]):
            P=[(12+xa*(1 if a>Z1 else .9),ya*ha,a),(12+xa,yb*ha,b),(12+xb,yb*hb,b),(12+xb,ya*hb,a)]; Q('snow',P,[(p[0]/3,p[2]/3) for p in P],(1,1,1))
drift()
# ---- engine room
for z in (29.0,33.6):
    B(16,0,z,23,1.5,z+1.7,'metal',TEA); B(16.6,1.5,z+.25,22.4,2.05,z+1.45,'metal',DGR)
    for k in range(5): B(17+k*1.1,2.05,z+.45,17.6+k*1.1,2.4,z+1.25,'metal',ORG)
    B(23,.4,z+.5,25,1.0,z+1.1,'metal',STL)
B(12.6,0,25.2,15,2.4,26.8,'metal',GRY); B(26.5,0,36.8,30.5,2.2,38.8,'metal',BLU); B(18.5,0,37.6,21.5,1.2,39,'metal',GRY); B(31.5,0,32.4,33.5,1.3,34.2,'crate',(1,1,1),1); B(33.6,0,38,35,1.6,39.4,'metal',ORG)
for x in (20,29.5): B(x-.2,0,31.7,x+.2,4.8,32.1,'metal',YEL)
# ---- between decks: bunks, a mess corner and a container
def cont(x0,z0,x1,z1,tint,y=0,h=2.5): B(x0,y,z0,x1,y+h,z1,'corr',tint)
def crate(x,z,s=1.3,y=0,h=None): B(x,y,z,x+s,y+(h or s),z+s,'crate',(1,1,1),1)
cont(43.5,30.4,49.5,32.8,(.55,.95,1.0)); crate(43.6,28.9,1.3); crate(50.6,37.3,1.5); crate(39,25.2,1.4); crate(40.5,25.2,.9); B(48,0,25,52,1.0,26.2,'metal',GRY); B(48.2,1.6,25,51.8,2.6,25.5,'metal',GRY); crate(38.3,32,1.2); B(46.8,0,36.6,48.6,.85,38,'planks',(1,.9,.8))
# ---- cargo hold (pad 2 under the open hatch)
cont(55.2,24.9,61,27.3,(1.05,.80,.35)); cont(56,37,62,39.3,(1.0,.45,.38)); crate(64.8,34.7,1.7); crate(66.6,35.2,1.1); crate(64.4,28.2,1.4); crate(55.6,31.4,1.2); crate(67.6,29.8,1.3); B(63.6,0,37.4,66,1.5,39.2,'metal',YEL); B(65,1.5,37.6,65.9,2.4,39,'metal',DGR)
# ---- on deck: hangar behind the helideck
B(28.6,DK,28.4,36,DK+3.2,28.7,'metal',CRM); B(28.6,DK,35.3,36,DK+3.2,35.6,'metal',CRM); B(28.4,DK+3.2,28.2,36.2,DK+3.5,35.8,'metal',CRM); B(36,DK,28.4,36.3,DK+3.2,31,'metal',CRM); B(36,DK,33,36.3,DK+3.2,35.6,'metal',CRM); B(36,DK+2.4,31,36.3,DK+3.2,33,'metal',CRM)
B(28.4,DK+2.75,28.2,28.7,DK+3.5,35.8,'metal',ORG)
crate(31,DK*0+33.7,1.4,DK); B(33.8,DK,28.9,35.6,DK+1,29.8,'metal',BLU); crate(29.4,29,1.0,DK)
crate(24.4,25.2,1.3,DK); crate(24.6,36.6,1.5,DK); B(11.2,DK,26,13,DK+1.1,27.6,'metal',GRY); B(11.4,DK,35.6,12.8,DK+1.2,37.4,'crate',(1,1,1),1); B(22.9,DK,31.2,24.3,DK+1.15,32.8,'metal',ORG)
# ---- superstructure: a passage through the middle, solid above
S0=DK+2.9
for a,b in ((27.6,31),(33,36.4)):
    B(38.6,DK,a,53.4,S0,b,'hull',CRM)
B(38.4,S0,27.4,53.6,S0+.25,36.6,'metal',ORG)
B(39.6,S0+.25,28.2,53,S0+3.1,35.8,'hull',CRM); B(39.4,S0+3.1,28,53.2,S0+3.35,36,'metal',GRY)
B(46.5,S0+3.35,24.6,53.6,S0+5.9,39.4,'hull',CRM); B(46.2,S0+5.9,24.3,54,S0+6.2,39.7,'metal',ORG) # the bridge, over the whole beam
for z in (25.2,38.8): B(47.2,S0,z-.15,47.5,S0+3.35,z+.15,'metal',GRY); B(52.4,S0,z-.15,52.7,S0+3.35,z+.15,'metal',GRY)
for z in (24.9,39.1): B(47.2,DK,z-.18,47.5,S0,z+.18,'metal',GRY); B(52.4,DK,z-.18,52.7,S0,z+.18,'metal',GRY)
for z in (29.2,33.2): B(40.4,S0+3.35,z,43.8,S0+7.2,z+1.9,'hull',ORG); B(40.3,S0+7.2,z-.1,43.9,S0+7.9,z+2.0,'metal',BLK) # twin funnels
B(49.2,S0+6.2,31.2,50.8,S0+8.6,32.8,'metal',GRY); B(49.8,S0+8.6,31.8,50.2,S0+15,32.2,'metal',GRY); B(47.9,S0+11,31.9,52.1,S0+11.2,32.1,'metal',GRY); B(49.9,S0+12.6,28.8,50.1,S0+12.8,35.2,'metal',GRY); B(48.4,S0+9.4,31.6,49.8,S0+9.6,32.4,'metal',GRY)
# ---- foredeck: containers, a crane, winches
cont(67.6,25.2,73.4,27.6,(.5,.75,1.05),DK); crate(66.4,36.3,1.5,DK); crate(68,37,1.0,DK); cont(56,36.2,60.5,38.4,(1.0,.5,.3),DK,2.3); crate(55.3,26.4,1.3,DK); crate(56.8,25.4,.9,DK)
B(69.2,DK,31,71.4,DK+2.6,33.2,'metal',YEL); B(69.8,DK+2.6,31.6,70.8,DK+6.4,32.6,'metal',YEL); B(75,DK,30.8,76.8,DK+1.1,33.2,'metal',GRY); B(79.2,DK,31.2,80.4,DK+.9,32.8,'metal',GRY)
def beam(p,q,w,tint): # a slanted girder, only to look at
    p,q=np.array(p,float),np.array(q,float); d=(q-p)/np.linalg.norm(q-p); s=np.cross(d,(0,1,0)); s/=np.linalg.norm(s); u=np.cross(s,d); L=np.linalg.norm(q-p)
    for a,b in ((s,u),(u,-s),(-s,-u),(-u,s)): Q('metal',[p+a*w+b*-w,p+a*w+b*w,q+a*w+b*w,q+a*w+b*-w][::-1],[(0,0),(.3,0),(.3,L/2),(0,L/2)],tint,a)
beam((70.3,DK+6,32.1),(59.5,DK+10.4,32.1),.28,YEL); beam((70.3,DK+6.4,32.1),(74,DK+7.6,32.1),.3,YEL); beam((60,DK+10.2,32.1),(60.02,DK+3.6,32.1),.05,BLK); beam((50,S0+14.6,32),(40.5,S0+7.9,31),.035,BLK); beam((50,S0+14.6,32),(84.5,DK+2.2,32),.035,BLK)
# ---- the bow: slices to bump into, a smooth skin to look at
Lb=18.
def hd(x): t=np.clip((x-XB)/Lb,0,1); return 8*(1-t**2.3)+.02          # half width at the deck
def hw(x): t=np.clip((x-XB)/(Lb-6),0,1); return 8*(1-t**1.7)*(1-.10*t)  # at the ground: the bow leans forward to climb the ice
for i in range(9):
    a=XB+i*2; b=a+2; w=hd(b)-.12; v=hw(b)-.1
    if v>.3: B(a,0,32-v,b,2.6,32+v,draw=0)
    if w>.4: B(a,2.6 if v>.3 else 3.2,32-w,b,DK,32+w,draw=0)
    w2=hd(b)-.05
    if w2>.6: B(a,DK,32-w2,b,DK+1.1,32-w2+.35,draw=0); B(a,DK,32+w2-.35,b,DK+1.1,32+w2,draw=0)
B(86,DK,30.9,86.3,DK+1.1,33.1,draw=0)
xs=np.linspace(XB,XB+Lb,12)
def stem(x,y): # half width at height y; the sides come together further forward the higher you look
    r=y/DK; Lx=(Lb-6)+6*min(r,1.15); t=np.clip((x-XB)/Lx,0,1); return max(0,8*(1-t**(1.7+.6*r)))+.03
lv=[(0,1.2,BLK),(1.2,3.2,RED),(3.2,DK+1.15,RED)]
for a,b in zip(xs,xs[1:]):
    for y0,y1,c in lv:
        if stem(a,y0)<.05 and stem(a,y1)<.05: continue
        for s in (-1,1):
            P=[(a,y0,32+s*stem(a,y0)),(b,y0,32+s*stem(b,y0)),(b,y1,32+s*stem(b,y1)),(a,y1,32+s*stem(a,y1))]; P=P if s>0 else P[::-1]
            P=[np.array(p)+np.array((0,0,.01*s)) for p in P]; Q('hull',P,[((p[0]-XB)/2,-p[1]/2) for p in P],c)
    P=[(a,DK,32+hd(a)),(b,DK,32+hd(b)),(b,DK,32-hd(b)),(a,DK,32-hd(a))]
    for f0,f1 in ((0,.5),(.5,1)):
        P2=[(a,DK,32+hd(a)*(1-2*f0)),(b,DK,32+hd(b)*(1-2*f0)),(b,DK,32+hd(b)*(1-2*f1)),(a,DK,32+hd(a)*(1-2*f1))]; Q('deck',P2,[(p[0]/2%8,p[2]/2%8) for p in P2],(1,1,1),(0,1,0))
    for s in (-1,1): # the bulwark from inside, and its rail
        i0,i1=hd(a)-.1,hd(b)-.1
        if i1>.05: P=[(b,DK,32+s*i1),(a,DK,32+s*i0),(a,DK+1.1,32+s*(i0+.1)),(b,DK+1.1,32+s*(i1+.1))]; Q('hull',P if s>0 else P[::-1],[(p[0]/2,-p[1]/2) for p in (P if s>0 else P[::-1])],DRED)
        P=[(a,DK+1.18,32+s*(stem(a,DK+1.1)+.08)),(b,DK+1.18,32+s*(stem(b,DK+1.1)+.08)),(b,DK+1.18,32+s*max(0,stem(b,DK+1.1)-.22)),(a,DK+1.18,32+s*max(0,stem(a,DK+1.1)-.22))]; Q('metal',P if s>0 else P[::-1],[(0,0),(1,0),(1,.1),(0,.1)],DGR,(0,1,0))
# ---- decals on the hull: atlas 'ship' (512x256): the name, hazard stripes, portholes, windows, the helideck ring, digits
def decal(x0,x1,y0,y1,z,s,uv,tint=(1,1,1),glow=0): # on a side of the ship, s=1 looks south
    u0,v0,u1,v1=uv; n=max(1,int(round((x1-x0)/4)))
    for i in range(n):
        a,b=x0+(x1-x0)*i/n,x0+(x1-x0)*(i+1)/n; ua,ub=u0+(u1-u0)*i/n,u0+(u1-u0)*(i+1)/n
        if s<0: ua,ub=u1-(u1-u0)*i/n,u1-(u1-u0)*(i+1)/n
        P=[(a,y0,z),(b,y0,z),(b,y1,z),(a,y1,z)]; q=[(ua,v1),(ub,v1),(ub,v0),(ua,v0)]
        if s<0: P=[P[1],P[0],P[3],P[2]]; q=[q[1],q[0],q[3],q[2]]
        Q('ship',P,[(u,1-v) for u,v in q],tint,(0,0,s),glow)
NAME=(0,0,1,.40); decal(47,69,1.75,5.55,Z1+.03,1,NAME); decal(41,63,1.75,5.55,Z0-.03,-1,NAME)
PORT=(.0,.42,.12,.66); WIN=(.14,.42,.62,.66); HAZ=(.64,.42,1,.52)
for x in np.arange(39.8,53,2.2):
    for z,s in ((36.4+.03,1),(27.6-.03,-1)): decal(x,x+1.1,DK+1.1,DK+2.2,z,s,PORT,glow=.5)
for x in np.arange(40.6,46,2.2):
    for z,s in ((35.83,1),(28.17,-1)): decal(x,x+1.0,S0+1.2,S0+2.2,z,s,PORT,glow=.5)
for z,s in ((39.43,1),(24.57,-1)): decal(46.9,53.3,S0+4.1,S0+5.4,z,s,WIN,glow=.8)
def xdecal(z0,z1,y0,y1,x,s,uv,glow=0):
    u0,v0,u1,v1=uv; P=[(x,y0,z1),(x,y0,z0),(x,y1,z0),(x,y1,z1)]; q=[(u0,v1),(u1,v1),(u1,v0),(u0,v0)]
    if s<0: P=[P[1],P[0],P[3],P[2]]
    Q('ship',P,[(u,1-v) for u,v in q],(1,1,1),(s,0,0),glow)
for a,b in ((25,32),(32,39)): xdecal(a,b,S0+4.1,S0+5.4,53.63,1,WIN,.8); xdecal(a,b,S0+4.1,S0+5.4,46.47,-1,WIN,.8)
decal(35.5,38,4.8,5.08,Z1+2.03,1,HAZ); decal(25.5,28,4.8,5.08,Z0-2.03,-1,HAZ); xdecal(30,34,3.42,3.78,XS-.28,-1,HAZ)
def flat(x0,z0,x1,z1,y,uv,tint=(1,1,1),t='ship'): u0,v0,u1,v1=uv; Q(t,[(x0,y,z1),(x1,y,z1),(x1,y,z0),(x0,y,z0)],[(u0,1-v1),(u1,1-v1),(u1,1-v0),(u0,1-v0)],tint,(0,1,0))
flat(12.5,26,24.5,38,DK+.02,(0,.68,.16*1.0,1.0)) if 0 else None
RING=(.0,.6875,.15625,1.0)
flat(13.2,26.7,23.8,37.3,DK+.02,RING)
PAD=[(16,29.7,21,34.3,DK),(58.5,29.9,63.5,34.1,0.)]
for x0,z0,x1,z1,y in PAD:
    for a in ((x0,z0,x1,z0+.18),(x0,z1-.18,x1,z1),(x0,z0,x0+.18,z1),(x1-.18,z0,x1,z1)): flat(a[0],a[1],a[2],a[3],y+.035,(0,0,0,0),(1.2,.85,.2),'white')
# ---- out on the ice: cover to the south (attackers) and to the north (defenders)
mounds=[(24,56,3.0,1.7),(33.5,49.5,2.6,1.5),(56,48,3.0,1.8),(69.5,50.5,3.4,2.2),(80,45.5,2.6,1.6),(6.6,45,2.4,1.8),(45.5,45.6,1.8,1.05),(63,57.5,2.4,1.4),(14.5,17.5,3.0,1.9),(42.5,14.5,2.6,1.5),(55.5,17.5,2.4,1.35),(76.5,17.5,3.2,2.0),(24,9.5,2.4,1.5),(66,9.5,2.4,1.4),(5.8,28.5,2.2,1.6),(90,31,2.4,1.8),(83,21,2.0,1.2)]
for x,z,r,h in mounds:
    s=r*.68; B(x-s,0,z-s,x+s,h*.80,z+s,draw=0)
    n=9; lev=[(1.0,0),(.86,.46),(.52,.86),(0,1.0)]; ph=RN.uniform(0,6); rr=1+RN.uniform(-.13,.13,n)
    for (ra,ya),(rb,yb) in zip(lev,lev[1:]):
        for i in range(n):
            j=(i+1)%n; A=[ph+2*np.pi*k/n for k in (i,i+1)]; p=lambda a,rad,y,q: (x+np.cos(a)*rad*r*rr[q],y*h,z+np.sin(a)*rad*r*rr[q]); P=[p(A[1],ra,ya,j),p(A[0],ra,ya,i),p(A[0],rb,yb,i),p(A[1],rb,yb,j)]
            Q('snow',P,[(q[0]/3,(q[2]+q[1])/3) for q in P],(1,1,1),np.cross(np.array(P[1])-P[0],np.array(P[2])-P[0]))
def iceb(x,z,sx,sz,h): B(x,0,z,x+sx,h,z+sz,'ice',(.95,1.05,1.12))
iceb(38.6,54,1.6,1.2,1.5); iceb(39.8,53.2,1.0,1.1,1.0); iceb(74.5,55.5,1.8,1.5,1.9); iceb(16.5,50.6,1.2,1.5,1.3); iceb(29.5,14,1.7,1.3,1.6); iceb(61.8,13.4,1.4,1.7,1.5); iceb(70.8,20.6,1.2,1.2,1.2); iceb(50.6,51.6,1.1,1.4,1.1)
cont(48,43.6,54,46,(1.0,.45,.35)); cont(26.4,51.2,28.8,57,(.45,.8,.85)); crate(54.4,44,1.4); crate(29.2,55,1.2); cont(60.6,43.8,63,49,(1.05,.8,.3))
cont(47.6,17.6,53.4,20,(.5,.7,1.05)); cont(34,8.2,36.4,14,(1.05,.75,.3)); crate(53.8,18.2,1.4); crate(36.8,12,1.2); crate(58.6,20.6,1.4); crate(22.5,20.2,1.4)
# a red hut on each side, a snow tractor, fuel drums, a flag line
for x,z in ((72,56.5),(17,4.2)):
    B(x,.4,z,x+4.6,2.7,z+3,'planks',(1.0,.42,.34)); B(x-.25,2.7,z-.25,x+4.85,2.95,z+3.25,'snow'); [B(x+k,0,z+.3,x+k+.3,.4,z+2.7,'planks',(.6,.5,.45)) for k in (.3,2.1,4.0)]
B(82,.7,50.2,86.4,1.7,52.6,'metal',ORG); B(82.2,1.7,50.4,84.2,2.9,52.4,'metal',ORG); [B(81.8,0,z,86.6,.75,z+.6,'metal',BLK) for z in (49.9,52.3)]
for x,z,c in ((44.3,53,RED),(45,53.5,BLU),(44.4,54,ORG),(59.5,10,RED),(60.2,10.4,BLU),(12.4,55,ORG)): 
    B(x+.05,0,z+.05,x+.55,.92,z+.55,draw=0)
    for i in range(8):
        a,b=2*np.pi*i/8,2*np.pi*(i+1)/8; pa,pb=(x+.3+.32*np.cos(a),z+.3+.32*np.sin(a)),(x+.3+.32*np.cos(b),z+.3+.32*np.sin(b)); Q('metal',[(pb[0],0,pb[1]),(pa[0],0,pa[1]),(pa[0],.95,pa[1]),(pb[0],.95,pb[1])],[(i/8,0),(i/8+.12,0),(i/8+.12,.5),(i/8,.5)],c); Q('metal',[(pb[0],.95,pb[1]),(pa[0],.95,pa[1]),(x+.3,.95,z+.3),(x+.3,.95,z+.3)],[(0,0),(.1,0),(.05,.1),(.05,.1)],c,(0,1,0))
# ---- the wall of ice around it all
per=[]; X0,X1,ZA,ZB=3.4,92.6,3.0,61.0
def line(p,q): n=int(round(np.hypot(q[0]-p[0],q[1]-p[1])/4)); return [(p[0]+(q[0]-p[0])*i/n,p[1]+(q[1]-p[1])*i/n) for i in range(n)]
C=5.; per=line((X0+C,ZA),(X1-C,ZA))+line((X1-C,ZA),(X1,ZA+C))+line((X1,ZA+C),(X1,ZB-C))+line((X1,ZB-C),(X1-C,ZB))+line((X1-C,ZB),(X0+C,ZB))+line((X0+C,ZB),(X0,ZB-C))+line((X0,ZB-C),(X0,ZA+C))+line((X0,ZA+C),(X0+C,ZA))
n=len(per); cen=np.array((48.,32.)); rows=[]
for i,p in enumerate(per):
    p=np.array(p); a=np.array(per[(i-1)%n]); b=np.array(per[(i+1)%n]); t=(b-a)/np.linalg.norm(b-a); out=np.array((t[1],-t[0])); out=out if out@(p-cen)>0 else -out
    o=RN.uniform(-.7,.4); h=RN.uniform(7.2,11.5); rows.append([(p+out*o,0),(p+out*(o+RN.uniform(.2,.9)),h*.42),(p+out*(o+RN.uniform(1.1,2.0)),h),(p+out*7,h+RN.uniform(-.5,1.5))])
for i in range(n):
    j=(i+1)%n
    for k in range(3):
        A,B_,C_,D_=rows[i][k],rows[j][k],rows[j][k+1],rows[i][k+1]; P=[(A[0][0],A[1],A[0][1]),(B_[0][0],B_[1],B_[0][1]),(C_[0][0],C_[1],C_[0][1]),(D_[0][0],D_[1],D_[0][1])]; nn=np.cross(np.array(P[1])-P[0],np.array(P[2])-P[0]); mid=np.mean(P,0)
        if nn@np.array((48-mid[0],6,32-mid[2]))<0: P=P[::-1]
        c=(1,1,1) if k==2 else (.88,1.0,1.10); u=[(((p[0]+p[2])/4),(p[1]/4)) for p in P] if k<2 else [(p[0]/4,p[2]/4) for p in P]; f=np.floor(np.min(u,0)); Q('snow' if k==2 else 'ice',P,[(a-f[0],b-f[1]) for a,b in u],c)
    a,b=rows[i][0][0],rows[j][0][0]; lo,hi=np.minimum(a,b),np.maximum(a,b) # what you bump into
    if abs(a[1]-b[1])<2.4: z=(a[1]+b[1])/2; B(lo[0],0,0 if z<32 else z,hi[0],7,z if z<32 else 64,draw=0)
    elif abs(a[0]-b[0])<2.4: x=(a[0]+b[0])/2; B(0 if x<48 else x,0,lo[1],x if x<48 else 96,7,hi[1],draw=0)
    else:
        for k in range(4): p=a+(b-a)*k/4; q=a+(b-a)*(k+1)/4; x=(p[0]+q[0])/2; B(0 if x<48 else x,0,min(p[1],q[1]),x if x<48 else 96,7,max(p[1],q[1]),draw=0)
for b in ((0,0,0,2.9,7,64),(93.1,0,0,96,7,64),(0,0,0,96,7,2.4),(0,0,61.7,96,7,64)): B(*b,draw=0)
# ================================================================ faces, light, chunks
SB=np.array([b[:6] for b in boxes],float); drawn=np.array([b[9] for b in boxes],bool); DB=SB[drawn]
def inside(p): return bool(np.any(np.all((DB[:,:3]+1e-4<p)&(p<DB[:,3:]-1e-4),1)))
def face(o,du,dv,lu,lv,n,tex,fit,tint,step,uvo):
    nu=max(1,round(lu/step)); nv=max(1,round(lv/step)); o,du,dv,n=[np.array(v,float) for v in (o,du,dv,n)]
    for i in range(nu):
        for j in range(nv):
            a,b,c,d=i*lu/nu,(i+1)*lu/nu,j*lv/nv,(j+1)*lv/nv; P=[o+du*a+dv*c,o+du*b+dv*c,o+du*b+dv*d,o+du*a+dv*d]; m=sum(P)/4
            if all(inside(p*.96+m*.04+n*.02) for p in P) and inside(m+n*.02): continue
            if fit: uv=[(a/lu,c/lv),(b/lu,c/lv),(b/lu,d/lv),(a/lu,d/lv)]
            else: uv=[((uvo[0]+x)/2,(uvo[1]+y)/2) for x,y in ((a,c),(b,c),(b,d),(a,d))]; su,sv=np.floor(uv[0]); uv=[(x-su,y-sv) for x,y in uv]
            quads.append((tex,P,uv,n,tint,0))
nq0=len(quads)
for b in boxes:
    x0,y0,z0,x1,y1,z1,t,fit,tint,dr,top,st=b
    if not dr: continue
    H=y1-y0; small=max(x1-x0,H,z1-z0)<2.5; st=9 if fit or small else st; tt=t if top is None else top; tc=tint if top is None else (1,1,1)
    face((x0,y0,z1),(1,0,0),(0,1,0),x1-x0,H,(0,0,1),t,fit,tint,st,(x0,y0)); face((x1,y0,z0),(-1,0,0),(0,1,0),x1-x0,H,(0,0,-1),t,fit,tint,st,(-x1,y0))
    face((x1,y0,z1),(0,0,-1),(0,1,0),z1-z0,H,(1,0,0),t,fit,tint,st,(-z1,y0)); face((x0,y0,z0),(0,0,1),(0,1,0),z1-z0,H,(-1,0,0),t,fit,tint,st,(z0,y0))
    face((x0,y1,z1),(1,0,0),(0,0,-1),x1-x0,z1-z0,(0,1,0),tt,fit,tc,st,(x0,-z1))
    if y0>.3: face((x0,y0,z0),(1,0,0),(0,0,1),x1-x0,z1-z0,(0,-1,0),t,fit,tint,st,(x0,z0))
# ground: snow outside, steel plates in the hold
def gr(x0,z0,x1,z1,t,step,tint):
    nx,nz=int(round((x1-x0)/step)),int(round((z1-z0)/step))
    for i in range(nx):
        for j in range(nz):
            a,b,c,d=x0+(x1-x0)*i/nx,x0+(x1-x0)*(i+1)/nx,z0+(z1-z0)*j/nz,z0+(z1-z0)*(j+1)/nz
            if t=='snow':
                q=np.array(((a+b)/2,(c+d)/2))
                if any(np.all(DB[:,0]<=max(a,2)) and False for _ in ()): continue
            k=2 if t=='snow' else 1; P=[(a,0,d),(b,0,d),(b,0,c),(a,0,c)]; uv=[(p[0]/2/k,-p[2]/2/k) for p in P]; f=np.floor(np.min(uv,0)); Q(t,P,[(u-f[0],v-f[1]) for u,v in uv],tint,(0,1,0))
gr(0,0,96,24,'snow',3,(1,1,1)); gr(0,40,96,64,'snow',3,(1,1,1)); gr(0,24,10,40,'snow',3.2,(1,1,1)); gr(70,24,96,40,'snow',3.2,(1,1,1)); gr(10,24,70,40,'metal',2.5,(.62,.66,.72))
print('boxes',len(SB),'quads',len(quads))
V=np.array([p for q in quads for p in q[1]]); N=np.array([q[3] for q in quads for _ in range(4)]); C=np.array([np.mean(q[1],0) for q in quads for _ in range(4)]); O=V*.94+C*.06+N*.05
lo,hi=SB[:,:3]*1.0,SB[:,3:]*1.0
def hit(o,d,tmax):
    out=np.zeros(len(o),bool); inv=1/np.where(np.abs(d)<1e-6,1e-6,d)
    for i in range(0,len(o),2000):
        a=(lo[None]-o[i:i+2000,None])*inv[i:i+2000,None]; b=(hi[None]-o[i:i+2000,None])*inv[i:i+2000,None]; n=np.minimum(a,b).max(2); f=np.maximum(a,b).min(2); tm=tmax if np.isscalar(tmax) else tmax[i:i+2000,None]
        out[i:i+2000]=((f>np.maximum(n,1e-3))&(n<tm)&(n>-1e-3)).any(1)   # a corner inside a hidden box still gets light
    return out
rng=np.random.RandomState(3); sun=np.array((-.50,.50,.62)); sun/=np.linalg.norm(sun); L=np.zeros((len(V),3)); nd=np.clip(N@sun,0,1); sh=np.zeros(len(V))
for i in range(5): d=sun+rng.normal(0,.03,3); sh+=~hit(O,np.repeat(d[None],len(V),0),60)
L+=(nd*sh/5)[:,None]*np.array((.62,.50,.42))
occ=np.zeros(len(V)); K=20
for i in range(K): d=rng.normal(size=(len(V),3)); d/=np.linalg.norm(d,axis=1)[:,None]; d+=N*1.02; d/=np.linalg.norm(d,axis=1)[:,None]; occ+=~hit(O,d,7.0)
L+=(.26+.74*occ/K)[:,None]*(np.array((.46,.56,.72))+np.clip(N[:,1:2],-.2,1)*.07)
warm,cool=(1.0,.78,.48),(.55,.85,1.0)
for p,c,rad in [((14,4.2,32),warm,9),((22,4.3,32),warm,10),((31,4.3,36),warm,9),((41,4.3,28),cool,8),((46,4.3,35),warm,9),((51.5,4.3,29),cool,8),((57,4.3,36),warm,8),((61,4.4,32),cool,10),((67,4.3,27.5),warm,9),((66,4.3,36.5),warm,8),((32,DK+2.9,32),warm,8),((42,DK+2.6,32),warm,7),((50,DK+2.6,32),warm,7),((12,DK+3,32),cool,7),((74.3,2.9,55.8),warm,7),((19.3,2.9,7.8),warm,7),((43,3,42.5),warm,6),((67.5,3,21.8),warm,6)]:
    d=np.array(p)-O; r=np.linalg.norm(d,axis=1); d/=r[:,None]; k=np.clip((d*N).sum(1),0,1)*np.clip(1-r/rad,0,1)**1.2; k*=~hit(O,d,r-.1); L+=k[:,None]*np.array(c)*1.05
tint=np.array([q[4] for q in quads for _ in range(4)]); gl=np.array([q[5] for q in quads for _ in range(4)])[:,None]; col=np.clip(np.maximum(L,gl)*tint,0,1)
CH=16; groups={}
for i,q in enumerate(quads): c=C[i*4]; groups.setdefault((int(np.clip(c[0],0,95)//CH),int(np.clip(c[2],0,63)//CH),q[0],int(c[1]>4.9)),[]).append(i)
vb=b''; chunks=[]; nvt=0
for (cx,cz,t,up),ids in sorted(groups.items(),key=lambda k:k[0][2]):
    first=nvt; mn=np.full(3,1e9); mx=-mn
    for i in ids:
        P=quads[i][1]; uv=quads[i][2]; s=[col[i*4+k].sum() for k in range(4)]; tri=(0,1,2,0,2,3) if abs(s[0]-s[2])<=abs(s[1]-s[3]) else (0,1,3,1,2,3)
        for t0 in (tri[:3],tri[3:]):
            if np.linalg.norm(np.cross(P[t0[1]]-P[t0[0]],P[t0[2]]-P[t0[0]]))<1e-5: continue
            for k in t0: cc=(np.clip(col[i*4+k],0,1)*255).astype(int); vb+=struct.pack('<5f4B',*P[k],uv[k][0],1-uv[k][1],*cc,255); nvt+=1
        mn=np.minimum(mn,np.min(P,0)); mx=np.maximum(mx,np.max(P,0))
    if nvt>first: chunks.append(struct.pack('<iii6f',t,first,nvt-first,*mn,*mx))
print('tris',nvt//3,'chunks',len(chunks))
open(sys.argv[1]+'/aurora.bin','wb').write(struct.pack('<iii',len(SB),len(chunks),nvt)+SB.astype('<f4').tobytes()+b''.join(chunks)+vb)
# the little map: 2 m cells. '#' ice, '.' snow, 'S' the ship
G=[]
for r in range(32):
    s=''
    for c in range(48):
        x,z=c*2+1,r*2+1; ship=XS<=x<=XB+Lb and abs(z-32)<=(8 if x<XB else hd(x)); edge=any(b[9]==0 and b[4]==7 and b[0]<=x<=b[3] and b[2]<=z<=b[5] for b in boxes); s+='S' if ship else '#' if edge else '.'
    G.append(s)
open(sys.argv[2],'w').write('// generated by tools/aurora.py\nstatic const char*const MAPA[32]={%s};\n'%','.join('"%s"'%r for r in G)); print('\n'.join(G))
