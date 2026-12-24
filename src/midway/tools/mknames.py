import os; os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import names_list as N
d={}
for x in open('text/names_src.txt',encoding='utf-8').read().replace('\n','|').split('|'):
    if '=' in x: a,b=x.split('=',1); d[a.strip()]=b.strip()
open('build/BSMidway_JP/names.tsv','w',encoding='utf-8',newline='\n').write('# 画面に直接出る艦名・話者名など（英語 TAB 日本語）\n'+''.join(f'{a}\t{b}\n' for a,b in sorted(d.items())))
print(len(d),'訳なし:',[s for s in sorted(N.S) if s not in d and len(s)>1])
f=open('tools/make_font.py',encoding='utf-8').read(); print('names' in f)
