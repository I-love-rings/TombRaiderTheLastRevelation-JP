import sys,struct,capstone,re
sys.path.insert(0,'tools')
from tdis import d,IB,xref
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
# for each reference to gfStringOffset, disassemble following ~12 insns and find word-index displacements
want=set(int(x) for x in sys.argv[1:]) if len(sys.argv)>1 else None
from collections import defaultdict
use=defaultdict(list)
for r in xref(0x7fd274):
    va=r-1
    # back up a little: instruction begins 1-2 bytes before
    for back in (1,2):
        st=r-back
        ins=list(md.disasm(d[st-IB:st-IB+80],st))
        if ins and ins[0].op_str.find('0x7fd274')>=0: break
    for i in ins[:14]:
        m=re.search(r'\[(e\w\w) \+ (0x[0-9a-f]+)\]',i.op_str)
        if m and 'word' in i.op_str:
            idx=int(m.group(2),16)//2
            use[idx].append(ins[0].address)
            break
for k in sorted(use):
    if want is None or k in want: print(k,[hex(a) for a in use[k]])
