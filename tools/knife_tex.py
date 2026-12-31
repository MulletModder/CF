# The 7 finishes that only fit knives: python3 tools/knife_tex.py romfs     (skin21.tex to skin27.tex, 128 x 128, seamless)
import sys,struct,math
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
OUT=sys.argv[1]; R=np.random.RandomState(77); N=128; P=2*np.pi
def noise(n,octs=4,k0=4):
    a=np.zeros((n,n))
    for o in range(octs):
        k=k0<<o; g=R.rand(k,k); g=np.pad(g,((0,1),(0,1)),mode='wrap'); t=np.linspace(0,k,n,endpoint=False); i=t.astype(int); f=t-i; f=f*f*(3-2*f)
        a+=(g[i][:,i]*(1-f)[:,None]*(1-f)+g[i+1][:,i]*f[:,None]*(1-f)+g[i][:,i+1]*(1-f)[:,None]*f+g[i+1][:,i+1]*f[:,None]*f)/2**o
    a-=a.min(); return a/a.max()
y,x=np.mgrid[0:N,0:N]/N
def ramp(t,cols): # t in 0..1, round and round
    c=np.array(cols+[cols[0]],float); t=(t%1)*len(cols); i=t.astype(int)%len(cols); f=(t-np.floor(t))[...,None]; return c[i]*(1-f)+c[i+1]*f
def gloss(a,k=.16): return a*(1-k/2+k*(.5+.5*np.sin(P*(x+y)))[...,None])
def im(a): return Image.fromarray(np.clip(a,0,255).astype('uint8'))
n=noise(N,3,2)
t=.5+.5*np.sin(P*(y*7+2.6*n)); damascus=np.array([70,74,82])*(1-t[...,None])+np.array([206,210,216])*t[...,None]
sunset=gloss(ramp(x+.06*np.sin(P*y),[(250,206,74),(244,120,60),(222,56,110),(122,52,166),(222,56,110),(244,120,60)]),.2)
w=.5+.5*np.sin(P*(x*2+.22*np.sin(P*y)+.9*noise(N,2,2))); lights=np.array([16,28,62])+w[...,None]**3*ramp(x+.3*n,[(70,240,170),(60,200,230),(150,90,230),(60,200,230)])*.95
d=Image.new('RGB',(N*4,N*4)); D=ImageDraw.Draw(d); pt=[(R.rand()*N,R.rand()*N) for _ in range(46)]; q=[(a+i*N,b+j*N,k) for k,(a,b) in enumerate(pt) for i in (-1,0,1) for j in (-1,0,1)]
xy=np.array([(a,b) for a,b,_ in q]); K=np.array([k for *_,k in q]); gy,gx=np.mgrid[0:N,0:N]; D2=((gx[...,None]-xy[:,0])**2+(gy[...,None]-xy[:,1])**2); near=np.argsort(D2,-1)[...,:2]; cell=K[near[...,0]]; e=np.sqrt(np.take_along_axis(D2,near[...,1:2],-1))[...,0]-np.sqrt(np.take_along_axis(D2,near[...,:1],-1))[...,0]
s=R.rand(46); s2=R.rand(46)
ruby=(np.array([116,8,34])*(1-s[cell])[...,None]+np.array([240,44,76])*s[cell][...,None]); ruby[(s2>.86)[cell]]=(255,150,164); ruby=np.where((e<1.1)[...,None],ruby*.62,ruby)
gal=ramp(noise(N,3,2)*1.1,[(18,14,44),(58,30,104),(20,48,110),(18,14,44),(120,44,132)])*.95
for _ in range(80):
    a,b=R.randint(0,N,2); c=R.randint(150,256); gal[a,b]=c
    if c>232:
        for i,j in ((0,1),(1,0),(0,-1),(-1,0)): gal[(a+i)%N,(b+j)%N]=np.maximum(gal[(a+i)%N,(b+j)%N],170)
frost=np.array([150,200,232])*(1-n[...,None])+np.array([232,246,252])*n[...,None]; frost=np.where((e<1.4)[...,None],np.array([250,254,255]),frost*(.86+.14*s[cell])[...,None])
bow=np.zeros((N,N,3)); bow[:]=(206,54,44); v=(x*2)%1; bow[(v>.52)&(v<.84)]=(238,240,240); bow[(v>.90)&(v<.97)]=(30,38,56); bow*=(.90+.16*noise(N,4))[...,None]; bow[(noise(N,4)>.80)]*=.72   # the hull of the BOREALIS
A=[im(damascus),im(sunset),im(lights),im(ruby),im(gal),im(frost),im(bow)]
S=Image.new('RGB',(7*N,N))
for i,a in enumerate(A):
    S.paste(a,(i*N,0)); a=a.convert('RGBA'); open(f'{OUT}/skin{21+i}.tex','wb').write(struct.pack('<HH',*a.size)+a.tobytes())
S.save('/tmp/knifeskins.png')
