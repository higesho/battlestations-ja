"""text/tut/*.ja.txt ＋ fix.txt ＋ work/tut/seg.json → build/BSMidway_JP/voice.tsv"""
import json,re,os,glob
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
S=json.load(open('work/tut/seg.json',encoding='utf-8')); J={}
rd=lambda p:dict(l.strip().split('|',1) for l in open(p,encoding='utf-8') if '|' in l)
for p in glob.glob('text/tut/*.ja.txt'): J.update(rd(p))
F=rd('text/tut/fix.txt'); print('直しの鍵違い',[k for k in F if k not in J]); J.update(F)
for i,(a,b,t) in enumerate([(0,2.6,'全員聞け。ハート提督だ。'),(2.65,6.7,'見張りの報告では、かなりの規模の侵攻艦隊がこちらへ迫っている。'),(6.75,9.9,'輸送船が複数、それに護衛の駆逐艦もいる。'),(9.95,14.9,'PT-108、PT-109。君らの任務は、奴らを我々の海岸に近づけないことだ。')]):
    S.append({'id':f'am2.InvasionComes.{i+1}','v':'campaign/am2/am2_8_ha','s':a,'e':b,'en':''}); J[f'am2.InvasionComes.{i+1}']=t
o=['# 教官の語りの字幕。音声 TAB 開始秒 TAB 終了秒 TAB 訳']; miss=[]; lo=[]
for x in S:
    t=J.get(x['id'])
    if not t: miss.append(x['id']); continue
    if x['id'].startswith('t3.'): t=t.replace('部隊','ユニット')
    t=t.replace('地図画面','マップ画面').replace('地図','マップ').replace('見ての通り','見てのとおり').replace('全て','すべて').replace('チュートリアル','訓練').replace('講習','訓練').replace('講座','訓練')
    t=re.sub('、$','、',t); d=x['e']-x['s']
    if len(t)>42 or len(t)>d*9: lo.append((x['id'],len(t),round(d,1),t))
    o.append(f"{x['v']}\t{x['s']:.2f}\t{x['e']:.2f}\t{t}")
open('build/BSMidway_JP/voice.tsv','w',encoding='utf-8',newline='\r\n').write('\n'.join(o)+'\n')
print(len(o)-1,'訳なし',miss,'長い',lo)
