"""テスト版の操作。 run.py start [rel] [en] | cmd '命令;命令' | stop | sheet 出力 名前…
 画面の外（-6000）に前面化せずに置いた、固有の名前 BMJP-TEST <pid> の窓だけを扱う。画面は D3D9 のバックバッファから取る。
 BMJP_G で遊び場の番号を分ける"""
import os,sys,time,shutil,subprocess,glob,ctypes
from PIL import Image
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,R+'/tools'); import desk
N=os.environ.get('BMJP_G',''); G=R+'/test/game'+N; D=G+'/BSMidway_JP'; PF=R+'/work/pid'+N; ROOT=os.path.dirname(R); HOME=R+'/test/home'+N; EXE='Battlestationsmidway.exe'
STEAM=r'C:\Program Files (x86)\Steam'
def setup(res='1024 768'):
    os.makedirs(G,exist_ok=True); os.makedirs(HOME,exist_ok=True)
    for f in os.listdir(ROOT):
        s=ROOT+'/'+f; d=G+'/'+f
        if f in('_jp','Web Links','BSMidway_JP','winmm.dll') or os.path.exists(d): continue
        if os.path.isdir(s): subprocess.run(['cmd','/c','mklink','/J',os.path.normpath(d),os.path.normpath(s)],capture_output=True,check=True)
        else: shutil.copy(s,d)
    t=open(ROOT+'/options.txt').read().replace('Fullscreen 1','Fullscreen 0').replace('1024 768',os.environ.get('BMJP_RES',res)); open(G+'/options.txt','w').write(t)
def alive():
    k=ctypes.windll.kernel32
    if not os.path.exists(PF): return False
    h=k.OpenProcess(0x1000,0,int(open(PF).read())); c=ctypes.c_ulong(0)
    if not h: return False
    k.GetExitCodeProcess(h,ctypes.byref(c)); k.CloseHandle(h); return c.value==259
def stop():
    if os.path.exists(PF):
        if alive(): subprocess.run(['taskkill','/F','/PID',open(PF).read().strip()],capture_output=True); time.sleep(.8)
        os.remove(PF)
def start(rel=False,en=False):
    stop(); setup(); os.makedirs(D,exist_ok=True)
    for i in range(30):
        try: shutil.copy(R+('/build/winmm.dll' if rel else '/build/test/winmm.dll'),G+'/winmm.dll'); break
        except PermissionError: time.sleep(.3)
    for f in glob.glob(R+'/build/BSMidway_JP/*'):
        t=D+'/'+os.path.basename(f)
        if not os.path.exists(t) or os.path.getmtime(t)<os.path.getmtime(f): shutil.copy2(f,t)
    for f in('cmd.txt','cmd.done','log.txt','drawn.txt'):
        if os.path.exists(D+'/'+f): os.remove(D+'/'+f)
    e=os.environ; e.pop('BMJP_EN',None); e['BMJP_HOME']=os.path.normpath(HOME)
    if STEAM not in e['PATH']: e['PATH']+=';'+STEAM
    if en: e['BMJP_EN']='1'
    if rel or en=='bare':   # 配布版の winmm.dll をそのまま使い、試験の道具だけを別の DLL で差し込む
        if en: os.remove(G+'/winmm.dll'); e.pop('BMJP_EN',None)
        p=subprocess.run([R+'/build/harness/inj32.exe',os.path.normpath(G+'/'+EXE),os.path.normpath(G),os.path.normpath(R+'/build/harness/harness.dll')],capture_output=True,text=True); print(p.stderr.strip()); pid=p.stdout.strip()
    else: pid=str(desk.spawn('"%s"'%os.path.normpath(G+'/'+EXE),os.path.normpath(G),None).p)
    open(PF,'w').write(pid); print('pid',pid)
    for i in range(120):
        time.sleep(.1)
        if os.path.exists(D+'/log.txt') and ' window ' in open(D+'/log.txt',errors='replace').read(): time.sleep(.3); break
def cmd(s,to=60):
    q=D+'/cmd.done'
    if os.path.exists(q): os.remove(q)
    open(D+'/c.tmp','w',encoding='utf-8').write('\n'.join(x.strip() for x in s.split(';'))+'\n'); os.replace(D+'/c.tmp',D+'/cmd.txt'); t=time.time()
    while not os.path.exists(q):
        time.sleep(.02)
        if not alive(): print('ゲームが終わっている'); return False
        if time.time()-t>to: print('時間切れ'); return False
    for x in s.split(';'):
        w=x.split()
        if w and w[0]=='shot':
            b=D+'/%s.bmp'%w[1]
            if os.path.exists(b): Image.open(b).convert('RGB').save(R+'/capture/%s.png'%w[1]); os.remove(b)
            else: print('撮れない',w[1])
    return True
def sheet(names,out,cols=2,sc=1):
    im=[Image.open(R+'/capture/%s.png'%n) for n in names]; w,h=im[0].size; w=int(w*sc);h=int(h*sc); r=-(-len(im)//cols); o=Image.new('RGB',(w*cols,h*r))
    for i,x in enumerate(im): o.paste(x.resize((w,h)),(i%cols*w,i//cols*h))
    o.save(R+'/capture/%s.png'%out)
if __name__=='__main__':
    a=sys.argv
    if a[1]=='start': start('rel' in a,'bare' if 'bare' in a else 'en' in a)
    elif a[1]=='cmd': cmd(a[2],float(a[3]) if len(a)>3 else 60)
    elif a[1]=='stop': stop()
    elif a[1]=='sheet': sheet([os.path.basename(x)[:-4] for n in a[3:] for x in sorted(glob.glob(R+'/capture/'+n+'.png'))],a[2])
