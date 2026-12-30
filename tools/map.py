# The Bottling Wharf: an original map, built from a 2 m grid plus props. Writes map.bin (boxes, lit vertices, chunks).
import numpy as np, struct, sys
G='''################################
#######...........##############
####..............##........####
####........................####
###....###..................####
###...#####..#######........####
##...######..#######........####
##...######..#######........####
##...######..#####..........####
#....#####....####..#####..#####
#....####......###..#####..#####
#....####.............##....####
#....####......###..........####
#.............####..........####
#....####......###..######..####
#....#####....####..######..####
##...######..#####..######..####
##...######..####...........####
##...######..####...........####
###..######..####...........####
###.........................####
###.........................####
#########..######...........####
################################'''.split('\n')
assert all(len(r)==32 for r in G) and len(G)==24
T=dict(concrete=0,brick=1,corr=2,planks=3,crate=4,asphalt=5,tile=6,metal=7,plaster=8,signs=9,white=10)
boxes=[]  # x0,y0,z0,x1,y1,z1, tex, mode(0 tiled 2m, 1 fit), tint
def B(x0,y0,z0,x1,y1,z1,t,fit=0,tint=(1,1,1),solid=1): boxes.append((x0,y0,z0,x1,y1,z1,T[t],fit,tint,solid))
# walls: greedy rectangles, split by district so that materials change
def dist(c,r):
    if r>=16 and c>=16: return 3
    if r>=18: return 2
    if r<9: return 1 if c>=19 or r<1 else 0
    return 4 if c<9 else (5 if c<20 else 6)
MAT={0:('corr',5,(1,1,1)),1:('brick',6,(1,1,1)),2:('brick',4.5,(1,.92,.85)),3:('metal',5.2,(1,1,1)),4:('plaster',5,(1,1,1)),5:('plaster',6,(1,.95,.9)),6:('corr',5.5,(1.25,.95,.7))}
used=np.zeros((24,32),bool)
for r in range(24):
    for c in range(32):
        if G[r][c]!='#' or used[r,c]: continue
        k=dist(c,r); w=1
        ok=lambda rr,cc: rr<24 and cc<32 and G[rr][cc]=='#' and not used[rr,cc] and dist(cc,rr)==k
        while ok(r,c+w): w+=1
        h=1
        while all(ok(r+h,c+i) for i in range(w)): h+=1
        used[r:r+h,c:c+w]=True; m=MAT[k]; B(c*2,-1,r*2,(c+w)*2,m[1],(r+h)*2,m[0],0,m[2])
