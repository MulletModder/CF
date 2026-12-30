# Draws every texture for FIZZKEG from scratch. Output: raw RGBA with a small header.
import os
import numpy as np, struct, sys, math
from PIL import Image, ImageDraw, ImageFont, ImageFilter
R=np.random.RandomState(7); OUT=sys.argv[1]; F=sys.argv[2]
def font(s,w=700):
    f=ImageFont.truetype(F,s)
    try: f.set_variation_by_axes([w])
    except Exception: pass
    return f
def save(n,im):
    im=im.convert('RGBA'); open(f'{OUT}/{n}.tex','wb').write(struct.pack('<HH',*im.size)+im.tobytes()); im.save(f'{OUT}/../build/{n}.png')
def noise(n,octs=4):
    a=np.zeros((n,n))
    for o in range(octs):
        k=4<<o; g=R.rand(k,k); g=np.pad(g,((0,1),(0,1)),mode='wrap')
        t=np.linspace(0,k,n,endpoint=False); i=t.astype(int); f=t-i; f=f*f*(3-2*f)
        r=g[i][:,i]*(1-f)[:,None]*(1-f)+g[i+1][:,i]*f[:,None]*(1-f)+g[i][:,i+1]*(1-f)[:,None]*f+g[i+1][:,i+1]*f[:,None]*f
        a+=r/(2**o)
    a-=a.min(); return a/a.max()
def base(c,amt,n=128):
    k=1+amt*(noise(n)-.5)*2+ (R.rand(n,n)-.5)*amt*.5
    return Image.fromarray(np.clip(np.array(c)[None,None]*k[...,None],0,255).astype('uint8'))
