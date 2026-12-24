import sys,struct
def load(p,raw=False):
    d=open(p,'rb').read(); r=[]; p=2 if d[:2]==b'\xff\xfe' else 0
    while p<len(d):
        while p<len(d) and d[p] in (0,10,13): p+=1
        a=d.find(b' ',p)
        if a<0: break
        b=d.index(b' ',a+1); k=d[p:b].decode('latin1'); q=b+1; e=q; t=[]
        while e+1<len(d):
            c=d[e]|d[e+1]<<8; e+=2
            if c==0x0d00: break
            t.append(c)
        while t and t[-1] in (0x0a00,10): t.pop()
        t=[13 if c==0x0d00 else c for c in t]
        r.append((k,struct.pack('<%dH'%len(t),*t).decode('utf-16le','replace'))); p=e
    return r
if __name__=='__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    L='../work/pkg/lockit/'
    en=dict(load(L+'english.lan')); ja=dict(load(L+'future/japanese.lan')); au=dict(load(L+'englishauthentic.lan'))
    print(len(en),len(ja),len(au)); 
    miss=[k for k in en if k not in ja]; print('missing',len(miss)); print('extra',len([k for k in ja if k not in en]))
    same=[k for k in en if k in ja and ja[k]==en[k]]; print('same',len(same))
    asc=[k for k in en if k in ja and ja[k]!=en[k] and all(ord(c)<0x250 for c in ja[k])]; print('ascii-diff',len(asc),asc[:20])
    import collections
    f=lambda ks:collections.Counter(k.split()[0].split('.')[0] for k in ks).most_common(50)
    print(f(en)); print('miss',f(miss)); print('same',f(same))
    odd=set(c for k in en for c in en[k] if ord(c)>126 or ord(c)<32); print(sorted(odd))
    odd=sorted(set(c for k in ja for c in ja[k])); print(len(odd),''.join(odd)[:200])
    import random; random.seed(3)
    for k in random.sample([k for k in en if k in ja and ja[k]!=en[k]],60): print('-',k,'|',en[k],'|',ja[k])
    print('authentic diff',[k for k in en if au.get(k)!=en[k]][:30],len([k for k in en if au.get(k)!=en[k]]))
