# compares what each console saw: for every guest line, the host's line at the same match time
import sys,re
def load(f):
    o=[]
    for l in open(f,errors='replace'):
        if l.startswith('POS '):
            p=l.split(); o.append((float(p[1]),{x.rsplit(':',1)[0]:list(map(float,x.rsplit(':',1)[1].split(','))) for x in p[2:]}))
    return o
H=load(sys.argv[1])
for g in sys.argv[2:]:
    n=0;hp=0;al=0;far=[];k=0
    for t,P in load(g):
        a=[h for h in H if h[0]<=t]; b=[h for h in H if h[0]>t]
        if not a or not b or b[0][0]-a[-1][0]>1: continue
        n+=1; q=(t-a[-1][0])/(b[0][0]-a[-1][0]+1e-9)
        for m,v in P.items():
            if m not in a[-1][1] or m not in b[0][1]: hp+=1; continue
            x,y=a[-1][1][m],b[0][1][m]
            if x[3]!=y[3] or abs(x[0]-y[0])+abs(x[1]-y[1])>4: continue
            k+=1; al+=v[3]!=x[3]; far.append(((v[0]-x[0]-(y[0]-x[0])*q)**2+(v[1]-x[1]-(y[1]-x[1])*q)**2)**.5)
    far.sort(); print(g,'samples',n,'unknown names',hp,'alive differs',al,'of',k,'distance median %.2f 95%% %.2f max %.2f'%(far[len(far)//2],far[int(len(far)*.95)],far[-1]) if far else 'nothing')
