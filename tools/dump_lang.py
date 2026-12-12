import struct,sys
d=open(sys.argv[1],'rb').read()
n1,n2,n3,l1,l2,l3=struct.unpack_from('<6H',d,0)
N=n1+n2+n3
offs=struct.unpack_from('<%dH'%N,d,12)
base=12+2*N
print(n1,n2,n3,l1,l2,l3,N,len(d),base+l1+l2+l3)
out=[]
for i,o in enumerate(offs):
    p=base+o; s=bytearray()
    while d[p]!=0:
        s.append(d[p]^0xA5); p+=1
    out.append(s)
for i,s in enumerate(out):
    print(i, repr(s.decode('latin1')))
