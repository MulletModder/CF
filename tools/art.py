# HOME Menu banner and icon: the Counter Force logo on a grey gradient
from PIL import Image
import numpy as np
def grey(w,h,lo=112,hi=242,cx=.5,cy=.42):
    y,x=np.mgrid[0:h,0:w]; d=np.hypot((x/w-cx)*1.25,(y/h-cy)*1.35); g=hi-(hi-lo)*np.clip(d/.8,0,1)**1.3
    return Image.fromarray(np.stack([g,g+1,g+3],2).clip(0,255).astype('uint8')).convert('RGBA')
L=Image.open('tools/logo.png'); ink=Image.new('RGBA',L.size,(26,26,28,255)); ink.putalpha(L.getchannel('A'))
def put(im,src,w,cx,cy): k=src.resize((w,round(w*src.height/src.width)),Image.LANCZOS); im.alpha_composite(k,(round(cx-k.width/2),round(cy-k.height/2)))
b=grey(256,128); put(b,ink,240,128,62); b.save('cia/banner.png')
f=Image.open('tools/pal.png')   # only the PAL
i=grey(192,192); h=176; k=f.resize((round(h*f.width/f.height),h),Image.LANCZOS); i.alpha_composite(k,((192-k.width)//2,8)); i.resize((48,48),Image.LANCZOS).convert('RGB').save('cia/icon48.png'); i.save('build/icon_big.png')
