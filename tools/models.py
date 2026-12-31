# Original low-poly models for FIZZKEG, made from lathes and boxes. White parts are tinted by the game.
import numpy as np, struct, sys
M=[]; cur=None
Ld=np.array((.35,.85,.4)); Ld/=np.linalg.norm(Ld)
def new(n): global cur; cur=[]; M.append((n,cur))
def tri(P,Nn,uv,c):
    for p,n,t in zip(P,Nn,uv):
        s=.62+.38*max(-.6,float(np.dot(n,Ld))); cur.append((*p,*t,*[int(min(255,max(0,255*s*k))) for k in c],255))
def lathe(prof,n=12,at=(0,0,0),sc=(1,1,1),c=(1,1,1),axis='y',uv=0):
    at=np.array(at,float); sc=np.array(sc,float); prof=np.array(prof,float); R=[]
    for i,(r,y) in enumerate(prof):
        a=prof[max(0,i-1)]; b=prof[min(len(prof)-1,i+1)]; d=b-a; nn=np.array((d[1],-d[0])); nn/=np.linalg.norm(nn)+1e-9; row=[]
        for k in range(n):
            t=2*np.pi*k/n; ca,sa=np.sin(t),np.cos(t); p=np.array((r*ca,y,r*sa)); q=np.array((nn[0]*ca,nn[1],nn[0]*sa))
            if axis=='z': p=np.array((p[0],p[2],-p[1])); q=np.array((q[0],q[2],-q[1]))
            if axis=='x': p=np.array((p[1],p[2],p[0])); q=np.array((q[1],q[2],q[0]))
            q=q/sc; q/=np.linalg.norm(q)+1e-9; row.append((p*sc+at,q))
        R.append(row)
    for i in range(len(R)-1):
        for k in range(n):
            a,b,cc,d=R[i][k],R[i][(k+1)%n],R[i+1][(k+1)%n],R[i+1][k]
            U=[(uv*k/n,uv*prof[i][1]*.8),(uv*(k+1)/n,uv*prof[i][1]*.8),(uv*(k+1)/n,uv*prof[i+1][1]*.8),(uv*k/n,uv*prof[i+1][1]*.8)]
            if prof[i][0]>1e-6: tri((a[0],b[0],cc[0]),(a[1],b[1],cc[1]),U[:3],c)
            if prof[i+1][0]>1e-6: tri((a[0],cc[0],d[0]),(a[1],cc[1],d[1]),(U[0],U[2],U[3]),c)
def ball(r,at=(0,0,0),sc=(1,1,1),c=(1,1,1),n=10,m=6): lathe([(r*np.sin(np.pi*i/m),-r*np.cos(np.pi*i/m)) for i in range(m+1)],n,at,sc,c)
def box(x0,y0,z0,x1,y1,z1,c=(1,1,1)):
    p=lambda i:np.array((x1 if i&1 else x0,y1 if i&2 else y0,z1 if i&4 else z0),float)
    for q,n in (((4,5,7,6),(0,0,1)),((1,0,2,3),(0,0,-1)),((5,1,3,7),(1,0,0)),((0,4,6,2),(-1,0,0)),((6,7,3,2),(0,1,0)),((0,1,5,4),(0,-1,0))):
        n=np.array(n,float); P=[p(i) for i in q]; tri(P[:3],[n]*3,((0,0),)*3,c); tri([P[0],P[2],P[3]],[n]*3,((0,0),)*3,c)
def tube(z0,z1,r,y=0,x=0,c=(1,1,1),n=8): # along -z, z0 near, z1 far (both as forward distance)
    lathe([(0,z0),(r,z0),(r,z1),(0,z1)],n,(x,y,0),(1,1,1),c,'z')
def ext(poly,hw,c=(1,1,1),x=0,taper=1.0):
    """convex side view (forward, up) given thickness 2*hw; taper narrows the top points"""
    poly=[np.array(p,float) for p in poly]; ym=min(p[1] for p in poly); yM=max(p[1] for p in poly); m=sum(poly)/len(poly)
    pt=lambda p,s:np.array((x+s*hw*(1+(taper-1)*(p[1]-ym)/(yM-ym+1e-9)),p[1],-p[0])); n=len(poly)
    def put(P,nn):
        if np.dot(np.cross(P[1]-P[0],P[2]-P[0]),nn)<0: P=[P[0],P[2],P[1]]
        tri(P,[nn]*3,((0,0),)*3,c)
    for s in (1,-1):
        for i in range(1,n-1): put([pt(poly[0],s),pt(poly[i],s),pt(poly[i+1],s)],np.array((s,0,0.)))
    for i in range(n):
        a,b=poly[i],poly[(i+1)%n]; e=b-a; q=np.array((e[1],-e[0])); q/=np.linalg.norm(q)+1e-9
        if np.dot(q,(a+b)/2-m)<0: q=-q
        nn=np.array((0,q[1],-q[0])); put([pt(a,1),pt(b,1),pt(b,-1)],nn); put([pt(a,1),pt(b,-1),pt(a,-1)],nn)
_ext=ext; PAINT={}
def ext(poly,hw,*a,**k): # remembers the big flat parts of a gun: those take a skin
    n=len(cur); _ext(poly,hw,*a,**k); q=np.array(poly,float); w=q.max(0)-q.min(0)
    if np.hypot(*w)>.105 and w.min()>.018 and hw>.0125: PAINT.setdefault(M[-1][0],[]).append((n,len(cur)))
def bar(f0,y0,f1,y1,hw,c,x=0): ext([(f0,y0),(f1,y0),(f1,y1),(f0,y1)],hw,c,x)
# ---- character parts: origin at the feet, facing -z
HR=.31; HY=1.30
new('HEAD'); ball(HR,(0,HY,0),(1,1.0,.97),n=16,m=10)
new('BODY'); lathe([(0,.27),(.235,.27),(.262,.32),(.25,.5),(.205,.74),(.15,.95),(.09,1.01),(0,1.02)],14,uv=2)
new('SCARF'); lathe([(.10,.885),(.185,.885),(.215,.935),(.19,.99),(.10,1.0)],12) # bandana around the neck, in the player's own colour
for s in (-1,1): # it hangs down in front and on the back, so team mates see it from every side
    f=.305 if s<0 else .315; P_=[(-.17,.94,s*.17),(.17,.94,s*.17),(-.115,.83,s*f),(.115,.83,s*f),(0,.665,s*(f+.004))]
    for a,b,c in ((0,1,3),(0,3,2),(2,3,4)):
        t=[np.array(P_[k]) for k in (a,b,c)]; t=t if s>0 else t[::-1]; q=np.cross(t[1]-t[0],t[2]-t[0]); q=q/np.linalg.norm(q); k=.80 if c==4 else .93; tri(t,[q]*3,[(0,0)]*3,(k,k,k))