def crate(x,z,s=1.6,y=0,h=None): B(x,y,z,x+s,y+(h or s),z+s,'crate',1)
def cont(x0,z0,x1,z1,tint,h=2.5): B(x0,0,z0,x1,h,z1,'corr',0,tint)
RED,YEL,BLU,GRN=(1.9,.62,.45),(1.9,1.2,.45),(.7,.85,1.4),(.9,1.1,.7)
# pier lane
cont(18,2,24,4.3,RED); crate(24.2,2.2,1); cont(29,5.8,33,8,YEL); crate(33.2,6.4,.95); crate(12.5,6.6,1.4)
# loading dock (pad 1): raised platform with steps
B(46,0,4,56,1,11,'planks'); 
for i in range(3): B(45.6-i*.4-.0,0,6,46-i*.4,.75-i*.25,9,'concrete')
for i in range(3): B(50,0,11+i*.4,53,.75-i*.25,11.4+i*.4,'concrete')
crate(47,4.4,1.5,1); crate(48.6,4.4,.9,1); crate(54,9,1.6,1); crate(46.3,9.9,1,1)
cont(41,11.5,43.4,16,BLU); crate(43.6,14.6,1.3); crate(39,9,1.2); crate(52.5,15.6,1.8); crate(40.6,4.2,1.7); crate(42.4,4.2,.95)
# mid yard: a loading island with steps up both sides
B(21.5,0,22.6,26.5,.9,25.4,'concrete'); 
for i in range(2): B(21.1-i*.4,0,23,21.5-i*.4,.6-i*.3,25,'concrete'); B(26.5+i*.4,0,23,26.9+i*.4,.6-i*.3,25,'concrete')
crate(23.2,23.2,1.5,.9); crate(24.8,22.8,.8,.9); crate(20.2,19,1.3); crate(26,28.2,1.5); crate(18.4,26.2,1); crate(36.4,24.6,1.2)
crate(22.2,14.3,1.1); crate(24.6,33.4,1.1)
# rustler start: a parked soda truck
B(3,.35,20,5.2,2.6,24.6,'metal',0,(1.2,.75,.4)); B(3.1,.35,24.7,5.1,1.7,26.4,'metal',0,(1,.95,.85)); B(3.2,0,20.3,5,.35,26.2,'asphalt',0,(.4,.4,.4))
crate(8.2,18.4,1.2); crate(4.2,33,1.4); crate(5.5,13.2,1)
# warden start
crate(48.4,22.4,1.4); crate(53.9,28.2,1.5); crate(49,28.6,1); crate(50.2,19.2,.9); crate(53.8,30.9,.9)
# vat hall (pad 2)
crate(35,42.2,1.6); crate(36.7,42.7,1); crate(52,35,1.7); crate(53.9,35,1.1); crate(42.8,44,1.5); crate(39.4,34.4,1.2); crate(51.2,43,1.1)
B(43.4,0,38.6,47.8,.95,39.3,'metal',0,(1,.8,.55)); B(34.4,0,37.2,37.2,1,38,'metal',0,(1,.8,.55))
# south tunnel
crate(20,42.7,1.2); crate(27,40.2,1.3); B(12.2,0,43,14.2,1.1,43.8,'metal',0,(1,.8,.55))
# roofs with a gap for daylight
B(34,5.2,34,56,5.5,38,'metal',0,(.8,.8,.85)); B(34,5.2,40.5,56,5.5,46,'metal',0,(.8,.8,.85)); B(18,3.4,40,34,3.7,44,'planks',0,(.8,.8,.8))
for x in (38,44,50): B(x-.15,4.9,34,x+.15,5.2,46,'metal',0,(1,.6,.4))
# beams over doorways make landmarks
for (x0,z0,x1,z1) in ((36,17.2,40,17.8),(50,18.2,54,18.8),(36,28.6,40,29.2),(52,28.2,56,28.8),(22,13.4,26,14),(22,32,26,32.6)): B(x0,3,z0,x1,3.5,z1,'planks',0,(1,.8,.6))
tanks=[(42.5,36.2,1.25,4.2),(49,40.8,1.35,4.4),(38.6,40.3,1.05,3.6),(54.4,22.3,1.1,3.4)]
solid=[b[:6] for b in boxes]
for x,z,r,h in tanks: s=r*.86; solid.append((x-s,0,z-s,x+s,h,z+s))
SB=np.array(solid,float)
floors=[]
quads=[]  # tex, 4 pts, 4 uv, normal, tint
def covered(p): return bool(np.any(np.all((SB[:len(boxes),:3]-1e-4<=p)&(p<=SB[:len(boxes),3:]+1e-4),1)&np.any((SB[:len(boxes),:3]+1e-4<p)&(p<SB[:len(boxes),3:]-1e-4),1)))
def inside(p,skip=-1):
    q=(SB[:len(boxes),:3]<p)&(p<SB[:len(boxes),3:]); q=np.all(q,1)
    if skip>=0: q[skip]=False
    return q.any()
def face(o,du,dv,lu,lv,n,tex,fit,tint,step,skip=-1,uvo=(0,0)):
    nu=max(1,round(lu/step)); nv=max(1,round(lv/step)); o=np.array(o,float); du=np.array(du,float); dv=np.array(dv,float); n=np.array(n,float)
    for i in range(nu):
        for j in range(nv):
            a,b,c,d=i*lu/nu,(i+1)*lu/nu,j*lv/nv,(j+1)*lv/nv
            P=[o+du*a+dv*c,o+du*b+dv*c,o+du*b+dv*d,o+du*a+dv*d]
            tst=[p*.96+sum(P)/4*.04+n*.02 for p in P]+[sum(P)/4+n*.02]
            if all(inside(p,skip) for p in tst): continue
            if fit: uv=[(a/lu,c/lv),(b/lu,c/lv),(b/lu,d/lv),(a/lu,d/lv)]
            else: uv=[((uvo[0]+x)/2,(uvo[1]+y)/2) for x,y in ((a,c),(b,c),(b,d),(a,d))]
            # keep uv small so that precision holds on the console
            if not fit: su,sv=np.floor(uv[0][0]),np.floor(uv[0][1]); uv=[(x-su,y-sv) for x,y in uv]
            quads.append((tex,P,uv,n,tint))
