"""見えない別デスクトップで何かを動かす。 desk.py run <秒> <コマンド...>  （標準出力は work/desk.log）
   前面のデスクトップには何も出ない。ゲームと撮影の子を同じデスクトップに入れる"""
import sys,os,ctypes,ctypes.wintypes as W
u=ctypes.WinDLL('user32',use_last_error=True);k=ctypes.WinDLL('kernel32',use_last_error=True)
class SI(ctypes.Structure):_fields_=[('cb',W.DWORD),('r',W.LPWSTR),('d',W.LPWSTR),('t',W.LPWSTR),('n',W.DWORD*8),('sw',W.WORD),('c2',W.WORD),('p',ctypes.c_void_p),('i',W.HANDLE),('o',W.HANDLE),('e',W.HANDLE)]
class PI(ctypes.Structure):_fields_=[('hp',W.HANDLE),('ht',W.HANDLE),('p',W.DWORD),('t',W.DWORD)]
def spawn(cmd,cwd,name='xbtfjp'):
    u.CreateDesktopW.restype=ctypes.c_void_p
    if name: h=u.CreateDesktopW(name,None,None,0,0x10000000,None); assert h
    s=SI(cb=ctypes.sizeof(SI),d=name);pi=PI(); s.n[7]=1; s.sw=4   # SW_SHOWNOACTIVATE
    if not k.CreateProcessW(None,ctypes.create_unicode_buffer(cmd),None,None,False,0x08000000,None,cwd,ctypes.byref(s),ctypes.byref(pi)): raise OSError(ctypes.get_last_error())
    return pi
if __name__=='__main__':
    pi=spawn(sys.argv[2],sys.argv[3] if len(sys.argv)>3 else None)
    print(pi.p, k.WaitForSingleObject(W.HANDLE(pi.hp),int(float(sys.argv[1])*1000)))