new('VEST'); V=(1,1,1); P1=(.82,.82,.82); lathe([(.225,.50),(.262,.51),(.232,.80),(.20,.83)],14,(0,0,0),(1.0,1,1.06)) # plate carrier, webbing, pouches
for sx in (-1,1): ext([(-.17,.80),(.17,.80),(.13,.94),(-.13,.94)],.028,V,sx*.115)
for px in (-.115,0,.115): ext([(.235,.51),(.325,.51),(.315,.665),(.235,.665)],.046,P1,px); ext([(.235,.635),(.333,.635),(.325,.69),(.235,.69)],.049,V,px)
ext([(.20,.72),(.275,.72),(.265,.80),(.20,.80)],.05,P1,-.06); ext([(-.33,.52),(-.22,.52),(-.20,.80),(-.29,.80)],.13,P1); ext([(-.02,.72),(.045,.72),(.045,.90),(-.02,.90)],.022,(.4,.4,.42),.215); ext([(.0,.90),(.02,.90),(.02,1.06),(.0,1.06)],.005,(.4,.4,.42),.215)
lathe([(.255,.40),(.274,.41),(.27,.47),(.25,.48)],14,(0,0,0),(1,1,1),(.55,.55,.55)); ext([(.25,.41),(.29,.41),(.29,.47),(.25,.47)],.035,(1.3,1.2,.9))
new('LEG'); lathe([(.08,.13),(.092,.17),(.083,.33),(0,.33)],9,(0,0,-.015),(1,1,1.2),uv=1)
new('BOOT'); lathe([(0,0),(.10,0),(.105,.025),(.10,.05),(.088,.10),(.09,.17),(.07,.175)],10,(0,0,-.022),(1,1,1.42))
new('HAND'); ball(.082,n=9,m=6)
def patch(n,a,y0,y1,cells,k=1.012,K=8,J=4):
    new(n)
    def pt(u,v):
        th=(u-.5)*2*a; ph=y0+(y1-y0)*v; r=HR*k; return np.array((-r*np.sin(th)*np.cos(ph)*-1*-1,HY+r*np.sin(ph),-r*np.cos(th)*np.cos(ph)*.97))
    for i in range(K):
        for j in range(J):
            us=[i/K,(i+1)/K]; vs=[j/J,(j+1)/J]; Q=[(us[1],vs[0]),(us[0],vs[0]),(us[0],vs[1]),(us[1],vs[1])]
            # seen from the front (-z), +x is on the viewer's left
            P=[pt(*q) for q in Q]; nn=[(p-np.array((0,HY,0)))/HR for p in P]; uv=[(q[0]*cells[0],(1-q[1])*cells[1]) for q in Q]
            tri((P[0],P[2],P[1]),(nn[0],nn[2],nn[1]),(uv[0],uv[2],uv[1]),(1.2,)*3); tri((P[0],P[3],P[2]),(nn[0],nn[3],nn[2]),(uv[0],uv[3],uv[2]),(1.2,)*3)
patch('EYES',1.0,-.30,.56,(.25,.125),1.0165); patch('MOUTH',.55,-1.0,-.18,(.125,.125),1.021); patch('NOSE',.54,-.60,.38,(.125,.125),1.028)
# head toppers
new('TOP1'); lathe([(.318,1.36),(.332,1.38),(.332,1.45),(.312,1.46),(.27,1.56),(.16,1.645),(0,1.67)],14) # watch cap
new('TOP2'); [ball(.13,(x,1.58+y,z),(1,1,1),n=8,m=5) for x,y,z in ((0,.05,0),(.16,-.03,.02),(-.16,-.03,.02),(0,-.02,.17),(.09,0,-.13),(-.09,0,-.13),(.2,-.14,.12),(-.2,-.14,.12),(0,-.16,.25))] # curls
new('TOP3'); lathe([(.322,1.38),(.31,1.47),(.22,1.59),(0,1.63)],14); lathe([(0,1.40),(.2,1.40),(.19,1.43),(0,1.43)],10,(0,0,-.30),(1,1,1.05)) # cap
new('TOP4'); lathe([(.318,1.30),(.325,1.40),(.29,1.52),(.17,1.62),(0,1.645)],14,(0,0,.035),(1.02,1,1)); ball(.16,(.25,1.18,.12),(.8,1.3,1),n=8,m=5); ball(.16,(-.25,1.18,.12),(.8,1.3,1),n=8,m=5); ball(.17,(0,1.2,.22),(1.3,1.3,.7),n=8,m=5) # bob
new('TOP5'); lathe([(.29,-.025),(.33,-.025),(.33,.025),(.29,.025)],16,(0,1.32,0),(1,1,1),(.45,.45,.48),'z') # headset with a mic
for sx in (-1,1): lathe([(0,-.035),(.095,-.035),(.105,0),(.095,.035),(0,.035)],10,(sx*.325,1.3,0),(1,1,1),(.9,.9,.9),'x')
ext([(.02,1.19),(.05,1.18),(.25,1.10),(.24,1.115)],.008,(.3,.3,.32),.30)
new('TOP6'); lathe([(.42,1.38),(.43,1.40),(.30,1.44),(.24,1.62),(0,1.64)],14); lathe([(.29,1.44),(.302,1.45),(.285,1.50),(.27,1.50)],14,(0,0,0),(1,1,1),(.35,.35,.38)) # bucket hat
new('TOP7'); lathe([(.345,1.36),(.362,1.38),(.362,1.42),(.352,1.50),(.30,1.61),(.18,1.69),(0,1.715)],16,(0,0,.015),(1,1,1.05)) # helmet with mount, rails and strap
ext([(.315,1.47),(.375,1.47),(.355,1.55),(.30,1.55)],.05,(.45,.45,.47)); 
for sx in (-1,1): ext([(-.14,1.40),(.12,1.40),(.10,1.45),(-.12,1.45)],.012,(.45,.45,.47),sx*.365); ext([(-.01,1.03),(.025,1.03),(.03,1.38),(-.03,1.38)],.006,(.35,.33,.30),sx*.318)
# ---- hair: a shell grown over the head from a hairline. th 0 is the front, pi the back.
def sph(th,ph,r): return np.array((r*np.sin(th)*np.cos(ph),HY+r*np.sin(ph),-r*np.cos(th)*np.cos(ph)*.97))
def shell(low,rad,post=None,K=20,J=5,hi=np.pi/2,c=(1,1,1)):
    def pt(i,j):
        th=2*np.pi*i/K; th=th-2*np.pi if th>np.pi else th; lo=low(th); ph=lo+(hi-lo)*j/J; p=sph(th,ph,HR*rad(th,ph,j/J)); return post(p) if post else p
    G=[[pt(i%K,j) for i in range(K+1)] for j in range(J+1)]; C=np.array((0,HY,0))
    for j in range(J):
        for i in range(K):
            for t in ((G[j][i],G[j][i+1],G[j+1][i+1]),(G[j][i],G[j+1][i+1],G[j+1][i])):
                n=np.cross(t[1]-t[0],t[2]-t[0]); l=np.linalg.norm(n)
                if l<1e-9: continue
                n/=l; m=(t[0]+t[1]+t[2])/3-C; P=t
                if np.dot(n,m)<0: n=-n; P=(t[0],t[2],t[1])
                m/=np.linalg.norm(m); tri(P,[(lambda q:n*.2+.8*q/np.linalg.norm(q))(p-C) for p in P],((0,0),)*3,c)
