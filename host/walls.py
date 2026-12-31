# Writes the boxes of both maps into host/walls.h, so that the test partner is a single file. Run in the project folder.
import struct
o=''
for k,name in enumerate(('map','aurora')):
    d=open(f'romfs/{name}.bin','rb').read(); n=struct.unpack('<i',d[:4])[0]; f=struct.unpack(f'<{n*6}f',d[12:12+n*24])
    o+=f'#define NWALLS{k} {n}\nstatic float WALLS{k}[NWALLS{k}*6]={{'+','.join('%.9g'%x+('f' if '.' in '%.9g'%x or 'e' in '%.9g'%x else '') for x in f)+'};\n'
open('host/walls.h','w').write(o)