for k,b in enumerate(boxes):
    x0,y0,z0,x1,y1,z1,t,fit,tint,_=b; wall=y0<0; st=2.0 if not fit else 9
    y0=max(y0,0); H=y1-y0
    if y1-y0<=0: continue
    face((x0,y0,z1),(1,0,0),(0,1,0),x1-x0,H,(0,0,1),t,fit,tint,st,k,(x0,0)); face((x1,y0,z0),(-1,0,0),(0,1,0),x1-x0,H,(0,0,-1),t,fit,tint,st,k,(-x1,0))
    face((x1,y0,z1),(0,0,-1),(0,1,0),z1-z0,H,(1,0,0),t,fit,tint,st,k,(-z1,0)); face((x0,y0,z0),(0,0,1),(0,1,0),z1-z0,H,(-1,0,0),t,fit,tint,st,k,(z0,0))
    if not wall: face((x0,y1,z1),(1,0,0),(0,0,-1),x1-x0,z1-z0,(0,1,0),t,fit,tint,st,k,(x0,-z1))
    if y0>.3 and y0!=.9 and y0!=1: face((x0,y0,z0),(1,0,0),(0,0,1),x1-x0,z1-z0,(0,-1,0),t,fit,tint,st,k,(x0,z0))
for r in range(24):
    for c in range(32):
        if G[r][c]=='#': continue
        k=dist(c,r); t={0:'planks',1:'asphalt',2:'concrete',3:'tile',4:'asphalt',5:'concrete',6:'concrete'}[k]
        face((c*2,0,r*2+2),(1,0,0),(0,0,-1),2,2,(0,1,0),T[t],0,(1,1,1),1,-1,(c*2,-r*2-2))
# painted pads: yellow frame lines just above the ground
PAD=[(48.6,5.6,53.4,10,1.0),(43.2,40,47.6,44,0.0)]
for x0,z0,x1,z1,y in PAD:
    for a in ((x0,z0,x1,z0+.18),(x0,z1-.18,x1,z1),(x0,z0,x0+.18,z1),(x1-.18,z0,x1,z1)):
        quads.append((T['white'],[np.array(p) for p in ((a[0],y+.02,a[3]),(a[2],y+.02,a[3]),(a[2],y+.02,a[1]),(a[0],y+.02,a[1]))],[(0,0)]*4,np.array((0,1.,0)),(1,.78,.2)))