def line(front=.58,side=.02,back=-.55): # hairline height by direction
    return lambda th:(front if abs(th)<.75 else front+(side-front)*(abs(th)-.75)/.45 if abs(th)<1.2 else side+(back-side)*min(1,(abs(th)-1.2)/.8))
edge=lambda v:min(1,v*3.2)
def spike(th,ph,r0,h,w): # a cone that stands on the head
    c=sph(th,ph,HR*r0); d=(c-np.array((0,HY,0))); d/=np.linalg.norm(d); u=np.cross(d,(1,.1,0)); u/=np.linalg.norm(u); v=np.cross(d,u); tip=c+d*h
    for k in range(5):
        a,b=2*np.pi*k/5,2*np.pi*(k+1)/5; p=c+(u*np.cos(a)+v*np.sin(a))*w; q=c+(u*np.cos(b)+v*np.sin(b))*w; n=np.cross(q-p,tip-p); n/=np.linalg.norm(n); P=(p,q,tip)
        if np.dot(n,(p+q)/2-c)<0: n=-n; P=(p,tip,q)
        tri(P,[n]*3,((0,0),)*3,(1,1,1))
new('TOP8'); shell(line(),lambda th,ph,v:1.02+.05*edge(v)) # crew cut
new('TOP9'); shell(line(.52),lambda th,ph,v:1.02+(.09+.06*np.sin(th+.9)*np.cos(ph))*edge(v)-(.05 if abs(th-.9)<.17 and v<.95 else 0),K=24) # side part
new('TOP10'); shell(line(),lambda th,ph,v:1.02+.05*edge(v)); [spike(th,ph,1.03,h,.05) for th,ph,h in ((-.45,.75,.13),(0,.72,.15),(.45,.75,.13),(-.9,.95,.13),(.9,.95,.13),(0,1.1,.16),(-1.9,.9,.12),(1.9,.9,.12),(3.1,.9,.12),(3.1,1.35,.15),(-2.5,.5,.10),(2.5,.5,.10))] # spikes
new('TOP11'); shell(line(.56),lambda th,ph,v:1.03+(.04+.34*max(0,np.sin(ph))**2)*edge(v),lambda p:np.array((p[0]*(1.0 if p[1]<1.5 else 1.08),min(p[1],1.655),p[2]))) # flat top
new('TOP12'); shell(line(.66,.05,-.75),lambda th,ph,v:1.02+(.05+.10*(1-np.cos(th))/2+.03*np.cos(th*9)*np.cos(ph))*edge(v),K=30) # slicked back
new('TOP13'); shell(line(.56,-.05,-.6),lambda th,ph,v:1.03+(.20+.02*np.sin(th*7+ph*9))*min(1,v*5+.25),K=22,J=6) # afro
new('TOP14'); shell(line(.75,.25,-.3),lambda th,ph,v:1.012+.012*edge(v),c=(.55,.55,.55)); [spike(0 if a<np.pi/2 else np.pi,a if a<np.pi/2 else np.pi-a,1.0,.17,.075) for a in np.linspace(.78,3.3,15)] # mohawk
# chicken hat: a round knitted hen. TOP15 takes the colour, HENBITS stay as they are
new('TOP15'); lathe([(.318,1.37),(.35,1.39),(.35,1.44),(.335,1.46),(.355,1.52),(.33,1.64),(.24,1.75),(.12,1.81),(0,1.825)],16)
for sx in (-1,1): ball(.10,(sx*.345,1.55,.05),(.35,.8,1.25),(.93,.93,.93),8,5)
for k in (-1,0,1): ball(.075,(k*.065,1.66+(.03 if k==0 else 0),.34),(.55,1.5,.6),(.93,.93,.93),7,5)
new('TOP16'); shell(line(.56,.08,-.35),lambda th,ph,v:1.02+(.055+.015*np.cos(th*8)*np.cos(ph))*edge(v),K=26) # ponytail
lathe([(.035,-.02),(.052,0),(.035,.02)],8,(0,1.47,.335),(1,1,1),(.35,.35,.38),'z')
def tail(S,K=9): # one smooth swept shape through (height, depth, radius)
    C=np.array(S,float); R=[]
    for i,(y,z,q) in enumerate(C):
        t=C[min(i+1,len(C)-1),:2]-C[max(i-1,0),:2]; t/=np.hypot(*t); o=np.array((0,-t[1],t[0])) # across the sweep, in the y-z plane
        R.append([(np.array((0,y,z))+q*(np.cos(a)*np.array((1.,0,0))+np.sin(a)*o),np.cos(a)*np.array((1.,0,0))+np.sin(a)*o) for a in np.arange(K)*2*np.pi/K])
    for i in range(len(R)-1):
        for k in range(K):
            A,B,D,E=R[i][k],R[i][(k+1)%K],R[i+1][(k+1)%K],R[i+1][k]
            for T in ((A,B,D),(A,D,E)):
                if np.dot(np.cross(T[1][0]-T[0][0],T[2][0]-T[0][0]),T[0][1]+T[1][1]+T[2][1])<0: T=(T[0],T[2],T[1])
                tri([p[0] for p in T],[p[1] for p in T],[(0,0)]*3,(1,1,1))
