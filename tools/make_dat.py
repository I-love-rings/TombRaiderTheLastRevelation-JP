"""text/japanese.tsv -> build/TR4JP/JAPANESE.DAT (CP932, XOR なし)"""
import struct,sys,re,os
def unesc(s):
    out=[];i=0
    while i<len(s):
        if s[i]=='\\' and i+1<len(s):
            c=s[i+1]
            if c=='n': out.append('\n'); i+=2; continue
            if c=='t': out.append('\t'); i+=2; continue
            if c=='x': out.append(chr(int(s[i+2:i+4],16))); i+=4; continue
            if c=='\\': out.append('\\'); i+=2; continue
        out.append(s[i]); i+=1
    return ''.join(out)
def load(path):
    rows={}
    for ln,line in enumerate(open(path,encoding='utf-8').read().split('\n')):
        if not line: continue
        i,t=line.split('\t',1)
        rows[int(i)]=unesc(t)
    assert sorted(rows)==list(range(358)),'番号が 0..357 になっていない'
    return [rows[i] for i in range(358)]
def build(strs,out):
    groups=[(0,204),(204,300),(300,358)]
    blob=b'';offs=[];lens=[]
    for a,b in groups:
        start=len(blob)
        for i in range(a,b):
            offs.append(len(blob))
            enc=strs[i].encode('cp932')
            assert b'\0' not in enc
            blob+=enc+b'\0'
        lens.append(len(blob)-start)
    assert len(blob)<0x10000
    hdr=struct.pack('<6H',204,96,58,*lens)
    data=hdr+struct.pack('<358H',*offs)+blob
    os.makedirs(os.path.dirname(out),exist_ok=True)
    open(out,'wb').write(data)
    return len(data)
if __name__=='__main__':
    strs=load('text/japanese.tsv')
    n=build(strs,'build/TR4JP/JAPANESE.DAT')
    print('JAPANESE.DAT',n,'bytes')
