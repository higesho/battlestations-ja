import sys,re
SEP=b'\0\n\0\r'
def read(f):
    d=open(f,'rb').read(); i=0; out=[]
    while i<len(d):
        j=d.find(b' ',i); k=d.find(b' ',j+1)
        if j<0 or k<0: print('tail',f,i,d[i:i+40]); break
        e=k+1
        while e<len(d) and d[e:e+4]!=SEP: e+=2
        out.append((d[i:j].decode('latin1'),d[j+1:k].decode('latin1'),d[k+1:e].decode('utf-16le'))); i=e+4
    return out
def write(f,rows):
    with open(f,'wb') as g:
        for a,b,t in rows: g.write(a.encode('latin1')+b' '+b.encode('latin1')+b' '+t.encode('utf-16le')+SEP)
esc=lambda t:t.replace('\\','\\\\').replace('\n','\\n').replace('\r','\\r').replace('\t','\\t')
if __name__=='__main__':
    for f,o in [('lockit/english.lan','en.tsv'),('dlc/dlc_0000001/lockit/english_0000001.lan','en_dlc.tsv')]:
        r=read(f); write('_jp/work/t.lan',r); assert open(f,'rb').read()==open('_jp/work/t.lan','rb').read(),'roundtrip'
        open('_jp/work/'+o,'w',encoding='utf8',newline='\n').writelines(f'{a}.{b}\t{esc(t)}\n' for a,b,t in r); print(f,len(r))
