"""英日の表示幅を比べ、はみ出しそうな行を出す"""
import struct,re,sys,merge
from PIL import ImageFont
E=merge.en(); T=dict(l.split('\t',1) for l in open('../build/BSPacific_JP/text.tsv',encoding='utf-8').read().split('\n') if '\t' in l)
d=open('../work/x/fonts/arial18.dat','rb').read(); n=struct.unpack_from('<H',d)[0]; ar={}
for i in range(n):
    c,v0,u0,v1,u1,off,adv,w=struct.unpack_from('<HffffhhH',d,6+24*i)if 6+24*i+24<=len(d) else (0,)*8; ar[c]=adv
f=ImageFont.truetype('../font/BIZUDPGothic-Bold.ttf',35); C={}
def w(s):
    r=0
    for ch in s:
        o=ord(ch)
        if o in ar and (o<0x2000): r+=ar[o]; continue
        if ch not in C: C[ch]=round(f.getlength(ch)/2+.5)
        r+=C[ch]
    return r
if __name__=='__main__':
    for c in 'গজਪ−Ţ\x9e': print(repr(c),[k for k in T if c in T[k]][:4],[k for k in E if c in E[k]][:4])
    R=[]
    for k,e in E.items():
        j=T[k]
        if j==e or k.startswith('test.'): continue
        a=max(w(x) for x in re.split('##',e)); b=max(w(x) for x in re.split('##',j))
        if '#' in e and re.search('#[A-Z]',e): continue
        R.append((b/max(a,1),a,b,k,e,j))
    R.sort(reverse=True)
    S=[r for r in R if (r[0]>1.3 and r[2]>120) or (r[0]>1.12 and r[1]>300)]
    print(len(S)); [print('%.2f %d %d %s | %s | %s'%(r[0],r[1],r[2],r[3],r[4][:70],r[5][:60])) for r in S[:120]]
