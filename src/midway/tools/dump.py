"""素のゲームを見えないデスクトップで起動し、展開後のメモリを work/dump.bin に書く"""
import os,sys,time,shutil,subprocess,ctypes,ctypes.wintypes as W
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); ROOT=os.path.dirname(R); sys.path.insert(0,R+'/tools'); import desk
G=R+'/test/game'; os.makedirs(G,exist_ok=True)
for f in os.listdir(ROOT):
    if f=='_jp' or f=='Web Links': continue
    s=ROOT+'/'+f; d=G+'/'+f
    if os.path.exists(d): continue
    if os.path.isdir(s): subprocess.run(['cmd','/c','mklink','/J',os.path.normpath(d),os.path.normpath(s)],check=True,capture_output=True)
    else: shutil.copy(s,d)
t=open(G+'/options.txt').read().replace('Fullscreen 1','Fullscreen 0').replace('SoundEnabled 1','SoundEnabled 0'); open(G+'/options.txt','w').write(t)
p=desk.spawn('"%s"'%os.path.normpath(G+'/Battlestationsmidway.exe'),os.path.normpath(G),'bsmjp')
k=ctypes.WinDLL('kernel32'); h=W.HANDLE(p.hp)
time.sleep(float(sys.argv[1]) if len(sys.argv)>1 else 15)
c=W.DWORD(); k.GetExitCodeProcess(h,ctypes.byref(c)); print('pid',p.p,'exit',hex(c.value))
if c.value==259:
    out=bytearray()
    for a in range(0x400000,0x400000+0x7a7000,0x1000):
        b=ctypes.create_string_buffer(0x1000); n=ctypes.c_size_t(); k.ReadProcessMemory(h,ctypes.c_void_p(a),b,0x1000,ctypes.byref(n)); out+=b.raw
    open(R+'/work/dump.bin','wb').write(out)
    print(subprocess.run(['tasklist','/m','/fi','pid eq %d'%p.p],capture_output=True).stdout.decode('cp932','replace'))
    u=ctypes.WinDLL('user32'); u.OpenDesktopW.restype=ctypes.c_void_p
    d=u.OpenDesktopW('bsmjp',0,False,0x10000000); 
    CB=ctypes.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)
    def f(w,l):
        b=ctypes.create_unicode_buffer(300); u.GetWindowTextW(w,b,300); c2=ctypes.create_unicode_buffer(100); u.GetClassNameW(w,c2,100); r=W.RECT(); u.GetWindowRect(w,ctypes.byref(r))
        if u.IsWindowVisible(w): print(hex(w),c2.value,'|',b.value,(r.left,r.top,r.right,r.bottom))
        def g(x,l): 
            b=ctypes.create_unicode_buffer(500); u.SendMessageTimeoutW(x,13,500,b,2,300,None); print('   ',b.value) if b.value else None; return True
        if u.IsWindowVisible(w): u.EnumChildWindows(w,CB(g),0)
        return True
    u.EnumDesktopWindows(ctypes.c_void_p(d),CB(f),0)
    k.TerminateProcess(h,0)
