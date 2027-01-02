"""Unpacks a single-volume InstallShield 5 cabinet (replaces unshield for the game disc).  is5.py <DATA1.CAB> <existing output folder>
Folder names inside the cabinet are dropped; split or obfuscated files are not supported."""
import sys,struct,zlib,os
b=open(sys.argv[1],'rb').read(); out=sys.argv[2]
u=lambda o:struct.unpack_from('<I',b,o)[0]
D=u(12); T=D+u(D+12); nd=u(D+0x1c); nf=u(D+0x28)
s=lambda o:b[T+o:b.index(b'\0',T+o)].decode('latin-1')
bad=0
for i in range(nf):
    p=T+u(T+4*(nd+i))
    name,di=struct.unpack_from('<II',b,p); fl,=struct.unpack_from('<H',b,p+8); ex,cs=struct.unpack_from('<II',b,p+10); off=u(p+38)
    if fl&8 or not ex: continue
    n=s(name); d=b[off:off+cs]; assert not fl&3,(n,fl)
    if fl&4:
        r=[];q=0
        while q<cs:
            l,=struct.unpack_from('<H',d,q); r.append(zlib.decompressobj(-15).decompress(d[q+2:q+2+l])); q+=2+l
        d=b''.join(r)
    if len(d)!=ex: print(n,ex,'BAD %d, not written'%len(d)); bad+=1; continue
    print(n,ex,'ok')
    open(os.path.join(out,os.path.basename(n.replace('\\','/'))),'wb').write(d)
sys.exit(1 if bad else 0)