tail(((1.475,.30,.045),(1.50,.36,.062),(1.485,.42,.082),(1.42,.468,.092),(1.33,.488,.090),(1.23,.485,.078),(1.14,.468,.058),(1.07,.445,.034),(1.03,.43,.002)))
new('HENBITS'); [ball(r,(0,y,z),(.5,1.1,1),(.86,.16,.13),8,5) for r,y,z in ((.065,1.80,-.13),(.08,1.86,-.02),(.065,1.84,.09))]
lathe([(.055,0),(.04,.05),(0,.12)],8,(0,1.565,-.345),(1.1,.8,1),(.96,.62,.14),'z'); [ball(.03,(x,1.49,-.385),(.8,1.4,.7),(.86,.16,.13),7,4) for x in (-.022,.022)]; [ball(.027,(x,1.63,-.325),(1,1,.6),(.08,.07,.09),7,4) for x in (-.12,.12)]
patch('IRIS',1.0,-.30,.56,(.25,.125),1.0225); patch('BEARD',1.5,-1.25,.15,(.25,.5),1.012,22,10)
new('BUSH'); ball(.17,(0,.995,-.165),(1.15,.78,.80),n=12,m=7); ball(.09,(0,.90,-.20),(1.0,1.0,.8),n=8,m=5) # the bushy part of a big beard
# ---- glasses: G parts take the colour, L parts are dark lenses
EX=.118; GF=.336
def strut(p,q,t=.006,c=(1,1,1)): # thin beam between two points
    p,q=np.array(p,float),np.array(q,float); d=(q-p)/np.linalg.norm(q-p); u=np.cross(d,(0,1,0)); u=u/np.linalg.norm(u) if np.linalg.norm(u)>1e-3 else np.array((1.,0,0)); v=np.cross(u,d)
    for a,b in ((u,v),(v,-u),(-u,-v),(-v,u)):
        P=[p+(a-b)*t,p+(a+b)*t,q+(a+b)*t,q+(a-b)*t]
        if np.dot(np.cross(P[1]-P[0],P[2]-P[0]),a)<0: P=P[::-1]
        tri(P[:3],[a]*3,((0,0),)*3,c); tri([P[0],P[2],P[3]],[a]*3,((0,0),)*3,c)
def ringz(x,y,r,w,sx=1,sy=1): lathe([(r-w,0),(r,0),(r,.016),(r-w,.016),(r-w,0)],14,(x,y,-GF),(sx,sy,1),(1,1,1),'z')
def rimsq(x,y,w,h,t): bar(GF,y+h-t,GF+.016,y+h,w,(1,1,1),x); bar(GF,y-h,GF+.016,y-h+t,w,(1,1,1),x); [bar(GF,y-h,GF+.016,y+h,t/2,(1,1,1),x+s*(w-t/2)) for s in (-1,1)]
def arms(y,w=.212):
    for sx in (-1,1): strut((sx*w,y,-GF-.004),(sx*.322,y,-.10)); strut((sx*.322,y,-.10),(sx*.326,y-.004,.05)); strut((sx*.326,y-.004,.05),(sx*.318,y-.06,.10))
new('G1'); [ringz(sx*EX,1.30,.100,.014) for sx in (-1,1)]; bar(GF,1.31,GF+.014,1.322,.02,(1,1,1)); arms(1.31) # round
new('G2'); [rimsq(sx*EX,1.295,.100,.075,.017) for sx in (-1,1)]; bar(GF,1.31,GF+.014,1.325,.02,(1,1,1)); arms(1.335) # square
new('G3'); [rimsq(sx*EX,1.295,.108,.078,.02) for sx in (-1,1)]; bar(GF,1.32,GF+.016,1.345,.02,(1,1,1)); arms(1.345,.22) # sunglasses
new('G4'); [ringz(sx*EX,1.285,.104,.010,1.0,.95) for sx in (-1,1)]; bar(GF,1.355,GF+.01,1.364,.06,(1,1,1)); bar(GF,1.31,GF+.01,1.318,.02,(1,1,1)); arms(1.335) # wire-frame shades
new('G5'); lathe([(.322,-.022),(.334,-.022),(.334,.022),(.322,.022)],18,(0,1.31,.0)); patch('L5',1.0,-.26,.27,(0,0),1.13) # sport visor
s_=(.13,.14,.17); s2=(.42,.47,.55)
new('L3'); [bar(GF+.003,1.222,GF+.011,1.37,.096,s_,sx*EX) for sx in (-1,1)]; [ext([(GF+.0115,1.27),(GF+.0125,1.27),(GF+.0125,1.35),(GF+.0115,1.35)],.012,s2,sx*EX-.04) for sx in (-1,1)]
new('L4'); [lathe([(0,.004),(.097,.004),(.097,.010),(0,.010)],14,(sx*EX,1.285,-GF),(1.03,.95,1),s_,'z') for sx in (-1,1)]; [ext([(GF+.0105,1.27),(GF+.0115,1.27),(GF+.0115,1.33),(GF+.0105,1.33)],.010,s2,sx*EX-.035) for sx in (-1,1)]
# ---- face masks, all tinted. uv lets the camo pattern show when chosen
def region(keep,k,K=26,J=14,p0=-1.25,p1=1.5,uv=2.2):
    for i in range(K):
        for j in range(J):
            t0,t1=-np.pi+2*np.pi*i/K,-np.pi+2*np.pi*(i+1)/K; a0,a1=p0+(p1-p0)*j/J,p0+(p1-p0)*(j+1)/J
            if not keep((t0+t1)/2,(a0+a1)/2): continue
            Q=[(t0,a0),(t1,a0),(t1,a1),(t0,a1)]; P=[sph(t,a,HR*k) for t,a in Q]; N_=[(p-np.array((0,HY,0)))/HR for p in P]; U=[(t*uv/3,a*uv/2) for t,a in Q]
            for q in ((0,1,2),(0,2,3)): tri([P[x] for x in q],[N_[x] for x in q],[U[x] for x in q],(1,1,1))
new('F1'); region(lambda t,a:abs(t)<1.15 and a<-.10-.10*max(0,abs(t)-.6),1.035,30,14,-1.2,-.10) # cloth mask with ear loops
for sx in (-1,1):
    e=(sx*.325,1.30,.03)
    for ph in (-.22,-.62): strut(sph(sx*1.14,ph,HR*1.035),e,.004,(.9,.9,.9))
