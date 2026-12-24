# 配布用 zip を作る。試験版の DLL、原文の混入、proxy の抜けがあれば止まる
import zipfile,os,sys,re,pefile,hashlib
J=os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\','/')
d=open(J+'/build/winmm.dll','rb').read()
for b in ('_jp','cmd.txt','drawn.txt','inj.txt','log.txt','BMJP_TEST','BMJP-TEST','BMJP_HOME','BMJP_EN','SteamLibrary','SteamPID'):
    for c in('latin1','utf-16le'):
        if b.encode(c) in d: sys.exit('試験用の語が残っている: '+b)
pe=pefile.PE(data=d); q=pefile.PE('C:/Windows/SysWOW64/winmm.dll')
def ex(p): return {(e.name or b'#%d'%e.ordinal) for e in p.DIRECTORY_ENTRY_EXPORT.symbols}
print('exports',len(ex(pe)),'本物',len(ex(q)),'不足',ex(q)-ex(pe)); assert not ex(q)-ex(pe)
assert pe.FILE_HEADER.Machine==0x14c and hasattr(pe,'VS_VERSIONINFO') and not any(s.Characteristics&0xA0000000==0xA0000000 for s in pe.sections)
E={}
for f in('en.tsv','en_dlc.tsv'): E.update(l.split('\t',1) for l in open(J+'/work/'+f,encoding='utf-8').read().split('\n') if '\t' in l)
T=dict(l.split('\t',1) for l in open(J+'/build/BSMidway_JP/text.tsv',encoding='utf-8').read().split('\n') if '\t' in l)
print('英語の鍵',len(E),'訳の無い鍵',[k for k in E if k not in T][:20])
same=[k for k in E if T.get(k)==E[k]]; print('英文と同じ行',len(same),'うち4語以上',[(k,E[k][:60]) for k in same if len(E[k].split())>=4])
eng=[(k,v[:60]) for k,v in T.items() if not re.search('[\u3040-\u9fff]',v) and len(re.findall('[A-Za-z]{3,}',v))>=3]; print('日本語を含まない行',eng[:20])
class Cp(zipfile.ZipInfo):   # 日本語のファイル名は cp932 のまま入れ、UTF-8 フラグは立てない
    def _encodeFilenameFlags(self): return self.filename.encode('cp932'),self.flag_bits&~0x800
t=open(J+'/release/readme.src.txt',encoding='utf-8').read().replace('\r','')
o=J+'/release/BattlestationsMidway_JP.zip'
with zipfile.ZipFile(o,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
    z.write(J+'/build/winmm.dll','winmm.dll')
    for f in('text.tsv','voice.tsv','names.tsv','font.bin'): z.write(J+'/build/BSMidway_JP/'+f,'BSMidway_JP/'+f)
    i=Cp('読んでください.txt'); i.compress_type=8; i.date_time=(2026,12,24,8,0,0)
    z.writestr(i,b'\xef\xbb\xbf'+t.replace('\n','\r\n').encode())
    z.write(J+'/font/OFL.txt','BSMidway_JP/OFL.txt'); z.write(J+'/src/minhook/LICENSE.txt','BSMidway_JP/MinHook-LICENSE.txt')
raw=open(o,'rb').read(); print(o,len(raw),hashlib.sha256(raw).hexdigest())
for i in zipfile.ZipFile(o).infolist(): print(i.filename.encode('cp437','ignore').decode('cp932') if i.filename[0]>'\x7f' else i.filename,i.file_size)
