# Writes the boxes of the map into host/walls.h, so that the test partner is a single file. Run in the project folder.
import struct
d=open('romfs/map.bin','rb').read(); n=struct.unpack('<i',d[:4])[0]; f=struct.unpack(f'<{n*6}f',d[12:12+n*24])
open('host/walls.h','w').write(f'#define NWALLS {n}\nstatic float WALLS[NWALLS*6]={{'+','.join('%.9g'%x+('f' if '.' in '%.9g'%x or 'e' in '%.9g'%x else '') for x in f)+'};\n')