new('F2'); region(lambda t,a:a<-.10-.16*max(0,abs(t)-1),1.045,30,14,-1.2,-.10); ext([(.17,.98),(.262,1.02),(.225,1.10),(.18,1.10)],.12,(1,1,1),0,1.25); ext([(.18,.90),(.215,.90),(.275,1.02),(.20,1.0)],.07,(1,1,1),0,2.0); [ext([(-.44,1.02+s*.03),(-.40,1.0+s*.03),(-.30,1.22),(-.31,1.25)],.025,(.9,.9,.9),s*.045) for s in (-1,1)] # bandana
new('F3'); region(lambda t,a:not(abs(t)<.82 and -.20<a<.44),1.04,32,18,-1.25,1.571) # balaclava
new('F4'); region(lambda t,a:abs(t)<.62 and a<-.14,1.05,30,10,-1.0,-.14); lathe([(0,0),(.05,0),(.055,.02),(.05,.05),(0,.055)],10,(0,1.165,-.29),(1,1,1),(.35,.35,.38),'z') # filter mask
for sx in (-1,1): lathe([(0,0),(.055,0),(.06,.015),(.06,.05),(.05,.06),(0,.06)],10,(sx*.165,1.14,-.225),(1,1,1),(.45,.45,.48),'z'); bar(-.32,1.225,.24,1.243,.005,(.3,.3,.33),sx*.327)
# ---- guns: grip at the origin, barrel toward -z; WEAPON order matches the game
D=(.24,.25,.29); S=(.62,.65,.70); O=(.93,.50,.22); W=(.66,.44,.26); Te=(.18,.55,.56); Cr=(.95,.88,.72); Rr=(.80,.26,.20)
new('W0'); tube(-.05,.30,.022,0,c=S); box(-.055,-.05,-.40,.055,.05,-.30,S); box(-.055,-.02,-.47,-.02,.02,-.40,S); box(.02,-.02,-.47,.055,.02,-.40,S); tube(-.09,.10,.032,0,c=Rr) # spanner
BK=(.17,.175,.19); GM=(.27,.28,.31); ST=(.46,.47,.50); TN=(.66,.56,.41); OD=(.38,.41,.28); WD=(.50,.31,.17); WL=(.60,.39,.22)
def sight(f,y,c=BK): bar(f-.012,y,f+.012,y+.022,.005,c)
def guard(f,y,c): bar(f-.005,y-.042,f+.055,y-.036,.007,c); bar(f+.05,y-.042,f+.056,y,.007,c); bar(f+.018,y-.03,f+.024,y,.004,GM)
def rail(f0,f1,y,c=BK):
    n=int((f1-f0)/.035)
    for i in range(n): bar(f0+i*.035,y,f0+i*.035+.02,y+.01,.014,c)
def grip(c,f=0,y=0,l=.125): ext([(f-.03,y+.005),(f+.03,y+.005),(f+.005,y-l),(f-.055,y-l)],.019,c)
def slots(f0,f1,y,hw,c):
    n=int((f1-f0)/.045)
    for i in range(n):
        for sx in (-1,1): bar(f0+i*.045,y-.007,f0+i*.045+.026,y+.007,.002,c,sx*hw)