S=128
im=base((176,170,158),.10); d=ImageDraw.Draw(im)
for x in (0,64): d.line((x,0,x,127),fill=(128,122,112)); d.line((0,x,127,x),fill=(128,122,112)); d.line((x+1,0,x+1,127),fill=(196,190,178))
save('concrete',im)
im=base((172,96,72),.12); d=ImageDraw.Draw(im)
for r in range(8):
    o=0 if r%2 else 16
    for c in range(-1,5):
        s=R.randint(-14,14); x=c*32+o; d.rectangle((x+1,r*16+1,x+30,r*16+14),fill=(178+s,98+s,74+s))
        d.line((x+1,r*16+1,x+30,r*16+1),fill=(204+s//2,128,100)); 
    d.line((0,r*16+15,127,r*16+15),fill=(120,84,70)); d.line((0,r*16,127,r*16),fill=(196,176,156))
im=Image.blend(im,base((172,100,76),.14),.25); save('brick',im)
a=np.zeros((S,S,3)); x=np.arange(S); w=.82+.18*np.sin(x/16*2*math.pi)
for i,c in enumerate((74,150,152)): a[:,:,i]=c*w[None]
a*= (1+.10*(noise(S)-.5)*2)[...,None]; im=Image.fromarray(np.clip(a,0,255).astype('uint8')); d=ImageDraw.Draw(im)
d.rectangle((0,0,127,5),fill=(52,108,112)); d.rectangle((0,122,127,127),fill=(46,96,100)); save('corr',im)
im=base((184,140,92),.12); d=ImageDraw.Draw(im)
for i in range(4):
    s=R.randint(-12,12); d.rectangle((0,i*32,127,i*32+30),fill=(182+s,138+s,90+s))
    for k in range(6): y=i*32+R.randint(3,28); x0=R.randint(0,100); d.line((x0,y,x0+R.randint(12,50),y),fill=(160+s,116+s,72+s))
    d.line((0,i*32+31,127,i*32+31),fill=(98,70,44)); e=R.randint(10,110); d.line((e,i*32,e,i*32+30),fill=(110,80,50))
save('planks',im)
im=base((206,160,98),.10); d=ImageDraw.Draw(im)
for i in range(4): d.line((0,i*32+31,127,i*32+31),fill=(150,108,60),width=2)
for b in ((0,0,127,15),(0,112,127,127),(0,0,15,127),(112,0,127,127)): d.rectangle(b,fill=(224,180,114),outline=(140,98,52))
for p in ((7,7),(120,7),(7,120),(120,120)): d.ellipse((p[0]-3,p[1]-3,p[0]+3,p[1]+3),fill=(110,80,50))
d.ellipse((38,38,90,90),outline=(196,72,48),width=5); d.text((64,64),'7',font=font(34,800),fill=(196,72,48),anchor='mm'); save('crate',im)
save('asphalt',base((112,114,120),.14))
im=base((226,230,224),.03); d=ImageDraw.Draw(im)
for i in range(4):
    for j in range(4):
        if (i+j)%2: d.rectangle((i*32,j*32,i*32+31,j*32+31),fill=(150,192,184))
    d.line((i*32,0,i*32,127),fill=(168,172,166)); d.line((0,i*32,127,i*32),fill=(168,172,166))
save('tile',im)
im=base((190,196,202),.06); d=ImageDraw.Draw(im)
for y in (0,64): 
    d.line((0,y,127,y),fill=(120,126,134),width=2)
    for x in range(8,128,16): d.ellipse((x-2,y+5,x+2,y+9),fill=(150,156,164))
save('metal',im)
im=base((236,214,170),.05); d=ImageDraw.Draw(im); d.rectangle((0,96,127,127),fill=(196,110,70)); d.line((0,95,127,95),fill=(150,80,50),width=2); save('plaster',im)
# posters and signs, 4 cells of 128 x 128
im=Image.new('RGB',(256,256)); d=ImageDraw.Draw(im)
def post(x,y,bg,fg,big,small,s=44):
    d.rectangle((x,y,x+127,y+127),fill=bg); d.rectangle((x+5,y+5,x+122,y+122),outline=fg,width=3)
    d.text((x+64,y+54),big,font=font(s,900),fill=fg,anchor='mm'); d.text((x+64,y+98),small,font=font(12,700),fill=fg,anchor='mm')
post(0,0,(196,72,48),(255,236,200),'PAD 1','LOADING DOCK',36); post(128,0,(40,110,120),(255,236,200),'PAD 2','VAT HALL',36)
post(0,128,(250,200,70),(110,50,30),'GLUG','NOW EXTRA LOUD',40); post(128,128,(240,232,214),(196,72,48),'OOPS','0 DAYS SINCE LAST',38); save('signs',im)
im=Image.new('RGB',(16,16),(255,255,255)); save('white',im)
n=sum(np.roll(noise(64,3),(k*17,k*29),(0,1))*(1 if k%2 else .7) for k in range(3)); q=np.quantile(n,(.3,.55,.82)); g=np.full((64,64),232.); g[n<q[1]]=184; g[n<q[0]]=132; g[n>q[2]]=255
_l=Image.open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'logo.png')) # the Counter Force logo, black on clear
_h=round(384*_l.height/_l.width); _t=Image.new('RGBA',(512,128),(0,0,0,0)); _t.paste(_l.resize((384,_h),Image.LANCZOS),(0,0)); _a=np.array(_t); _a[...,:3]=255; save('logo',Image.fromarray(_a))
save('camo',Image.fromarray(np.repeat(g[...,None],3,2).astype('uint8')))
# soft round blob for smoke, shadows and flashes
y,x=np.mgrid[0:64,0:64]; r=np.hypot(x-31.5,y-31.5)/31.5; a=np.clip(1-r,0,1); a=a*a*(3-2*a)
b=np.full((64,64,4),255,'uint8'); b[...,3]=(a*255).astype('uint8'); save('blob',Image.fromarray(b))
# FACES 512x256. top: 8 eye styles (128x64); below: 8 mouths (64x64)
Q=4; im=Image.new('RGBA',(512*Q,512*Q),(0,0,0,0)); d=ImageDraw.Draw(im)
INK=(44,34,48,255); W=(255,255,255,255)
def E(cx,cy,rx,ry,**k): d.ellipse([(cx-rx)*Q,(cy-ry)*Q,(cx+rx)*Q,(cy+ry)*Q],**k)
def A(cx,cy,rx,ry,s,e,w,f=INK): d.arc([(cx-rx)*Q,(cy-ry)*Q,(cx+rx)*Q,(cy+ry)*Q],s,e,fill=f,width=int(w*Q))
def L(p,w,f=INK): d.line([(a*Q,b*Q) for a,b in p],fill=f,width=int(w*Q),joint='curve')
def P(p,f): d.polygon([(a*Q,b*Q) for a,b in p],fill=f)
# eyes: plain black circles only. Styles differ in size, spacing and brows. (x is squeezed so they are round on the head)
BLK=(18,16,20,255)
#      radius gap  brow: inner outer height width (None = no brow)
EY=[(12,25,(1,2,24,8.5)),(10,23,(0,3,23,8)),(14.5,27,(0,2,27,8.5)),(12,26,(5,-4,25,11)),(11,29,(-3,4,24,8.5)),(13.5,24,(0,1,25,6.5)),(11.5,26,(0,0,24,13)),(14,26,(0,2,27,8)),(13.5,24,(0,1,25,8.5))]
for i,(r,g,b) in enumerate(EY):
    ox,oy=(i%4)*128,(i//4)*64
    for s in (-1,1):
        cx,cy=ox+64+s*g,oy+42
        if i in (5,7,8): # the three styles with whites: wide and low, never round
            w,h=16,9.5; top=[(cx+w*math.cos(t),cy-h*math.sin(t)) for t in np.linspace(math.pi,0,17)]; bot=[(cx+w*math.cos(t),cy+h*.72*math.sin(t)) for t in np.linspace(0,math.pi,17)]
            if i==5: P([(x,y+6.5) for x,y in bot]+[(cx-w,cy-1),(cx+w,cy-1)],(70,48,56,150)) # dark underneath
            P(top+bot,W); E(cx-s*1,cy-1,7.2,8.2,fill=BLK)
            L(top,6.5 if i==7 else 4,BLK)
            if i==8: L(bot,2,BLK) # same eye, no bags
            if i==5: L(bot,2,BLK)
            if i==7:
                L([(cx+s*13,cy-5),(cx+s*21,cy-11)],3.5,BLK); L([(cx+s*15,cy-1),(cx+s*22,cy-5)],3.5,BLK); L([(cx+s*8,cy-9),(cx+s*13,cy-15)],3,BLK)
        else: E(cx,cy,r*.87,r,fill=BLK)
        if 0: L([(cx-s*14,cy-b[2]+b[0]),(cx,cy-b[2]+(b[0]+b[1])/2-1.5),(cx+s*14,cy-b[2]+b[1])],b[3])
IN=(16,12,16,255)
# three rows of the same 8 mouths: plain, creases at the mouth corners, cheek lines further out
ENDS=[(-12.7,-2.5,12.7,-2.5),(-16,-5,16,-5),(-13.8,0,13.8,0),(-14,-5,14,-5),(-8.7,3.5,11.6,-3),(-17,-5,17,-5),(-13,1,13,1),(-12,3,12,3)]
for n in range(24):
    i=n%8; row=n//8; cx,cy=i*64+32,(256,320,448)[row]+30
    if row==1:
        x0,y0,x1,y1=ENDS[i]
        hh=8
        if i in (1,3,5): y0-=3; y1-=3; hh=5.5 # open mouths get shorter creases
        d.arc([(cx+x0-10)*Q,(cy+y0-hh)*Q,(cx+x0+1)*Q,(cy+y0+hh)*Q],-68,68,fill=INK,width=int(3.5*Q)); d.arc([(cx+x1-1)*Q,(cy+y1-hh)*Q,(cx+x1+10)*Q,(cy+y1+hh)*Q],112,248,fill=INK,width=int(3.5*Q))
    if row==2:
        for s in (-1,1): d.arc([(cx+s*21-6)*Q,(cy-14)*Q,(cx+s*21+6)*Q,(cy+8)*Q],-65 if s>0 else 115,65 if s>0 else 245,fill=INK,width=3*Q)
    if i==0: A(cx,cy-8,14,13,25,155,4)
    def bowl(r,f,o=None,w=0): d.pieslice([(cx-r)*Q,(cy-6-r)*Q,(cx+r)*Q,(cy-6+r)*Q],0,180,fill=f,outline=o,width=int(w*Q))
    if i==1: # open, with the top teeth as one plain white band
        bowl(16,IN); d.rounded_rectangle([(cx-10)*Q,(cy-4)*Q,(cx+10)*Q,(cy+1)*Q],radius=2*Q,fill=W); bowl(16,None,INK,3)
    if i==2: A(cx,cy-20,24,24,55,125,4)
    if i==3: bowl(14,IN,INK,3)
    if i==4: A(cx-4,cy-10,18,14,30,105,4)
    if i==5: # a grin: one white shape with black all round it
        bowl(17,IN,INK,3); d.pieslice([(cx-10)*Q,(cy-13)*Q,(cx+10)*Q,(cy+7)*Q],0,180,fill=W)
    if i==6: L([(cx-13,cy+1),(cx+13,cy+1)],4)
    if i==7: A(cx,cy+22,24,22,240,300,4)
# noses: open pen lines, so the face colour shows through
N=(70,44,46,235)
for i in range(8):
    cx,cy=i*64+32,384+32
    if i==0: A(cx,cy,9,9,15,165,4,N)
    if i==1: A(cx,cy-3,13,11,30,150,4,N)
    if i==2: L([(cx+2,cy-15),(cx-9,cy+7),(cx+5,cy+9)],4,N)
    if i==3: L([(cx-3,cy-9),(cx+7,cy+6),(cx-5,cy+8)],4,N)
    if i==4: L([(cx-9,cy+3),(cx,cy+9),(cx+9,cy+3)],4,N)
    if i==5: A(cx,cy+2,5.5,6,10,170,4,N)
    if i==6: L([(cx-6,cy-14),(cx-7,cy+4)],4,N); A(cx,cy+3,7,7,0,180,4,N); L([(cx+7,cy+4),(cx+6,cy-2)],4,N)
    if i==7: L([(cx,cy-13),(cx,cy+7),(cx+8,cy+8)],4,N)
# second face sheet, all white so the game can colour it: iris rings (white eyes only), eyebrows, then frowning mouths in ink
ir=Image.new('RGBA',(512*Q,512*Q),(255,255,255,0)); keep,d=d,ImageDraw.Draw(ir)
for i in (5,7,8):
    ox,oy=(i%4)*128,(i//4)*64; g=EY[i][1]
    for s in (-1,1):
        cx,cy=ox+64+s*g-s,oy+41; r=8.2; k=.87
        for q,f in ((.74,W),(.42,(255,255,255,0))): d.ellipse([(cx-r*q*k)*Q,(cy-r*q)*Q,(cx+r*q*k)*Q,(cy+r*q)*Q],fill=f)
BR=[(1,2,9),(0,5,8),(0,0,14),(6,-4,11),(-4,5,8.5),(1,2,5),(8,-5,15)] # inner, outer, width; the eighth style is no eyebrows
for i,(a_,b_,w) in enumerate(BR):
    ox,oy=(i%4)*128,192+(i//4)*64
    for s in (-1,1): cx,cy=ox+64+s*25,oy+18; L([(cx-s*14,cy+a_),(cx,cy+(a_+b_)/2-(3 if i==1 else 1.5)),(cx+s*14,cy+b_)],w,W)
FE=[(-14.5,7,14.5,7),(-18,7.5,18,7.5),(-14,8,14,8),(-10.7,4,15.6,1.5)]
for n in range(12):
    i=n%4; row=n//4; c=n; cx,cy=(c%8)*64+32,320+(c//8)*64+30
    if row==1:
        x0,y0,x1,y1=FE[i]
        d.arc([(cx+x0-10)*Q,(cy+y0-7)*Q,(cx+x0+1)*Q,(cy+y0+7)*Q],-68,68,fill=INK,width=int(3.5*Q)); d.arc([(cx+x1-1)*Q,(cy+y1-7)*Q,(cx+x1+10)*Q,(cy+y1+7)*Q],112,248,fill=INK,width=int(3.5*Q))
    if row==2:
        for s in (-1,1): d.arc([(cx+s*23-6)*Q,(cy-10)*Q,(cx+s*23+6)*Q,(cy+14)*Q],-65 if s>0 else 115,65 if s>0 else 245,fill=INK,width=3*Q)
    if i==0: A(cx,cy+14,16,16,205,335,4.5)
    if i==1: A(cx,cy+18,22,18,215,325,5)
    if i==2: d.pieslice([(cx-14)*Q,(cy-6)*Q,(cx+14)*Q,(cy+22)*Q],180,360,fill=IN,outline=INK,width=3*Q); d.rounded_rectangle([(cx-8)*Q,(cy+1)*Q,(cx+8)*Q,(cy+5)*Q],radius=2*Q,fill=W)
    if i==3: A(cx+4,cy+12,18,14,215,310,4.5)
d=keep; ir=ir.resize((512,512),Image.LANCZOS); a=np.array(ir); m=a[...,3]==0; a[m]=(255,255,255,0); a[320:][m[320:]]=(16,12,16,0); save('iris',Image.fromarray(a))
# facial hair: 8 cells of 128 x 128 laid over the lower face. t is the angle round the head, p the angle up it
def beard():
    n=512; yy,xx=np.mgrid[0:n,0:n]; t=np.abs((xx+.5)/n*2-1)*1.5; p=.15-(yy+.5)/n*1.4; I=np.interp
    hole=(t/.37)**2+((p+.575)/.175)**2<1; cheek=I(t,(0,.3,.5,.85,1.08,1.2),(-.31,-.33,-.42,-.42,-.12,.14)); full=(t<1.33)&(p<cheek)&~hole
    mous=(t<.42)&(p<-.30-.22*t*t)&(p>-.425-.20*t)&(t>.012); ring=((t/.47)**2+((p+.70)/.40)**2<1)&(p<-.33)&~hole
    strap=(t<1.33)&(p<I(t,(0,.5,.9,1.1,1.2),(-.86,-.80,-.55,-.15,.14)))&(p>I(t,(0,.6,1.0,1.33),(-1.25,-1.15,-1.0,-.75)))
    bar=mous|((t>.33)&(t<.45)&(p<-.35)&(p>-.80+.5*np.abs(t-.39))); soul=(t<.09)&(p<-.76)&(p>-1.0+t)
    hair=.80+.20*noise(512,6); at=np.zeros((256,512,4),'uint8'); at[...,:3]=255
    for i,(m,al) in enumerate(((full,.34),(mous,1),(bar,1),(mous|ring,1),(strap,1),(full,1),(mous|soul,1))):
        c=np.zeros((n,n,4)); c[...,:3]=(hair*255)[...,None]; c[...,3]=m*255*al*(1 if al==1 else .6+.8*(R.rand(n,n)>.45))
        q=np.array(Image.fromarray(np.clip(c,0,255).astype('uint8')).resize((128,128),Image.LANCZOS)); q[:1,:,3]=q[-1:,:,3]=q[:,:1,3]=q[:,-1:,3]=0; at[(i//4)*128:(i//4)*128+128,(i%4)*128:(i%4)*128+128]=q
    return Image.fromarray(at)
save('beard',beard())
im=im.resize((512,512),Image.LANCZOS); a=np.array(im); m=a[...,3]==0; a[m]=(44,34,48,0); save('faces',Image.fromarray(a))
# font atlas: two sizes, chars 32..126, plus metrics
at=Image.new('L',(512,256)); d=ImageDraw.Draw(at); met=[]; x=y=1
for size,wt in ((14,600),(28,800)):
    f=font(size,wt); h=int(size*1.3)
    for c in range(32,127):
        w=max(1,math.ceil(f.getlength(chr(c))))
        if x+w+3>511: x=1; y+=h+2
        d.text((x+1,y),chr(c),font=f,fill=255); met.append((x,y,w+2,h,f.getlength(chr(c)))); x+=w+4
    x=1; y+=h+2
assert y<=252,y
d.rectangle((500,248,511,255),fill=255)
a=np.full((256,512,4),255,'uint8'); a[...,3]=np.array(at); save('font',Image.fromarray(a))
open(f'{OUT}/font.met','wb').write(b''.join(struct.pack('<HHHHf',*m) for m in met))

# ---- gun skins, 128 x 128 each, all seamless
def wrapdraw(bg,fn,q=4):
    im=Image.new('RGB',(128*q,128*q),bg); d=ImageDraw.Draw(im)
    def poly(p,c):
        for ox in (-128,0,128):
            for oy in (-128,0,128): d.polygon([((x+ox)*q,(y+oy)*q) for x,y in p],fill=c)
    fn(poly); return im.resize((128,128),Image.LANCZOS)
def blobp(x,y,rx,ry,k=9,j=.25,a0=0): return [(x+rx*(1+R.uniform(-j,j))*math.cos(a0+t),y+ry*(1+R.uniform(-j,j))*math.sin(a0+t)) for t in np.linspace(0,2*math.pi,k,endpoint=False)]
def pts(n,dmin): # scattered points that keep their distance, across the seams too
    o=[]
    for _ in range(6000):
        p=R.rand(2)*128
        if all(np.hypot(*(np.abs((p-q+64)%128-64)))>dmin for q in o): o.append(p)
        if len(o)==n: break
    return o
def shade(im,amt): a=np.array(im).astype(float); return Image.fromarray(np.clip(a*(1+amt*(noise(128)-.5)*2)[...,None],0,255).astype('uint8'))
y,x=np.mgrid[0:128,0:128]/128.
g=.5+.5*np.sin(2*np.pi*(x*2+y+.10*np.sin(2*np.pi*y*2))); g=.62+.38*g**2+.05*(R.rand(128,1)-.5); c=np.stack([255*np.clip(g*1.05,0,1),205*g+18*g**6,70*g+110*g**8],-1); G1=Image.fromarray(np.clip(c,0,255).astype('uint8'))
def chee(p):
    for x_,y_ in pts(44,15): p(blobp(x_,y_,6.3,5.2,9,.22),(38,24,18))
    for x_,y_ in pts(40,17): p(blobp(x_,y_,2.4,2.0,6,.3),(70,42,24))
G2=shade(wrapdraw((226,166,82),chee),.09)
def tig(p):
    for i in range(9): # stripes that come in from both edges, taper and bend
        x0=i*128/9+R.uniform(-2,2); up=i%2; L_=R.uniform(70,100); w=R.uniform(5,7.5); b=R.uniform(-9,9); n=12; le=[];ri=[]
        for k in range(n+1):
            t=k/n; yy=(t*L_ if up else 128-t*L_); xx=x0+b*math.sin(t*3.0)+R.uniform(-.8,.8); h=w*(1-t)**.7*(.75+.25*math.sin(t*9)); le.append((xx-h,yy)); ri.append((xx+h,yy))
        p(le+ri[::-1],(28,20,20))
        if i%3==0: p(blobp(x0+7,64+(20 if up else -20),1.8,9,8,.2),(28,20,20))
G3=shade(wrapdraw((236,128,38),tig),.08)
def camo(cols,q=(.34,.62,.84),s=1,sx=1):
    n=noise(128,3)+.6*np.roll(noise(128,4),(31,57),(0,1)); n=np.argsort(np.argsort(n.ravel())).reshape(128,128)/16384.
    m=np.roll(noise(128,3)+.4*noise(128,5),(17,71),(0,1)); m=np.argsort(np.argsort(m.ravel())).reshape(128,128)/16384.
    if s>1: n=np.repeat(np.repeat(n[::s,::s],s,0),s,1); m=np.repeat(np.repeat(m[::s,::s],s,0),s,1)
    a=np.zeros((128,128,3)); a[:]=cols[0]; a[n<.40]=cols[1]; a[m<.27]=cols[2]; a[(m>.80)]=cols[3]; return shade(Image.fromarray(a.astype('uint8')),.04)
G4=camo([(104,116,66),(66,84,50),(110,78,50),(34,36,30)]); G5=camo([(214,184,134),(184,148,100),(150,112,76),(232,212,172)]); G6=camo([(236,240,244),(196,208,220),(140,156,174),(250,252,255)]); G7=camo([(150,154,162),(104,108,118),(60,64,72),(196,198,204)])
G8=camo([(120,150,120),(72,104,88),(44,58,56),(176,190,150)],s=4); G9=camo([(48,56,96),(30,34,62),(84,60,130),(20,20,34)]); G10=camo([(200,98,40),(152,50,34),(226,164,58),(82,44,32)])
a=np.zeros((128,128,3)); a[:]=(172,176,182)
for k in range(4): a[k*32:k*32+32]*=(.93+.05*(k%2)); a[k*32:k*32+2]*=.72; a[k*32+2:k*32+4]*=1.12
a*=(.95+.10*R.rand(1,128))[...,None]*(.97+.06*noise(128)[...,None]); G11=Image.fromarray(np.clip(a,0,255).astype('uint8')) # duct tape
a=np.zeros((128,128,3)); a[:]=(196,152,102); a*=(1+.05*np.sin(np.arange(128)/128*2*np.pi*16))[None,:,None]; G12=shade(Image.fromarray(np.clip(a,0,255).astype('uint8')),.07); d=ImageDraw.Draw(G12); d.rectangle((0,52,127,68),fill=(222,196,150)); d.line((0,52,127,52),fill=(170,128,84)); d.line((0,68,127,68),fill=(170,128,84)); d.text((64,104),'FRAGILE',font=font(20,800),fill=(178,58,42),anchor='mm') # cardboard
im=Image.new('RGB',(512,512),(206,226,238)); d=ImageDraw.Draw(im) # bubble wrap
for j in range(8):
    for i in range(-1,9):
        cx,cy=(i*16+(8 if j%2 else 0)+8)*4,(j*16+8)*4; d.ellipse((cx-27,cy-27,cx+27,cy+27),fill=(166,194,214)); d.ellipse((cx-24,cy-25,cx+24,cy+21),fill=(222,238,247)); d.ellipse((cx-15,cy-17,cx-3,cy-7),fill=(255,255,255))
G13=im.resize((128,128),Image.LANCZOS)
u=(np.arange(128)//16)%2; a=np.zeros((128,128,3)); s_=u[None]+u[:,None]; a[s_==0]=(248,244,236); a[s_==1]=(226,128,118); a[s_==2]=(196,44,40); G14=shade(Image.fromarray(a.astype('uint8')),.03) # picnic
def flo(p):
    for i,(x_,y_) in enumerate(pts(9,34)):
        c=((206,96,110),(214,150,70),(150,100,150))[i%3]
        for k in range(3): p(blobp(x_+15*math.cos(k*2.1+i),y_+15*math.sin(k*2.1+i),7,3.4,8,.1,k*2.1+i),(96,128,84))
        for k in range(6): p(blobp(x_+7*math.cos(k*1.047),y_+7*math.sin(k*1.047),5.4,5.4,9,.05),c)
        p(blobp(x_,y_,3.6,3.6,8,.05),(246,222,140))
G15=wrapdraw((228,214,180),flo) # grandma's couch
G16=wrapdraw((74,160,176),lambda p:[p(blobp(16+i*32+(16 if j%2 else 0),16+j*32,8.5,8.5,18,0),(252,248,236)) for i in range(4) for j in range(4)]) # polka dots
a=((np.add.outer(np.arange(128),np.arange(128))//16)%4<2); b_=np.zeros((128,128,3)); b_[a]=(246,196,44); b_[~a]=(34,34,38); G17=shade(Image.fromarray(b_.astype('uint8')),.04) # caution tape
n=noise(128,5); b_=np.zeros((128,128,3)); b_[:]=(146,82,46); b_[n>.55]=(176,104,54); b_[n<.36]=(98,56,38); b_[n>.74]=(132,134,136); G18=shade(Image.fromarray(b_.astype('uint8')),.18) # rust bucket
G19=Image.new('RGB',(128,128),(250,248,238)); d=ImageDraw.Draw(G19) # homework
for k in range(8): d.line((0,k*16+8,127,k*16+8),fill=(150,186,222),width=2)
d.line((20,0,20,127),fill=(226,112,112),width=2); [d.text((28,k*32+2),t_,font=font(17,600),fill=(70,74,120)) for k,t_ in enumerate(('2+2=5','see me','pew pew','D minus'))]
def arg(p):
    for i in range(2):
        for j in range(2):
            for o in (0,1): cx,cy=i*64+32*o,j*64+32*o; p([(cx,cy-30),(cx+20,cy),(cx,cy+30),(cx-20,cy)],((120,40,56),(52,84,72))[o])
    for i in range(-2,4):
        for s in (1,-1): p([(i*64+(0),0),(i*64+1.5,0),(i*64+s*85.3+1.5,128),(i*64+s*85.3,128)],(236,224,190)) if 0 else None
G20=wrapdraw((206,190,152),arg) # old sock
sk=[globals()['G%d'%i] for i in range(1,21)]
for i,im in enumerate(sk): save('skin%d'%(i+1),im)
W_=Image.new('RGB',(1040,832))
for i,im in enumerate(sk): W_.paste(im.convert('RGB').resize((200,200)),((i%5)*208,(i//5)*208))
W_.save(OUT+'/../build/skins.png')
