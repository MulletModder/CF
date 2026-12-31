# joins what the PALs say into one file: python3 tools/talk/build.py romfs/dialogue.txt
# kinds.txt: every kind of PAL (from PAL Sports); match.txt: lines about a match, for ordinary PALs; me.txt: what your own PAL can say
import sys,os
D=os.path.dirname(os.path.abspath(__file__)); out=[]
for f in ('me.txt','match.txt'): out+=[l.rstrip('\n') for l in open(D+'/'+f) if l.strip()]
k=None
for l in open(D+'/kinds.txt',encoding='utf-8'):
    l=l.rstrip('\n').replace('Å','A')
    if not l: continue
    if l[0]=='@': k=l[1:].split(' ')[0]; continue
    c,*L=l.split('|')
    if c in ('arrive','greet') or k=='conqueror' and c=='idle': continue
    out.append('[%s.%s]'%(k,c)); out+=L
assert all(len(x)<90 and all(31<ord(c)<127 for c in x) for x in out)
open(sys.argv[1],'w').write('\n'.join(out)+'\n'); print(len(out),'lines')