new('W1'); ext([(-.055,.024),(.225,.024),(.225,.055),(.215,.068),(-.055,.068)],.0205,GM,taper=.86); bar(-.045,.0,.205,.025,.0175,BK); grip(BK); guard(.03,.002,BK) # Pip: compact service pistol
for i in range(5): [bar(-.046+i*.011,.03,-.041+i*.011,.062,.0215,BK) for _ in (0,)]
bar(.055,.045,.10,.069,.0208,ST); tube(.22,.232,.010,.045,c=BK); sight(.20,.066); sight(-.04,.066); bar(-.052,-.135,.004,-.122,.021,GM)
new('W2'); ext([(.10,.022),(.36,.028),(.36,.072),(.10,.078)],.0165,ST); bar(.12,.078,.35,.088,.007,ST); tube(.355,.368,.013,.05,c=BK); lathe([(0,-.04),(.040,-.04),(.043,-.03),(.043,.03),(.036,.04),(0,.04)],10,(0,.045,-.055),(1,1,1),GM,'z') # Thumper: big revolver
ext([(-.06,.0),(.11,.0),(.11,.02),(-.05,.03)],.017,ST); bar(-.045,.085,.105,.10,.012,ST); bar(-.05,.02,-.0,.095,.017,ST); ext([(-.05,.09),(-.065,.12),(-.08,.115),(-.06,.075)],.007,BK); ext([(-.05,.015),(.01,.005),(-.015,-.075),(-.04,-.15),(-.095,-.14),(-.08,-.05)],.021,WD); guard(.035,.002,ST); sight(.335,.086)
new('W3'); ext([(-.10,-.01),(.22,-.01),(.22,.06),(.20,.07),(-.10,.07)],.026,BK,taper=.85); bar(.22,.0,.31,.055,.022,GM); slots(.10,.21,.045,.026,GM); tube(.31,.37,.011,.032,c=ST); tube(.355,.42,.017,.032,c=BK); grip(BK,-.01); guard(.03,-.01,BK) # Zipper: compact SMG
ext([(.085,-.01),(.135,-.01),(.125,-.20),(.08,-.20)],.0145,GM); ext([(.235,.0),(.27,.0),(.265,-.085),(.235,-.085)],.015,BK); bar(-.30,.045,-.10,.057,.007,ST); bar(-.30,-.0,-.10,.010,.007,ST); ext([(-.32,-.06),(-.295,-.06),(-.295,.062),(-.32,.062)],.016,BK); rail(-.08,.20,.068); bar(-.01,.078,.05,.115,.016,GM); bar(.045,.083,.052,.11,.012,(.55,.25,.2))
new('W4'); tube(.14,.63,.0145,.052,c=GM); tube(.14,.57,.0125,.020,c=BK); lathe([(.024,-.075),(.027,-.07),(.027,.07),(.024,.075)],8,(0,.022,-.33),(1,1,1),WD,'z'); [lathe([(.0285,-.004),(.0285,.004)],8,(0,.022,-.275-k*.022),(1,1,1),(.32,.19,.10),'z') for k in range(6)] # Barndoor: pump shotgun
ext([(-.09,-.012),(.17,-.012),(.17,.068),(-.05,.068),(-.09,.045)],.024,GM); bar(.02,.028,.10,.052,.0246,ST); guard(.0,-.012,BK); ext([(-.09,.045),(-.07,-.012),(-.13,-.05),(-.38,-.105),(-.39,.015),(-.15,.03)],.0195,WD); bar(-.40,-.106,-.385,.016,.02,BK); bar(.54,.0,.56,.055,.010,BK); sight(.61,.064,ST); [ext([(-.02+k*.03,.012),(.0+k*.03,.012),(.0+k*.03,.058),(-.02+k*.03,.058)],.006,(.62,.18,.14),-.030) for k in range(3)]
new('W5'); ext([(-.12,-.012),(.20,-.012),(.20,.058),(.17,.072),(-.10,.072),(-.12,.05)],.023,GM,taper=.8); ext([(.20,-.004),(.42,.004),(.42,.040),(.20,.046)],.0235,WL); ext([(.21,.052),(.40,.052),(.40,.078),(.21,.080)],.0185,WL); slots(.23,.40,.028,.0238,(.36,.22,.12)) # Clatter: wood and steel rifle
tube(.40,.62,.0105,.030,c=GM); tube(.40,.50,.010,.064,c=GM); bar(.49,.02,.515,.075,.010,BK); tube(.60,.665,.0155,.030,c=BK); ext([(.575,.03),(.595,.03),(.59,.095),(.58,.095)],.005,BK); grip(WD,-.02,-.005,.12); guard(.02,-.012,BK)
ext([(.085,-.01),(.15,-.01),(.165,-.085),(.105,-.095)],.0145,BK); ext([(.105,-.093),(.165,-.083),(.205,-.165),(.15,-.19)],.0145,BK); bar(.10,.02,.16,.05,.0235,BK); bar(.02,.06,.05,.07,.034,ST,.006); ext([(-.12,.05),(-.12,-.008),(-.36,-.075),(-.38,.035)],.018,WL); bar(-.392,-.077,-.376,.037,.019,BK); sight(.17,.072)
new('W6'); ext([(-.10,-.005),(.18,-.005),(.18,.07),(-.10,.07)],.022,BK,taper=.9); ext([(.18,.0),(.43,.004),(.43,.066),(.18,.07)],.0245,TN,taper=.82); slots(.20,.42,.034,.0245,(.36,.30,.21)); tube(.43,.60,.011,.036,c=GM); tube(.585,.67,.017,.036,c=BK); rail(-.09,.42,.069) # Steady: modern carbine with an optic
grip(TN,-.02,-.004,.12); guard(.02,-.005,BK); ext([(.075,-.004),(.135,-.004),(.15,-.10),(.165,-.17),(.105,-.18),(.09,-.10)],.0145,TN); bar(.06,-.03,.145,.0,.0185,BK); tube(-.24,-.10,.0145,.04,c=GM); ext([(-.33,-.07),(-.31,-.07),(-.16,.005),(-.16,.066),(-.33,.066)],.0185,TN); bar(-.345,-.072,-.328,.068,.0195,BK)
bar(-.03,.078,.055,.092,.013,GM); tube(-.05,.075,.0215,.112,c=BK); tube(.07,.078,.0165,.112,c=(.35,.55,.62)); ext([(.30,.0),(.335,.0),(.32,-.075),(.295,-.075)],.013,BK); ext([(.39,.079),(.40,.079),(.40,.105),(.39,.105)],.004,BK)
new('W7'); tube(.20,.86,.0135,.035,c=GM); tube(.84,.95,.0205,.035,c=BK); [bar(.86+k*.03,.030,.875+k*.03,.040,.0212,ST) for k in range(3)]; ext([(-.10,-.02),(.42,-.004),(.42,.024),(.20,.034),(-.10,.04)],.0235,OD); tube(-.10,.21,.0185,.040,c=GM) # Stork: bolt action long rifle
ext([(-.10,.04),(-.06,-.02),(-.10,-.115),(-.15,-.115),(-.16,.02)],.0195,OD); ext([(-.15,.03),(-.155,-.03),(-.39,-.085),(-.40,.045),(-.32,.06)],.0205,OD); bar(-.415,-.087,-.398,.047,.021,BK); ext([(-.31,.055),(-.19,.045),(-.19,.07),(-.31,.075)],.016,BK); ext([(.06,-.015),(.13,-.012),(.125,-.085),(.055,-.085)],.0155,BK); guard(-.05,-.018,BK)
bar(-.055,.035,-.04,.047,.045,ST,.02); lathe([(0,-.014),(.012,-.008),(.012,.008),(0,.014)],7,(.068,.034,.048),(1,1,1),BK); [bar(f,.052,f+.02,.085,.012,BK) for f in (-.03,.11)]; tube(-.08,.17,.0165,.103,c=BK); tube(-.13,-.07,.0235,.103,c=BK); tube(.15,.245,.028,.103,c=BK); tube(.242,.25,.0225,.103,c=(.30,.42,.60)); lathe([(0,.018),(.012,.018),(.012,.036),(0,.036)],8,(0,.103,-.045),(1,1,1),GM)
for sx in (-1,1): ext([(.30,-.012),(.315,-.022),(.10,-.034),(.10,-.022)],.005,GM,sx*.022)
new('W8'); lathe([(0,-.075),(.045,-.075),(.05,-.06),(.05,.06),(.045,.075),(0,.075)],10,c=(.36,.40,.26)); lathe([(.051,.03),(.051,.045)],10,c=(.85,.70,.25)); box(-.015,.07,-.015,.015,.10,.03,S) # Popper
new('W9'); lathe([(0,-.09),(.04,-.09),(.04,.08),(.02,.11),(0,.11)],10,c=(.75,.78,.8)); lathe([(.042,-.03),(.042,.03)],10,c=Te) # Fogger
new('W10'); ball(.055,(0,.02,0),c=(1,.95,.6)); lathe([(0,-.09),(.03,-.09),(.035,-.03)],8,c=S) # Glint
new('KEG') # the bomb: a field case with three charge tubes, straps, a timer panel and an aerial
bar(-.13,.0,.13,.06,.24,(.26,.28,.22)); bar(-.115,.06,.115,.09,.225,(.33,.35,.27))
for f in (-.07,0,.07): lathe([(0,-.20),(.044,-.20),(.048,-.185),(.048,.185),(.044,.20),(0,.20)],10,(0,.13,-f),(1,1,1),(.62,.24,.17),'x')
for x in (-.135,.135): bar(-.125,.06,.125,.19,.016,(.16,.16,.17),x)
bar(-.05,.165,.055,.225,.085,(.20,.21,.23)); bar(-.03,.225,.035,.229,.060,(.08,.10,.08)); [bar(-.012,.229,.018,.232,.009,(1,.35,.2),x) for x in (-.036,-.012,.012,.036)]
tube(-.005,.005,.004,.0); bar(.045,.22,.053,.42,.004,(.12,.12,.13),.07); [bar(-.05+k*.03,.19,-.044+k*.03,.20,.10,c) for k,c in enumerate(((.8,.7,.2),(.2,.45,.7),(.75,.2,.15)))]
new('LAMP'); ball(.022,(-.066,.236,.02),n=8,m=5)
new('CUBE'); box(-.5,-.5,-.5,.5,.5,.5)
# the hen: BODY takes the feather colour, BITS keep their own, WING flaps, FOOT walks
new('CHICKEN'); ball(.135,(0,.235,.01),(.86,.92,1.25),n=10,m=7); ball(.075,(0,.40,-.115),(.9,1.0,.95),n=9,m=6); lathe([(.105,.27),(.085,.33),(.062,.40)],9,(0,0,-.075),(1,1,1)); [ball(.055,(x,.33+.02*(x==0),.165),(.55,1.5,.75),n=7,m=5) for x in (-.035,0,.035)]
new('CHICKBITS'); [ball(r,(0,y,z),(.45,1.1,1),(.86,.16,.13),6,4) for r,y,z in ((.024,.478,-.145),(.030,.490,-.112),(.024,.478,-.080))]; ball(.02,(0,.355,-.175),(.7,1.5,.7),(.86,.16,.13),6,4); lathe([(.024,0),(.016,.025),(0,.055)],6,(0,.395,-.178),(1.1,.8,1),(.95,.62,.14),'z'); [ball(.0125,(sx*.052,.418,-.155),(.6,1,1),(.06,.05,.07),6,4) for sx in (-1,1)]
new('CHICKWING'); ball(.085,(0,-.045,.02),(.28,.85,1.25),(.90,.90,.90),n=8,m=5)
new('CHICKFOOT'); strut((0,.13,0),(0,.012,.0),.009,(.93,.60,.16)); [strut((0,.012,0),(x,.008,z),.007,(.93,.60,.16)) for x,z in ((0,-.06),(-.035,-.045),(.035,-.045),(0,.03))]
# skins: P meshes are the painted part of each gun, white with flat side-on texture coordinates; Q is the rest
for k in range(8):
    src=dict(M)['W%d'%k]; mark=np.zeros(len(src),bool); 
    for a,b in PAINT.get('W%d'%k,[]): mark[a:b]=1
    if k==0: mark[:]=[i<len(src) and src[i][5]>src[i][7]*.80 and src[i][5]<=src[i][7]*1.02 for i in range(len(src))]
    new('P%d'%k); P_=cur; new('Q%d'%k); Q_=cur
    for i in range(0,len(src),3):
        T=src[i:i+3]
        if not mark[i]: Q_.extend(T); continue
        p=np.array([v[:3] for v in T]); nn=np.cross(p[1]-p[0],p[2]-p[0]); nn/=np.linalg.norm(nn)+1e-12; g=int(255*(.66+.34*max(-.6,float(np.dot(nn,Ld)))))
        for v in T: P_.append((*v[:3],-v[2]*2.4*(-1 if nn[0]<-.5 else 1),.5-(v[1]+v[0]*(1 if abs(nn[1])>.5 else 0))*2.4,g,g,g,255))
