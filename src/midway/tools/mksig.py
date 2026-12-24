"""検索式の署名を、展開後のメモリ（work/dump.bin）から作る → src/sigs.h"""
import capstone,struct,os,re
from capstone.x86 import *
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
M=open('work/dump.bin','rb').read(); B=0x400000; END=B+len(M)
cs=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32); cs.detail=True
SIG=[('SETTEXT',0x90b2b0),('GLYPH',0x91d0e0),('SETOBJ',0x76b967),('LUALOAD',0x843dd0)]
# 1 バイトの書き換え（名前, 署名の先頭, 書き換える番地, 元, 新）
PAT=[('SUBDEF_RESET',0x768d60,0x768d63,0,1),('SUBDEF_LOAD',0x769af5,0x769b03,0,1),('SUBDEF_SAVE',0x76a223,0x76a23c,0,1),('SUBDEF_NEW',0x76af42,0x76af43,0x48,0x50),('MOVSUB_ENG',0x904928,0x90492c,0x74,0xeb)]
def masked(i):
    b=list(i.bytes); m=[1]*len(b)
    if i.group(X86_GRP_CALL) or i.group(X86_GRP_JUMP):
        if len(b)>=5 and b[0] in(0xe8,0xe9): m[1:5]=[0]*4
        elif len(b)==6 and b[0]==0x0f: m[2:6]=[0]*4
    for off,sz in((i.disp_offset,i.disp_size),(i.imm_offset,i.imm_size)):
        if off and sz==4 and B<=struct.unpack_from('<I',bytes(b),off)[0]<END: m[off:off+4]=[0]*4
    return b,m
out=[]
for n,a in SIG+[q[:2] for q in PAT]:
    p=[];m=[]
    for i in cs.disasm(M[a-B:a-B+400],a):
        x,y=masked(i); p+=x;m+=y
        rx=re.compile(b'(?='+b''.join(re.escape(bytes([c])) if k else b'.' for c,k in zip(p,m))+b')',re.S)
        if sum(m)>=24 and [z.start() for z in rx.finditer(M)]==[a-B]: break
    else: raise SystemExit('一意にならない '+n)
    out.append((n,' '.join('%02x'%c if j else '??' for c,j in zip(p,m)))); print(n,len(p),sum(m))
P=out[len(SIG):]; out=out[:len(SIG)]
for q in PAT: assert M[q[2]-B]==q[3],q
with open('src/sigs.h','w',encoding='utf-8') as f:
    f.write('/* tools/mksig.py が作る。手で直さない */\n#pragma once\ntypedef struct { const char *name, *pat; } Sig;\nenum { '+', '.join('S_'+o[0] for o in out)+', S_COUNT };\n#ifdef SIGS_TABLE\nstatic const Sig g_sigs[S_COUNT] = {\n'+''.join('    { "%s", "%s" },\n'%o for o in out)+'};\n/* 1 バイトの書き換え: 署名の先頭からの位置, 元, 新 */\ntypedef struct { Sig s; int off; unsigned char from, to; } Patch;\nstatic const Patch g_pat[] = {\n'+''.join('    { { "%s", "%s" }, %d, 0x%02x, 0x%02x },\n'%(o[0],o[1],q[2]-q[1],q[3],q[4]) for o,q in zip(P,PAT))+'};\n#endif\n')
