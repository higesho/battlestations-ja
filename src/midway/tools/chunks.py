"""work/en.tsv + en_dlc.tsv → text/chunks/cNN.tsv（会話順に並べ直し、まとまりごとに）"""
import re,os,collections
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def rd(p): return [l.split('\t',1) for l in open(p,encoding='utf-8').read().split('\n') if '\t' in l]
A=rd(R+'/work/en.tsv')+rd(R+'/work/en_dlc.tsv'); spec={k for k,_ in rd(R+'/text/out/spec.tsv')}
SKIP=re.compile(r'test\.|FE\.unitlib_.*_d[12]$')
rows=[(k,v) for k,v in A if k not in spec and not k.startswith('test.') and re.search('[A-Za-z]',re.sub('#[A-Za-z][\w.]*#','',v))]
def base(k):
    m=re.match(r'(.*?)_?(?:frag|f)(\d+)$',k); return (m[1],int(m[2])) if m else (k,0)
def grp(k):
    s=k.split('.')[0]
    if s=='movie': return 'movie_hd' if k.endswith('_HD') else 'movie'
    if s=='FE':
        p=k[3:].split('_')[0]
        if p=='unitlib': return 'lib3' if re.search('_d3$',k) else 'libn'
        if p in('bg','bri','credits'): return 'bg'
        if p=='ribbons': return 'rib'
        if p in('opt','multi'): return p
        return 'fe'
    if s=='globals': return 'globals'
    if re.match(r'am\d',s): return 'am%02d'%int(s[2:])
    if re.match(r't\d',s): return 't%02d'%int(s[1:])
    if s in('mm','missionglobals') or s.startswith(('mm','dmm')): return 'mm'
    if s.startswith(('sc','pc','subc','dsc')): return 'ch'
    return s
G=collections.OrderedDict()
for k,v in rows: G.setdefault(grp(k),[]).append((k,v))
for g,v in G.items():
    o={}
    for i,(k,_) in enumerate(v): o.setdefault(base(k)[0],i)
    if g.startswith('am'): v.sort(key=lambda r:('dlg_' not in r[0],o[base(r[0])[0]],base(r[0])[1]))
    elif g=='movie': v.sort(key=lambda r:(base(r[0])[0],base(r[0])[1]))
    elif g=='ch' or g=='mm': v.sort(key=lambda r:(r[0].split('.')[0],))
    else: v.sort(key=lambda r:(o[base(r[0])[0]],base(r[0])[1]))
def half(g,n):
    v=G.pop(g);t=sum(len(x[1])+15 for x in v);out=[[]];c=0
    for x in v:
        if c>=t*len(out)/n and base(x[0])[0]!=base(out[-1][-1][0])[0]: out.append([])
        out[-1].append(x); c+=len(x[1])+15
    return out
L=[]
L+=half('movie',2); L[0:0]=[]; L[1]=L[1]+G.pop('movie_hd')
am=sorted(k for k in G if k[:2]=='am')
for a in(am[:3],am[3:6],am[6:9],am[9:]): L.append(sum((G.pop(k) for k in a),[]))
L.append(G.pop('ingame')); L+=half('lib3',5)
L.append(G.pop('bg')); L.append(G.pop('rib')+G.pop('libn')+G.pop('fe'))
tt=sorted(k for k in G if re.match('t\d\d',k))
L.append(sum((G.pop(k) for k in tt[:5]),[])); L.append(sum((G.pop(k) for k in tt[5:]),[]))
L.append(G.pop('ch')); L.append(G.pop('mm')+G.pop('globals')); L.append(G.pop('opt')+G.pop('multi')); L.append(G.pop('FE_pc')+sum((G.pop(k) for k in list(G)),[]))
os.makedirs(R+'/text/chunks',exist_ok=True)
for i,v in enumerate(L,1):
    open(R+'/text/chunks/c%02d.tsv'%i,'w',encoding='utf-8',newline='\n').write(''.join('%s\t%s\n'%r for r in v))
    print('c%02d'%i,len(v),sum(len(x[1]) for x in v),v[0][0],v[-1][0])
print('計',sum(map(len,L)),'/',len(rows),'対象外',len(A)-len(rows))
