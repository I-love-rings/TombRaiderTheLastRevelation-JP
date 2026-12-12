import sys,struct,capstone
d=open('orig/tomb4.exe','rb').read()
IB=0x400000
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
def dis(va,n=60):
    off=va-IB
    for i,ins in enumerate(md.disasm(d[off:off+n*8],va)):
        if i>=n: break
        print('%08x: %-24s %s %s'%(ins.address,ins.bytes.hex(),ins.mnemonic,ins.op_str))
def xref(target):
    t=struct.pack('<I',target); res=[]
    i=0x1000
    while True:
        i=d.find(t,i,0xa9000)
        if i<0: break
        res.append(i+IB); i+=1
    return res
def calls(target):
    res=[]
    for i in range(0x1000,0xa9000-5):
        if d[i]==0xe8 and (IB+i+5+struct.unpack_from('<i',d,i+1)[0])==target: res.append(IB+i)
    return res
if __name__=='__main__':
    cmd=sys.argv[1]
    if cmd=='d': dis(int(sys.argv[2],16),int(sys.argv[3]) if len(sys.argv)>3 else 60)
    elif cmd=='x': print([hex(x) for x in xref(int(sys.argv[2],16))])
    elif cmd=='c': print([hex(x) for x in calls(int(sys.argv[2],16))])
