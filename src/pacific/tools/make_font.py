"""BIZ UDPゴシック Bold（OFL）→ build/BSPacific_JP/font.bin。左上 1024x256 はゲームの字形を実行時に写す場所として空けておく。
字の高さはゲームの単位で 26、画像は倍の細かさ（1 字 52 行）。訳文に使う字を全部入れ、残りの枠に第一水準を入れる"""
import os,struct,glob
from PIL import Image,ImageDraw,ImageFont
from fontTools.ttLib import TTFont
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(R); O='build/BSPacific_JP/'; os.makedirs(O,exist_ok=True)
F='font/BIZUDPGothic-Bold.ttf'; SZ=35; CH=52; CW=40; W,H=4096,2048; OW,OH=1024,256; f=ImageFont.truetype(F,SZ); cm=TTFont(F).getBestCmap()
have=set()
for n in('arial18','viper19'):
    d=open('work/x/fonts/%s.dat'%n,'rb').read(); s={struct.unpack_from('<H',d,6+24*i)[0] for i in range(struct.unpack_from('<H',d)[0])}; have=have&s if have else s
allg=set(have)|{0x20,10,13}
used=set()
for p in glob.glob(O+'*.tsv')+['src/names.c']: used|=set(open(p,encoding='utf-8').read())
base=[chr(c) for c in range(0x3041,0x30ff)]+list('、。「」『』【】〈〉《》〔〕・ー々〇　〜！？：；，．（）％＆＋－／＝［］～…―゠“”‘’×→←↑↓○●■□◆★')
j1=[bytes([a,b]).decode('euc_jp') for a in range(0xb0,0xd0) for b in range(0xa1,0xff) if not(a==0xcf and b>0xd3)]
d=open('work/x/fonts/arial18.dat','rb').read(); ar={struct.unpack_from('<H',d,6+24*i)[0] for i in range(struct.unpack_from('<H',d)[0])}
bad=[c for c in sorted(used) if ord(c)>126 and ord(c) not in cm and ord(c) not in ar]; print('フォントに無い字',bad)
slots=[(x,y) for y in range(0,H-CH+1,CH) for x in range(0 if y>=OH else OW,W-CW+1,CW)]
L=[]; s=set()
for c in sorted(used)+base+j1:
    o=ord(c)
    if c in s or o in allg or o<0x7f or o not in cm or (o in ar and c in used and o<0x2000): continue
    s.add(c); L.append(c)
nu=sum(c in used for c in L); print('使う字',nu,'枠',len(slots),'全部',len(L)); assert nu+100<len(slots); L=sorted(L[:len(slots)])
t,b=f.getbbox('国',anchor='ls')[1::2]; BASE=round(27.5-(t+b)/2)
im=Image.new('L',(W,H),0); dr=ImageDraw.Draw(im); rec=b''
for c,(x,y) in zip(L,slots):
    x0,y0,x1,y1=f.getbbox(c,anchor='ls') if c!='　' else (0,0,SZ,1); a=f.getlength(c) if c!='　' else SZ; adv=round(a/2+.5)
    if c!='　':
        assert BASE+y0>=1 and BASE+y1<=CH-1 and x1-x0<=CW-3,(c,x0,y0,x1,y1)
        dx=max(0,min(round((adv*2-a)/2),CW-1-x1)) if x0>=0 else -x0
        dr.text((x+dx,y+BASE),c,font=f,fill=255,anchor='ls')
    w=min(CW-1,adv*2); rec+=struct.pack('<HHHHHhhH',ord(c),x,y,w,CH,0,adv,round(w/2))
open(O+'font.bin','wb').write(b'BPJF'+struct.pack('<4H',W,H,len(L),26)+rec+im.tobytes()); print(len(L),'BASE',BASE); im.crop((1024,0,2048,320)).save('capture/fontjp.png')
