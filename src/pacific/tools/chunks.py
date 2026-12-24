"""work/en.tsv から機械的に決まる分を除き、会話順に並べて text/chunks/cNN.tsv に分ける"""
import re,os,collections,glob
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(R)
rd=lambda p:[l.split('\t',1) for l in open(p,encoding='utf-8').read().split('\n') if '\t' in l]
spec={k for k,_ in rd('text/out/spec.tsv')}; A=rd('work/en.tsv')
strip=lambda v:re.sub(r'#[A-Za-z][\w.]*#','',v)
rows=[(k,v) for k,v in A if k not in spec and re.search('[A-Za-z]{2}',strip(v)) and not re.search(r'^\d+(h|min)$|^(km|mi|OK|N/A)$',v)]
def nk(s): return [int(x) if x.isdigit() else x for x in re.split(r'(\d+)',s)]
def grp(k):
    a,b=k.split('.',1)
    if a=='FE':
        p=b.split('_')[0]
        if p in('unitlib','weaponlib','tutoriallib','mtree','multi','opt'): return 'FE_'+p
        return 'FE_misc'
    if a=='ingame': return 'ingame'
    if a in('missionglobals','installer','trn1','trn2','trn3','trn4','trn'): return 'misc'
    return a
G=collections.OrderedDict()
for k,v in rows: G.setdefault(grp(k),[]).append((k,v))
for g,v in G.items():
    if re.match('(ijn|usn)',g):
        d=lambda k:(0 if 'date_loc' in k else 1 if 'dlg_intro' in k else 2 if 'dlg_' in k else 3)
        v.sort(key=lambda r:(d(r[0]),[str(x).zfill(5) if isinstance(x,int) else x for x in nk(r[0])] if d(r[0]) else []))
sz=lambda v:sum(len(x[1])+18 for x in v)
order=['FE_misc','FE_mtree','globals','FE_multi','FE_opt','FE_pc','FE_xbox','misc','FE_unitlib','FE_weaponlib','FE_tutoriallib','hints','ingame']+['ijn%02d'%i for i in range(1,15)]+['usn%02d'%i for i in range(1,15)]+['mp']+['mp%02d'%i for i in range(1,9)]
assert set(order)>=set(G),set(G)-set(order)
LIM=17000; L=[[]]
for g in order:
    v=G.get(g,[])
    if sz(v)>LIM*1.3:
        n=round(sz(v)/LIM+.3); t=sz(v)/n; 
        if L[-1]: L.append([])
        c=0
        for r in v:
            b=re.sub(r'_(d\d|title|pc|desc|name)$','',r[0])
            if c>=t and (not L[-1] or b!=re.sub(r'_(d\d|title|pc|desc|name)$','',L[-1][-1][0])): L.append([]); c=0
            L[-1].append(r); c+=len(r[1])+18
        L.append([]); continue
    if L[-1] and sz(L[-1])+sz(v)>LIM*1.15: L.append([])
    L[-1]+=v
L=[x for x in L if x]
for p in glob.glob('text/chunks/*.tsv'): os.remove(p)
for i,v in enumerate(L,1):
    open('text/chunks/c%02d.tsv'%i,'w',encoding='utf-8',newline='\n').write(''.join('%s\t%s\n'%r for r in v)); print('c%02d'%i,len(v),sz(v),v[0][0],v[-1][0])
print('計',sum(map(len,L)),len(rows),'対象外',[ (k,v) for k,v in A if k not in spec and (k,v) not in set(rows)][:60])
