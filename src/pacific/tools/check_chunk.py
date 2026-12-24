import sys,re,os
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def rd(p): return [l.split('\t',1) for l in open(p,encoding='utf-8').read().split('\n') if l]
KEEP=set('GameSpy Xbox LIVE Live Eidos Logitech Saitek RumblePad Freedom Extreme Dolby Digital Surround Ping Battlestations Pacific Midway Interactive Limited Mission Control NarrativeParam ICON HVAR ABDA'.split())
def tok(s): return sorted(re.findall(r'#[A-Za-z][\w.]*#|[\u0080-\u00a5\u0162\u0400-\u04ff\u0880-\u0bff]|%[\d.]*[sdufc%]|\\n',s))
def chk(k,e,j):
    b=[]
    if tok(e)!=tok(j): b.append('記号が違う %s -> %s'%(tok(e),tok(j)))
    f=lambda s:re.sub(r'#[A-Za-z][\w.]*#','',s).count('##')
    if f(e)!=f(j): b.append('## の数 %d -> %d'%(f(e),f(j)))
    if not j.strip(): b.append('空')
    c=re.sub(r'#[A-Za-z][\w.]*#|%[\d.]*[sdufc%]|\\n','',j)
    if not re.search('[\u3040-\u30ff\u4e00-\u9fff]',c) and len(re.sub('[^a-z]','',e))>4: b.append('日本語がない: '+j[:50])
    w=[x for x in re.findall('[A-Za-z]{4,}',c) if x not in KEEP]
    if w: b.append('英語が残る: %s'%w)
    if re.search('[\uac00-\ud7a3\ufffd]',j): b.append('変な字')
    if re.search('[—―]',j): b.append('ダッシュ')
    if re.search(r'[!?]',c): b.append('半角の !?')
    if re.search('ジャップ',j): b.append('蔑称')
    if 'dlg_' in k and len(j)>50: b.append('字幕が長い %d'%len(j))
    if re.search(r'[:] $',e) and not j.rstrip().endswith(('：',':')): b.append('末尾のコロンがない')
    d=lambda s:sorted(re.findall(r'\d+',re.sub(r'#[A-Za-z][\w.]*#','',s)))
    if len(e)<400 and d(e)!=d(j) and set(d(e))-set(d(j)) and len(d(e))<6: b.append('数字を確認 %s -> %s'%(d(e),d(j)))
    return b
if __name__=='__main__':
    for n in sys.argv[1:]:
        s=rd(R+'/text/chunks/%s.tsv'%n);o=rd(R+'/text/out/%s.tsv'%n);d={x[0]:x[1] for x in o if len(x)==2};k=0
        for x in o:
            if len(x)!=2: print('TAB がない行',x);k+=1
        for i,e in s:
            if i not in d: print(i,'抜け');k+=1;continue
            for m in chk(i,e,d[i]): print(i,m);k+=1
        for i in d:
            if i not in dict(s): print(i,'余分な ID');k+=1
        print(n,'行',len(s),'訳',len(d),'問題',k)
