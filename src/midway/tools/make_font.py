"""BIZ UDPゴシック Bold（OFL）→ build/BSMidway_JP/font.bin。左上はゲームの字形を実行時に写す場所として空けておく"""
import os,struct,glob,sys
import numpy as np
from PIL import Image,ImageDraw,ImageFont
from fontTools.ttLib import TTFont
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(R); O='build/BSMidway_JP/'
F='font/BIZUDPGothic-Bold.ttf'; SZ=41; CH=64; W,H=4096,2048; OW,OH=1024,512; CW=46; f=ImageFont.truetype(F,SZ); cm=TTFont(F).getBestCmap()
d=open('../Fonts/Batang2_24.dat','rb').read(); have={struct.unpack_from('<H',d,6+24*i)[0] for i in range(struct.unpack_from('<H',d)[0])}|{0x20,10,13}
used=set()
for p in glob.glob(O+'*.tsv')+['src/names.c']: used|=set(open(p,encoding='utf-8').read())
base=[chr(c) for c in range(0x3041,0x30ff)]+list('、。「」『』【】〈〉《》〔〕・ー々〇　〜！？：；，．（）％＆＋－／＝［］～…―゠“”‘’×→←↑↓○●■□◆★')
j1=[bytes([a,b]).decode('euc_jp') for a in range(0xb0,0xd0) for b in range(0xa1,0xff) if not(a==0xcf and b>0xd3)]
used={c for c in used if not 0x400<=ord(c)<0x500 and not 0x7f<=ord(c)<0xa0}
bad=[c for c in used if ord(c)>126 and ord(c) not in cm and ord(c) not in have]; print('フォントに無い字',bad)
slots=[(x,y) for y in range(0,H,CH) for x in range(0 if y>=OH else OW,W-CW+1,CW)]
L=[]; s=set()
for c in sorted(used)+base+j1:
    o=ord(c)
    if c in s or o in have or o<0x7f or o not in cm: continue
    s.add(c); L.append(c)
nu=sum(c in used for c in L); print('使う字',nu,'枠',len(slots)); assert nu+200<len(slots); L=sorted(L[:len(slots)])
t,b=f.getbbox('国',anchor='ls')[1::2]; BASE=round(32.5-(t+b)/2)
im=Image.new('L',(W,H),0); dr=ImageDraw.Draw(im); rec=b''
for c,(x,y) in zip(L,slots):
    a=f.getlength(c) if c!='　' else SZ; x0,y0,x1,y1=f.getbbox(c,anchor='ls')
    if c!='　':
        assert BASE+y0>=1 and BASE+y1<=CH-1 and x1-x0<=CW-3,(c,x0,y0,x1,y1); dr.text((x+2-x0,y+BASE),c,font=f,fill=255,anchor='ls')
    w=min(CW-1,x1-x0+4); rec+=struct.pack('<HHHhhH',ord(c),x,y,x0-2,round(a+1),w)
open(O+'font.bin','wb').write(b'BMJF'+struct.pack('<4H',W,H,len(L),CH)+rec+im.tobytes()); print(len(L)); im.crop((1024,0,2048,320)).save('capture/fontjp.png')
