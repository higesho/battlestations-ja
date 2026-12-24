# 配布用 zip を作る。試験版の DLL、原文の混入、proxy の抜けがあれば止まる
import zipfile,os,sys,pefile,hashlib,merge
J=os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\','/')
d=open(J+'/build/winmm.dll','rb').read()
for b in ('_jp','cmd.txt','drawn.txt','overlay.txt','log.txt','BPJP_TEST','BPJP_HOME','BPJP_EN','SteamLibrary'):
    for c in('latin1','utf-16le'):
        if b.encode(c) in d: sys.exit('試験用の語が残っている: '+b)
pe=pefile.PE(data=d); q=pefile.PE('C:/Windows/SysWOW64/winmm.dll')
def ex(p): return {(e.name or b'#%d'%e.ordinal) for e in p.DIRECTORY_ENTRY_EXPORT.symbols}
print('exports',len(ex(pe)),'本物',len(ex(q)),'不足',ex(q)-ex(pe)); assert not ex(q)-ex(pe)
assert pe.FILE_HEADER.Machine==0x14c and hasattr(pe,'VS_VERSIONINFO') and not any(s.Characteristics&0xA0000000==0xA0000000 for s in pe.sections)
E=merge.en(); T=dict(l.split('\t',1) for l in open(J+'/build/BSPacific_JP/text.tsv',encoding='utf-8').read().split('\n') if '\t' in l)
same=[k for k in E if T.get(k)==E[k]]; long=[k for k in same if len(E[k].split())>=4]
print('英文と同じ行',len(same),'うち4語以上',[(k,E[k][:50]) for k in long])
class Cp(zipfile.ZipInfo):   # 日本語のファイル名は cp932 のまま入れ、UTF-8 フラグは立てない
    def _encodeFilenameFlags(self): return self.filename.encode('cp932'),self.flag_bits&~0x800
t=open(J+'/release/readme.src.txt',encoding='utf-8').read().replace('\r','')
o=J+'/release/BattlestationsPacific_JP.zip'
with zipfile.ZipFile(o,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
    z.write(J+'/build/winmm.dll','winmm.dll')
    for f in('text.tsv','names.tsv','font.bin'): z.write(J+'/build/BSPacific_JP/'+f,'BSPacific_JP/'+f)
    i=Cp('読んでください.txt'); i.compress_type=8; i.date_time=(2026,12,24,8,0,0)
    z.writestr(i,b'\xef\xbb\xbf'+t.replace('\n','\r\n').encode())
    z.write(J+'/font/OFL.txt','BSPacific_JP/OFL.txt'); z.write(J+'/src/minhook/LICENSE.txt','BSPacific_JP/MinHook-LICENSE.txt')
raw=open(o,'rb').read(); print(o,len(raw),hashlib.sha256(raw).hexdigest())
for i in zipfile.ZipFile(o).infolist(): print(i.filename.encode('cp437','ignore').decode('cp932') if i.filename[0]>'\x7f' else i.filename,i.file_size)
