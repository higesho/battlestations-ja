import struct,zlib
def toc(d):
    assert d[:4]==b'MPAK' and d[16:20]==b'TOC\0'
    n=struct.unpack_from('<H',d,12)[0]; p=20; r=[]
    for _ in range(n):
        if d[p:p+4] in(b'STOC',b'RAWD'): break
        l,c,u=struct.unpack_from('<HII',d,p); nl=d[p+11]; nm=d[p+12:p+12+nl].decode('latin1'); k,o=struct.unpack_from('<HI',d,p+2+l); r.append((nm,c,u,o,k)); p+=2+l+2+4*k
    return r,d.find(b'RAWD',p)
def data(d,e,b):
    x=d[b+e[3]:b+e[3]+e[1]]; 
    if e[1]!=e[2] or x[:2]==b'\x78\x9c':
        try: x=zlib.decompress(x,-15 if x[:2]!=b'\x78\x9c' else 15)
        except zlib.error: print('NG',e)
    if e[0].endswith('.mwz') and x[4:6]==b'\x78\x9c': x=zlib.decompress(x[4:])
    return x
if __name__=='__main__':
    import glob,os,re,sys
    out='_jp/work/pak'; seen={}
    for f in sorted(glob.glob('mpak/*.mpak')+glob.glob('dlc/*/mpak/*.mpak')):
        with open(f,'rb') as g: h=g.read(8<<20)
        r,b=toc(h); full=None; k=0
        for e in r:
            if re.search(r'\.(lua|mwz|lan|lng|lanx|txt|dat|abc|mws|def|enums|scn)$|font',e[0],re.I):
                k+=1; nm=e[0].lower()
                if full is None: full=open(f,'rb').read()
                x=data(full,e,b); key=(nm,hash(x))
                if key in seen: continue
                seen[key]=1; p=out+'/'+os.path.basename(f)[:-5]+'/'+nm; os.makedirs(os.path.dirname(p),exist_ok=True); open(p,'wb').write(x)
        print(os.path.basename(f),len(r),b,k)
