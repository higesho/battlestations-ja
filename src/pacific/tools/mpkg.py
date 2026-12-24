import sys,os,io,zipfile
import numpy as np
E=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../bsp.exe'),'rb').read()
KEY=np.frombuffer(E[0xa144f0:0xa144f0+537],np.uint8)
def dec(d):
    n=len(d); a=np.frombuffer(d,np.uint8); i=np.arange(n); b=i//753; l=np.where(b==n//753,n-(n//753)*753,753)
    p=b*753+l-1-i%l
    return (a[p]^KEY[p%537]).tobytes()
if __name__=='__main__':
    o=dec(open(sys.argv[1],'rb').read()); print(o[:64]); open(sys.argv[2],'wb').write(o)
    z=zipfile.ZipFile(io.BytesIO(o))
    for i in z.infolist(): print(i.filename,i.file_size)
    z.extractall(sys.argv[3])
