"""検索式の署名を bsp.exe から作る → src/sigs.h"""
import capstone,struct,os,re
from capstone.x86 import *
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
M=open('../bsp.exe','rb').read()[:0x8e2000]; B=0x400000; END=0x1200000
cs=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32); cs.detail=True
SIG=[('SETTEXT',0xaba8d0),('GLYPH',0xad4480),('KEY',0xbb9a88)]
def masked(i):
    b=list(i.bytes); m=[1]*len(b)
    if i.group(X86_GRP_CALL) or i.group(X86_GRP_JUMP):
        if len(b)>=5 and b[0] in(0xe8,0xe9): m[1:5]=[0]*4
        elif len(b)==6 and b[0]==0x0f: m[2:6]=[0]*4
    for off,sz in((i.disp_offset,i.disp_size),(i.imm_offset,i.imm_size)):
        if off and sz==4 and B<=struct.unpack_from('<I',bytes(b),off)[0]<END: m[off:off+4]=[0]*4
    return b,m
out=[]
for n,a in SIG:
    p=[];m=[]
    for i in cs.disasm(M[a-B:a-B+400],a):
        x,y=masked(i); p+=x;m+=y
        if sum(m)<18: continue
        rx=re.compile(b'(?='+b''.join(re.escape(bytes([c])) if k else b'.' for c,k in zip(p,m))+b')',re.S)
        if [z.start() for z in rx.finditer(M)]==[a-B]: break
    else: raise SystemExit('一意にならない '+n)
    out.append((n,' '.join('%02x'%c if j else '??' for c,j in zip(p,m)))); print(n,len(p),sum(m),out[-1][1])
with open('src/sigs.h','w',encoding='utf-8') as f:
    f.write('/* tools/mksig.py が作る。手で直さない */\n#pragma once\ntypedef struct { const char *name, *pat; } Sig;\nenum { '+', '.join('S_'+o[0] for o in out)+', S_COUNT };\n#ifdef SIGS_TABLE\nstatic const Sig g_sigs[S_COUNT] = {\n'+''.join('    { "%s", "%s" },\n'%o for o in out)+'};\n#endif\n')
