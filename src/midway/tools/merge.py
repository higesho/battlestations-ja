"""text/out/*.tsv + text/rev/*.tsv + text/fixes.tsv → build/BSMidway_JP/text.tsv（鍵 TAB 訳）。原文は配布物に入れない"""
import re,os,glob,sys
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def rd(p): return [l.split('\t',1) for l in open(p,encoding='utf-8-sig').read().split('\n') if '\t' in l and l[0]!='#']
def unify(k,e,j):
    j=re.sub(r'([！？]) +(?=[^ -~])',r'\1',j)
    j=re.sub(r'(?<!…)…(?!…)','……',j); j=j.replace('...','……').replace('\u301c','～')
    return j
def load():
    t={}
    for p in sorted(glob.glob(R+'/text/out/*.tsv')): t.update(rd(p))
    for p in sorted(glob.glob(R+'/text/rev/*.tsv')):
        for l in open(p,encoding='utf-8-sig').read().split('\n'):
            q=l.split('\t')
            if len(q)>=2 and q[0] in t: t[q[0]]=q[1]
    E=en()
    for k in t: t[k]=unify(k,E.get(k,''),t[k])
    if os.path.exists(R+'/text/fixes.tsv'): t.update(rd(R+'/text/fixes.tsv'))
    return t
def en(): return dict(rd2(R+'/work/en.tsv')+rd2(R+'/work/en_dlc.tsv'))
def rd2(p): return [l.split('\t',1) for l in open(p,encoding='utf-8').read().split('\n') if '\t' in l]
if __name__=='__main__':
    E=en(); T=load(); o=[]; miss=[]
    for k,e in E.items():
        j=T.get(k)
        if j is None:
            j=e
            if re.search('[A-Za-z]{2}',re.sub('#[A-Za-z][\w.]*#','',e)) and not k.startswith('test.'): miss.append(k)
        else:
            if e.startswith(' ') and not j.startswith(' '): j=' '+j if k.endswith(('killed','compl')) else j
            if re.search(r': $',e): j=j.rstrip()
        if k.startswith('test.'): j='-'
        o.append(k+'\t'+j)
    os.makedirs(R+'/build/BSMidway_JP',exist_ok=True)
    open(R+'/build/BSMidway_JP/text.tsv','w',encoding='utf-8',newline='\n').write('# Battlestations: Midway 日本語化パッチの訳文。2 列目を書き換えると、次の起動から反映される（鍵は変えない。## は改行、#Mission…# や ¢ £ はボタンの絵やキー名）\n'+'\n'.join(o)+'\n')
    print('訳',len(o),'訳なし',len(miss),miss[:40])
