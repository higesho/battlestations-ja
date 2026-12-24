"""text/out/*.tsv + text/rev/*.tsv + text/fixes.tsv → build/BSPacific_JP/text.tsv（鍵 TAB 訳）。原文は配布物に入れない"""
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
    E=en(); grp={}
    for k in t: grp.setdefault((E.get(k),t[k]),[]).append(k)
    GRP={k:v for v in grp.values() for k in v}
    REJ={l.split('\t')[0] for l in open(R+'/text/reject.txt',encoding='utf-8').read().split('\n')} if os.path.exists(R+'/text/reject.txt') else set()
    for p in sorted(glob.glob(R+'/text/rev/*.tsv')):
        for l in open(p,encoding='utf-8-sig').read().split('\n'):
            q=l.split('\t')
            if len(q)>=2 and q[0] in t and q[0] not in REJ:
                for k in GRP.get(q[0],[q[0]]): t[k]=q[1]
    E=en()
    for k in t: t[k]=unify(k,E.get(k,''),t[k])
    if os.path.exists(R+'/text/fixes.tsv'): t.update(rd(R+'/text/fixes.tsv'))
    return t
def en(): return dict(rd2(R+'/work/en.tsv'))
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
        if k.startswith('test.') or 'icontest' in k: j='-'
        o.append(k+'\t'+j)
    x=R+'/text/extra.tsv'          # 英語版の文章ファイルに無く、鍵の名前がそのまま出てしまうもの
    if os.path.exists(x): o+=[l for l in open(x,encoding='utf-8').read().split('\n') if '\t' in l and l.split('\t')[0] not in E]
    os.makedirs(R+'/build/BSPacific_JP',exist_ok=True)
    open(R+'/build/BSPacific_JP/text.tsv','w',encoding='utf-8',newline='\n').write('# Battlestations: Pacific 日本語化パッチの訳文。2 列目を書き換えると、次の起動から反映される（鍵は変えない。## は改行、#Mission…# #Control…# や変わった記号はボタンの絵やキー名）\n'+'\n'.join(o)+'\n')
    print('訳',len(o),'訳なし',len(miss),miss[:40])
