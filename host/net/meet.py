# Stand-in for the public meeting points, for tests: a tiny MQTT broker (tcp) and STUN servers (udp).
# meet.py BIND_IP MQTT_PORT STUN_PORT STUN_PORT2
import socket,struct,sys,threading
ip,mp,s1,s2=sys.argv[1],*map(int,sys.argv[2:5]); subs=[]; lock=threading.Lock()
def stun(port):
    s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM); s.bind((ip,port))
    while 1:
        d,a=s.recvfrom(2048)
        if len(d)<20 or d[:2]!=b'\0\1': continue
        x=struct.pack('>BBH',0,1,a[1]^0x2112)+bytes(p^q for p,q in zip(socket.inet_aton(a[0]),b'\x21\x12\xa4\x42'))
        s.sendto(b'\1\1'+struct.pack('>H',12)+d[4:20]+struct.pack('>HH',0x20,8)+x,a)
def rd(c,n):
    b=b''
    while len(b)<n:
        q=c.recv(n-len(b))
        if not q: raise EOFError
        b+=q
    return b
def client(c):
    try:
        while 1:
            h=rd(c,1)[0]; l=k=0
            while 1:
                b=rd(c,1)[0]; l|=(b&127)<<k; k+=7
                if b<128: break
            p=rd(c,l); t=h>>4
            if t==1: assert p[:7]==b'\0\4MQTT\4'; c.sendall(b'\x20\2\0\0')
            if t==8:
                n=struct.unpack('>H',p[2:4])[0]
                with lock: subs.append((p[4:4+n],c))
                print('sub',p[4:4+n].decode(),flush=True); c.sendall(b'\x90\3'+p[:2]+b'\0')
            if t==12: c.sendall(b'\xd0\0')
            if t==3:
                n=struct.unpack('>H',p[:2])[0]; print('pub',p[2:2+n].decode(),len(p)-2-n,flush=True)
                r=bytes([0x30]); q=l
                while 1:
                    b=q&127; q>>=7; r+=bytes([b|(128 if q else 0)])
                    if not q: break
                with lock: L=[s for s in subs if s[0]==p[2:2+n]]
                for _,o in L:
                    try: o.sendall(r+p)
                    except OSError: pass
    except (EOFError,OSError): pass
    with lock: subs[:]=[s for s in subs if s[1] is not c]
    c.close()
for p in (s1,s2): threading.Thread(target=stun,args=(p,),daemon=True).start()
L=socket.socket(); L.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1); L.bind((ip,mp)); L.listen(50)
while 1: c,_=L.accept(); threading.Thread(target=client,args=(c,),daemon=True).start()
