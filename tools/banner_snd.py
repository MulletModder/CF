# The HOME Menu sound: our own bomb, a wind-up clock with a small two-note buzzer. "Tick-tock" pairs that speed up, then the latch snaps shut.
import numpy as np, wave
SR=22050; R=np.random.RandomState(5); o=np.zeros(int(2.75*SR))
def put(at,x,v=1): i=int(at*SR); x=x[:len(o)-i]; o[i:i+len(x)]+=x*v
def knock(f,d=.09): # gear on metal: a noise snap and three ringing partials
    u=np.arange(int(d*SR))/SR; n=R.randn(len(u)); n-=np.convolve(n,np.ones(6)/6,'same')
    return n*np.exp(-u*420)*.5+sum(np.sin(2*np.pi*f*k*u)*np.exp(-u*(70+k*22))/k for k in (1,2.76,5.4))
def buzz(f,d=.06): u=np.arange(int(d*SR))/SR; return (np.sin(2*np.pi*f*u)+.35*np.sin(4*np.pi*f*u+.6))*np.minimum(1,u*900)*np.exp(-u*34)
at,gap=.05,.42
for k in range(7):
    put(at,knock(1250),.8); put(at+gap*.5,knock(880),.65); put(at,buzz(740+k*22),.55); put(at+gap*.5,buzz(554+k*20),.35); at+=gap+.02; gap*=.84 if k else .92
end=at+.12
u=np.arange(int(.5*SR))/SR; put(end,knock(420,.2),1.2); put(end+.05,knock(1700,.12),.7); put(end,np.sin(2*np.pi*(62+50*np.exp(-u*30))*u)*np.exp(-u*9),1.0)
o=np.concatenate([o]); d=int(.055*SR); w=o.copy(); w[d:]+=o[:-d]*.16; w[2*d+300:]+=o[:-2*d-300]*.08   # a small room
w=np.tanh(w/np.abs(w).max()*1.5); w=w/np.abs(w).max()*.88; w[-600:]*=np.linspace(1,0,600)
f=wave.open('cia/banner.wav','wb'); f.setparams((1,2,SR,0,'NONE','')); f.writeframes((w*32767).astype('<i2').tobytes()); print(len(w)/SR,'s, end hit at',round(end,2))