# signs: x,y,z centre, normal axis, cell
def sign(x,y,z,n,cell,s=1.5):
    n=np.array(n,float); r=np.cross((0,1,0),n); c=np.array((x,y,z))+n*.03; u=np.array((0,1.,0)); h=s/2
    cu,cv=(cell%2)*.5,.5-(cell//2)*.5; q=.004
    quads.append((T['signs'],[c-r*h-u*h,c+r*h-u*h,c+r*h+u*h,c-r*h+u*h],[(cu+q,cv+q),(cu+.5-q,cv+q),(cu+.5-q,cv+.5-q),(cu+q,cv+.5-q)],n,(1,1,1)))
sign(51,3.6,4,(0,0,1),0,2); sign(38.9,3.6,34.0,(0,0,1),1,1.8) if G[16][19]=='#' else None
sign(56,3,42,(-1,0,0),1,2); sign(28,2.6,24.9,(0,0,1),2) if 0 else None
sign(18,2.6,21,(1,0,0),2,1.8); sign(2,2.6,28,(1,0,0),3,1.8); sign(56,2.7,25.5,(-1,0,0),3,1.8); sign(12,2.4,2,(0,0,1),2,1.8) if 0 else None
sign(30,2.7,2,(0,0,1),2,1.8); sign(30,2.2,44,(0,0,-1),2,1.6); sign(28,2.7,30,(0,0,-1),0,1.6) if 0 else None
for x,z,r,h in tanks:
    n=14
    for i in range(n):
        a,b=2*np.pi*i/n,2*np.pi*(i+1)/n; pa,pb=np.array((np.cos(a),0,np.sin(a))),np.array((np.cos(b),0,np.sin(b))); c=np.array((x,0,z)); u=np.array((0,1.,0)); m=(pa+pb)/2
        for y0,y1,tint in ((0,h*.35,(1.15,.55,.35)),(h*.35,h*.65,(1.1,1.05,.9)),(h*.65,h,(1.15,.55,.35))):
            quads.append((T['metal'],[c+pb*r+u*y0,c+pa*r+u*y0,c+pa*r+u*y1,c+pb*r+u*y1],[(i*.5,y0/2),(i*.5+.5,y0/2),(i*.5+.5,y1/2),(i*.5,y1/2)],m/np.linalg.norm(m),tint))
        quads.append((T['metal'],[c+pb*r+u*h,c+pa*r+u*h,c+u*(h+.35),c+u*(h+.35)],[(0,0),(.5,0),(.25,.5),(.25,.5)],np.array((0,1.,0)),(1.1,1.05,.9)))
print('boxes',len(SB),'quads',len(quads))
# lighting
V=np.array([p for q in quads for p in q[1]]); N=np.array([q[3] for q in quads for _ in range(4)]); C=np.array([np.mean(q[1],0) for q in quads for _ in range(4)])
O=V*.94+C*.06+N*.04
lo,hi=SB[:,:3],SB[:,3:]
def hit(o,d,tmax):
    out=np.zeros(len(o),bool); inv=1/np.where(np.abs(d)<1e-6,1e-6,d)
    for i in range(0,len(o),2000):
        a=(lo[None]-o[i:i+2000,None])*inv[i:i+2000,None]; b=(hi[None]-o[i:i+2000,None])*inv[i:i+2000,None]
        n=np.minimum(a,b).max(2); f=np.maximum(a,b).min(2); tm=tmax if np.isscalar(tmax) else tmax[i:i+2000,None]
        out[i:i+2000]=((f>np.maximum(n,1e-3))&(n<tm)).any(1)
    return out
rng=np.random.RandomState(3); sun=np.array((-.55,.72,.42)); sun/=np.linalg.norm(sun); L=np.zeros((len(V),3))
nd=np.clip(N@sun,0,1); sh=np.zeros(len(V))
for i in range(6): d=sun+rng.normal(0,.035,3); sh+=~hit(O,np.repeat(d[None],len(V),0),60)
L+=(nd*sh/6)[:,None]*np.array((.78,.66,.46))
occ=np.zeros(len(V)); K=20
for i in range(K):
    d=rng.normal(size=(len(V),3)); d/=np.linalg.norm(d,axis=1)[:,None]; d+=N*1.02; d/=np.linalg.norm(d,axis=1)[:,None]; occ+=~hit(O,d,5.0)
L+=(.2+.8*occ/K)[:,None]*(np.array((.46,.52,.62))+np.clip(N[:,1:2],-.2,1)*.06)
for p,c,rad in [((40,4.4,37),(1,.8,.5),9),((47,4.4,42),(1,.8,.5),9),((52,4.4,37),(1,.8,.5),9),((36.5,4.4,43),(1,.8,.5),8),((22,3,42),(1,.7,.4),7),((30,3,42),(1,.7,.4),7)]:
    d=np.array(p)-O; r=np.linalg.norm(d,axis=1); d/=r[:,None]; k=np.clip((d*N).sum(1),0,1)*np.clip(1-r/rad,0,1)**1.2; k*=~hit(O,d,r-.1); L+=k[:,None]*np.array(c)*1.0
tint=np.array([q[4] for q in quads for _ in range(4)]); col=np.clip(L*tint,0,1)
CH=16; groups={}
for i,q in enumerate(quads):
    c=C[i*4]; groups.setdefault((int(c[0]//CH),int(c[2]//CH),q[0]),[]).append(i)
vb=b''; chunks=[]; nvt=0
for (cx,cz,t),ids in sorted(groups.items(),key=lambda k:k[0][2]):
    first=nvt; mn=np.full(3,1e9); mx=-mn
    for i in ids:
        P=quads[i][1]; uv=quads[i][2]
        # split along the diagonal that matches the light better
        s=[col[i*4+k].sum() for k in range(4)]; tri=(0,1,2,0,2,3) if abs(s[0]-s[2])<=abs(s[1]-s[3]) else (0,1,3,1,2,3)
        for k in tri:
            cc=(np.clip(col[i*4+k],0,1)*255).astype(int); vb+=struct.pack('<5f4B',*P[k],uv[k][0],1-uv[k][1],*cc,255); nvt+=1
        mn=np.minimum(mn,np.min(P,0)); mx=np.maximum(mx,np.max(P,0))
    chunks.append(struct.pack('<iii6f',t,first,nvt-first,*mn,*mx))
print('tris',nvt//3,'chunks',len(chunks))
open(sys.argv[1]+'/map.bin','wb').write(struct.pack('<iii',len(SB),len(chunks),nvt)+SB.astype('<f4').tobytes()+b''.join(chunks)+vb)
open(sys.argv[2],'w').write('// generated by tools/map.py\nstatic const char *MAPG[24]={%s};\nstatic const float PADS[2][5]={%s};\n'%(','.join('"%s"'%r for r in G),','.join('{%s}'%','.join(str(float(v))+'f' for v in p) for p in PAD)))
