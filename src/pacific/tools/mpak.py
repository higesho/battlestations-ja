import struct,zlib,sys,os
def read_toc(path):
    f=open(path,'rb'); h=f.read(16)
    assert h[:4]==b'MPAK',path
    a,b,n,m=struct.unpack('<IIHH',h[4:16])
    toc=f.read(a); 
    p=4 if toc[:4]==b'TOC\0' else 0
    out=[]
    for i in range(n):
        es,cs,us,fl,nl=struct.unpack('<HIIBB',toc[p:p+12]); name=toc[p+12:p+12+nl].decode('latin1')
        q=p+12+nl+1; cnt,=struct.unpack('<H',toc[q:q+2]); off=struct.unpack('<%dI'%cnt,toc[q+2:q+2+4*cnt])
        out.append((name,cs,us,fl,off)); p=q+2+4*cnt
    return f,16+a+b,out
def extract(path,want=None):
    f,base,toc=read_toc(path)
    for name,cs,us,fl,off in toc:
        if want and not want(name): continue
        f.seek(base+off[0]); d=f.read(cs)
        if fl:
            try: d=zlib.decompress(d)
            except Exception: d=zlib.decompress(d,-15)
        assert len(d)==us,(name,len(d),us)
        yield name,d
if __name__=='__main__':
    f,b,t=read_toc(sys.argv[1]); print(hex(b),len(t))
    for x in t[:20]: print(x); 
    f.seek(b); print(f.read(64))