# ---- knives: the grip sits at the origin, the blade points forward. K is the plain knife, KP the blade (takes a skin), KQ the rest
SB=(.74,.77,.82); ED=(.95,.97,1.0); BLK=(.13,.13,.15); BRS=(.80,.62,.26); BONE=(.90,.85,.72); RDH=(.55,.13,.12); TEALH=(.16,.40,.42)
KN=[]
def knife(f):
    new('K%d'%(len(KN)+1)); src=cur; mark=[]
    def blade(poly,hw=.0065,c=SB): a=len(cur); _ext(poly,hw,c); mark.append((a,len(cur)))
    f(blade); KN.append((src,mark))
def curve(pts,w,hw,c,blade=None): # a bent strip through the points, w: width at each
    P=[np.array(p,float) for p in pts]
    L_=[]
    for i,p in enumerate(P):
        d=P[min(i+1,len(P)-1)]-P[max(i-1,0)]; d/=np.linalg.norm(d); n=np.array((-d[1],d[0])); L_.append((p+n*w[i],p-n*w[i]))
    for (a,b),(e,f) in zip(L_,L_[1:]): (blade([a,b,f,e],hw,c) if blade else _ext([a,b,f,e],hw,c))
def bowie(B):
    B([(.02,-.030),(.02,.028),(.17,.030),(.17,-.034)]); B([(.17,-.034),(.17,.030),(.235,.008),(.285,.012),(.24,-.022)]); _ext([(.03,-.040),(.03,-.030),(.18,-.034),(.245,-.022),(.288,.012),(.25,-.032),(.18,-.045)][:3]+[(.18,-.045)],.0025,ED)
    bar(.008,-.052,.022,.045,.013,BRS); ext([(-.13,-.024),(-.13,.022),(.008,.018),(.008,-.022)],.0155,WD); bar(-.142,-.026,-.13,.024,.0165,BRS); [bar(f,-.004,f+.009,.005,.0162,BRS) for f in (-.10,-.055,-.015)]
def karambit(B):
    curve([(.02,.0),(.07,.012),(.12,.008),(.165,-.018),(.195,-.060),(.205,-.105)],[.026,.027,.026,.022,.014,.002],.006,SB,B); curve([(.03,-.027),(.075,-.016),(.112,-.020),(.147,-.042),(.176,-.075),(.203,-.107)],[.005,.005,.005,.005,.004,.001],.0025,ED)
    curve([(.02,.0),(-.03,-.010),(-.08,-.006),(-.115,.012)],[.024,.022,.020,.019],.0135,BLK); [bar(f,-.012,f+.008,-.004,.0145,ST) for f in (-.07,-.02)]
    curve([(-.145+.030*np.cos(t),.028+.030*np.sin(t)) for t in np.linspace(0,2*np.pi,13)],[.008]*13,.0085,ST)
