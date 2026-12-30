# HOME Menu icon and banner, cut from the game's own test pictures
from PIL import Image, ImageDraw, ImageFont, ImageEnhance
f=lambda s:(lambda t:(t.set_variation_by_axes([900]),t)[1])(ImageFont.truetype('tools/Rubik.ttf',s))
# the icon (cia/icon48.png) is finished art now, only the banner is redrawn
b=Image.open('build/1title.ppm').crop((40,62,360,222)).resize((256,128),Image.LANCZOS).convert('RGBA'); d=ImageDraw.Draw(b)
d.text((128,20),'FIZZKEG',font=f(40),fill=(250,196,64),stroke_width=4,stroke_fill=(60,24,16),anchor='mm'); b.save('cia/banner.png')
import wave,numpy as np
x=np.concatenate([np.fromfile('romfs/smoke.pcm','<i2')//2,np.fromfile('romfs/win.pcm','<i2')]); w=wave.open('cia/banner.wav','wb'); w.setparams((1,2,22050,0,'NONE','')); w.writeframes(x.astype('<i2').tobytes()); w.close()
