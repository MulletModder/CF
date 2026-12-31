# textures of the map Aurora: python3 tools/ship_tex.py romfs font.ttf
import numpy as np, struct, sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter
R=np.random.RandomState(5); OUT,F=sys.argv[1:3]
def save(n,im): im=im.convert('RGBA'); open('%s/%s.tex'%(OUT,n),'wb').write(struct.pack('<HH',*im.size)+im.tobytes())
def noise(n,octs): # repeats at the edges
    a=np.zeros((n,n))
    for o,k in octs: g=R.rand(o,o); g=np.tile(g,(3,3)); im=Image.fromarray((g*255).astype('uint8')).resize((3*n,3*n),Image.BICUBIC); a+=np.asarray(im,float)[n:2*n,n:2*n]/255*k
    return a/sum(k for _,k in octs)
def font(s,w=800): f=ImageFont.truetype(F,s); f.set_variation_by_axes([w]); return f
n=noise(128,((4,1),(9,.7),(24,.35),(64,.35))); k=np.clip(.90+.16*(n-.5)*1.2,0,1)[...,None]; s=np.array((244,249,255))*k; s[R.rand(128,128)>.992]=255; save('snow',Image.fromarray(s.clip(0,255).astype('uint8')))
n=noise(128,((3,1),(8,.8),(20,.4))); c=np.abs(noise(128,((5,1),(11,.6)))-.5); a=np.array((176,216,240))*(.72+.5*n)[...,None]; a+=(np.exp(-c*38)*70)[...,None]; save('ice',Image.fromarray(a.clip(0,255).astype('uint8')))
n=noise(128,((6,1),(16,.6),(48,.4))); a=np.full((128,128,3),226.)*(.88+.2*n)[...,None]; im=Image.fromarray(a.clip(0,255).astype('uint8')); d=ImageDraw.Draw(im) # hull plates: weld seams, rivets, streaks of rust
for x in (0,64): d.line((x,0,x,127),fill=(168,166,166),width=2); d.line((x+2,0,x+2,127),fill=(240,240,240))
for y in (0,): d.line((0,y,127,y),fill=(160,158,158),width=2); d.line((0,y+2,127,y+2),fill=(242,242,242))
for x in range(6,128,12): d.ellipse((x-1,5,x+1,7),fill=(178,176,176))
ov=Image.new('RGBA',(128,128),(0,0,0,0)); o=ImageDraw.Draw(ov)
for x,y,l in ((20,4,46),(23,4,30),(76,4,60),(110,4,34),(50,4,22)): 
    for i in range(l): o.line((x-1,y+i,x+1,y+i),fill=(120,66,40,int(120*(1-i/l))))
im=Image.alpha_composite(im.convert('RGBA'),ov.filter(ImageFilter.GaussianBlur(1))); save('hull',im)
n=noise(128,((6,1),(30,.6),(64,.8))); a=np.array((108,124,126))*(.82+.34*n)[...,None]; im=Image.fromarray(a.clip(0,255).astype('uint8')); d=ImageDraw.Draw(im); d.rectangle((0,0,127,1),fill=(78,90,94)); d.rectangle((0,0,1,127),fill=(78,90,94)); d.line((0,3,127,3),fill=(134,150,152))
for x,y in ((10,12),(117,12),(10,117),(117,117)): d.ellipse((x-3,y-3,x+3,y+3),fill=(74,84,88))
save('deck',im)
# the atlas: name, portholes, windows, stripes, landing ring
S=2; W,H=1024,512; at=Image.new('RGBA',(W*S,H*S),(255,255,255,0)); d=ImageDraw.Draw(at)
t='BOREALIS'; k=260*S
while sum(font(k,900).getlength(c) for c in t)>W*S-(40+7*13)*S: k-=4
f=font(k,900); w=sum(f.getlength(c) for c in t); sp=(W*S-40*S-w)/(len(t)-1); x=20*S; m=Image.new('L',(W*S,H*S),0); dm=ImageDraw.Draw(m)
for c in t: dm.text((x,100*S),c,font=f,fill=255,anchor='lm'); x+=f.getlength(c)+sp
ma=np.asarray(m.resize((W,H),Image.LANCZOS),float)/255; g=noise(128,((9,1),(30,.8),(64,.6))); g=np.tile(g,(4,8)); wear=np.clip((g-.24)*7,0.0,1); ma=ma*np.where(np.arange(H)[:,None]<205,.45+.55*wear,1) # worn paint
at=at.resize((W,H),Image.LANCZOS); a=np.asarray(at).copy(); a[...,:3]=(238,240,240); a[...,3]=(ma*255).astype('uint8'); at=Image.fromarray(a); d=ImageDraw.Draw(at)
def R4(u0,v0,u1,v1): return (u0*W,v0*H,u1*W,v1*H)
x0,y0,x1,y1=R4(0,.42,.12,.66); d.ellipse((x0+4,y0+4,x1-4,y1-4),fill=(120,128,138,255)); d.ellipse((x0+18,y0+18,x1-18,y1-18),fill=(250,214,140,255)); d.ellipse((x0+18,y0+18,x1-18,y1-18),outline=(66,72,82,255),width=6)
x0,y0,x1,y1=R4(.14,.42,.62,.66); d.rectangle((x0,y0,x1,y1),fill=(52,60,74,255))
for i in range(7): a_=x0+8+i*(x1-x0-8)/7; d.rectangle((a_,y0+12,a_+(x1-x0-8)/7-8,y1-12),fill=(150,206,226,255)); d.polygon(((a_+6,y1-14),(a_+26,y0+14),(a_+40,y0+14),(a_+20,y1-14)),fill=(206,238,246,255))
x0,y0,x1,y1=R4(.64,.42,1,.52); d.rectangle((x0,y0,x1,y1),fill=(244,196,48,255)); [d.polygon(((x0+i*32,y1),(x0+i*32+16,y1),(x0+i*32+16+(y1-y0)*.6,y0),(x0+i*32+(y1-y0)*.6,y0)),fill=(34,34,38,255)) for i in range(-1,12)]
x0,y0,x1,y1=R4(0,.6875,.15625,1); x1=x0+160; y1=y0+160; d.ellipse((x0+3,y0+3,x1-3,y1-3),outline=(250,214,70,235),width=6); h=(250,250,246,225); d.rectangle((x0+50,y0+42,x0+64,y1-42),fill=h); d.rectangle((x1-64,y0+42,x1-50,y1-42),fill=h); d.rectangle((x0+50,y0+73,x1-50,y0+87),fill=h)
save('ship',at.resize((512,256),Image.LANCZOS)); at.resize((512,256)).save('/tmp/ship.png')