def balisong(B):
    B([(.01,-.018),(.01,.016),(.17,.016),(.17,-.020)],.005); B([(.17,-.020),(.17,.016),(.255,.002)],.005); _ext([(.03,-.018),(.17,-.020),(.255,.002),(.17,-.028),(.03,-.026)][:2]+[(.17,-.028),(.03,-.026)],.0022,ED)
    for y0,y1,c in ((.003,.023,BRS),(-.025,-.005,BRS)):
        bar(-.17,y0,.012,y1,.0115,c); [bar(-.155+k*.034,y0+.006,-.139+k*.034,y1-.006,.0122,BLK) for k in range(5)]
    bar(-.182,-.024,-.170,.022,.010,ST); [lathe([(0,.012),(.006,.012),(.006,.014),(0,.014)],7,(0,y,-.002),(1,1,1),ST,'x') for y in (.012,-.014)]
def tanto(B):
    B([(.02,-.022),(.02,.020),(.215,.026),(.215,-.016)]); B([(.215,-.016),(.215,.026),(.268,.028)]); _ext([(.03,-.022),(.03,-.030),(.215,-.024),(.215,-.016)],.0025,ED); _ext([(.215,-.016),(.215,-.024),(.274,.028),(.268,.028)],.0025,ED)
    lathe([(0,-.004),(.036,-.004),(.036,.004),(0,.004)],12,(0,0,-.016),(.62,1,1),BRS,'z'); ext([(-.15,-.020),(-.15,.018),(.012,.017),(.012,-.019)],.0135,RDH); [ext([(f,-.021),(f+.010,-.021),(f+.024,.019),(f+.014,.019)],.0142,BLK) for f in np.arange(-.14,-.02,.026)]; bar(-.158,-.021,-.148,.019,.0145,BLK)
def kukri(B):
    B([(.02,-.014),(.02,.018),(.09,.030),(.09,-.012)]); B([(.09,-.012),(.09,.030),(.13,.030),(.16,-.052)]); B([(.13,.030),(.215,-.010),(.225,-.070),(.16,-.052)]); B([(.215,-.010),(.285,-.075),(.225,-.070)]); curve([(.10,-.016),(.16,-.055),(.225,-.074),(.285,-.077)],[.005,.005,.005,.001],.0025,ED)
    ext([(-.13,-.022),(-.13,.020),(.02,.016),(.02,-.018)],.0150,(.30,.17,.10)); bar(.010,-.022,.022,.024,.0155,BRS); [bar(f,-.022,f+.006,.019,.0157,BRS) for f in (-.085,-.045)]; ext([(-.13,-.030),(-.13,.026),(-.148,.020),(-.148,-.026)],.0165,BRS)
def trench(B):
    B([(.02,-.016),(.02,.016),(.20,.014),(.20,-.014)],.007); B([(.20,-.014),(.20,.014),(.275,0)],.006); bar(.03,-.0025,.20,.0025,.0085,(.55,.58,.62))
    ext([(-.12,-.018),(-.12,.016),(.012,.016),(.012,-.018)],.0140,BLK); bar(.008,-.066,.020,.040,.012,BRS); bar(-.132,-.066,-.120,.026,.012,BRS); bar(-.125,-.072,.014,-.060,.012,BRS); [ext([(-.112+k*.034,-.071),(-.092+k*.034,-.071),(-.102+k*.034,-.092)],.011,BRS) for k in range(4)]
def cleaver(B):
    B([(.02,-.085),(.02,.030),(.225,.030),(.235,-.085)],.0065); _ext([(.02,-.097),(.02,-.085),(.235,-.085),(.236,-.097)],.0025,ED); lathe([(0,-.0075),(.011,-.0075),(.011,.0075),(0,.0075)],9,(0,.008,-.205),(1,1,1),BLK,'x')
    ext([(-.14,-.012),(-.14,.026),(.02,.028),(.02,-.010)],.0150,WL); [bar(f,.004,f+.009,.013,.0158,ST) for f in (-.11,-.065,-.02)]
def butter(B):
    curve([(.04,.0),(.10,.002),(.17,.004),(.215,.002),(.235,-.003)],[.010,.015,.018,.016,.005],.0045,ED,B); curve([(-.15,.0),(-.13,.0),(-.05,.0),(.0,.0),(.04,.0)],[.006,.015,.012,.007,.008],.0065,SB); lathe([(0,-.004),(.007,0),(0,.004)],7,(0,0,.135),(1,1,.4),SB,'x')
for f_ in (bowie,karambit,balisong,tanto,kukri,trench,cleaver,butter): knife(f_)
for k,(src,mark) in enumerate(KN):
    m_=np.zeros(len(src),bool)
    for a,b in mark: m_[a:b]=1
    new('KP%d'%(k+1)); P_=cur; new('KQ%d'%(k+1)); Q_=cur
    for i in range(0,len(src),3):
        T=src[i:i+3]
        if not m_[i]: Q_.extend(T); continue
        p=np.array([v[:3] for v in T]); nn=np.cross(p[1]-p[0],p[2]-p[0]); nn/=np.linalg.norm(nn)+1e-12; g=int(255*(.66+.34*max(-.6,float(np.dot(nn,Ld)))))
        for v in T: P_.append((*v[:3],-v[2]*3.4*(-1 if nn[0]<-.5 else 1),.5-v[1]*3.4,g,g,g,255))
# ---- the crates: skins, hats and suits
def crate_(n,c,c2,lid): 
    new(n); box(-.34,0,-.24,.34,.36,.24,c); [box(x-.03,-.004,-.248,x+.03,.40,.248,c2) for x in (-.25,.25)]; box(-.36,.34,-.26,.36,.44,.26,lid); [box(x-.032,.335,-.268,x+.032,.448,.268,c2) for x in (-.25,.25)]; box(-.05,.26,-.275,.05,.38,-.24,(.85,.70,.30)); box(-.02,.29,-.28,.02,.33,-.27,BLK)
crate_('CRATE0',(.36,.41,.28),(.22,.24,.18),(.42,.48,.33)); crate_('CRATE1',(.24,.36,.56),(.80,.82,.86),(.30,.44,.66)); crate_('CRATE2',(.42,.24,.52),(.90,.72,.30),(.52,.30,.64))
vb=b''; tab=b''; n=0
for name,v in M: tab+=struct.pack('<ii',n,len(v)); n+=len(v); vb+=b''.join(struct.pack('<5f4B',*x) for x in v)
open(sys.argv[1]+'/models.bin','wb').write(struct.pack('<ii',len(M),n)+tab+vb)
open(sys.argv[2],'w').write('// generated by tools/models.py\nenum{%s,M_COUNT};\n'%','.join('M_'+m[0] for m in M))
print([(m[0],len(m[1])//3) for m in M],n//3)
