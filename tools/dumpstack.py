# minidump（32bit）から例外のレジスタとスタック上の戻り番地らしき値を出す
import struct, sys
d = open(sys.argv[1], 'rb').read()
sig, ver, nstr, rva = struct.unpack_from('<4sIII', d, 0)
streams = {}
for i in range(nstr):
    t, sz, r = struct.unpack_from('<III', d, rva + 12 * i)
    streams[t] = (sz, r)
def rs(r):
    n = struct.unpack_from('<I', d, r)[0]; return d[r + 4:r + 4 + n].decode('utf-16le')
mods = []
sz, r = streams[4]; n = struct.unpack_from('<I', d, r)[0]
for i in range(n):
    o = r + 4 + 108 * i
    base, size = struct.unpack_from('<QI', d, o); name = rs(struct.unpack_from('<I', d, o + 20)[0])
    mods.append((base, size, name.split('\\')[-1]))
def sym(v):
    for b, s, nm in mods:
        if b <= v < b + s: return '%s+0x%x' % (nm, v - b)
mem = []
if 5 in streams:
    sz, r = streams[5]; n = struct.unpack_from('<I', d, r)[0]
    for i in range(n):
        start, dsz, drva = struct.unpack_from('<QII', d, r + 4 + 16 * i); mem.append((start, dsz, drva))
if 9 in streams:
    sz, r = streams[9]; n, base = struct.unpack_from('<QQ', d, r); o = r + 16
    for i in range(n):
        start, dsz = struct.unpack_from('<QQ', d, o + 16 * i); mem.append((start, dsz, base)); base += dsz
def rd(addr, n):
    for s, z, rv in mem:
        if s <= addr and addr + n <= s + z: return d[rv + addr - s: rv + addr - s + n]
if 6 in streams:
    sz, r = streams[6]
    tid = struct.unpack_from('<I', d, r)[0]
    code, flags = struct.unpack_from('<II', d, r + 8)
    addr = struct.unpack_from('<Q', d, r + 8 + 16)[0]
    nparam = struct.unpack_from('<I', d, r + 8 + 24)[0]
    params = struct.unpack_from('<2Q', d, r + 8 + 32)
    csz, crva = struct.unpack_from('<II', d, r + 8 + 152)
    ctx = d[crva:crva + csz]
    regs = dict(zip('edi esi ebx edx ecx eax ebp eip cs eflags esp'.split(), struct.unpack_from('<11I', ctx, 0x9c)))
    print('code %08x at %s  params %s' % (code, sym(addr), [hex(p) for p in params[:nparam]]))
    for k in 'eax ebx ecx edx esi edi ebp esp eip'.split(): print(' ', k, hex(regs[k]), sym(regs[k]) or '')
    esp = regs['esp']
    for i in range(0, 0x800, 4):
        b = rd(esp + i, 4)
        if not b: break
        v = struct.unpack('<I', b)[0]; s = sym(v)
        if s and not s.startswith(('ntdll', 'KERNEL')): print('  [esp+%03x] %08x %s' % (i, v, s))
print([m for m in mods if 'tomb4' in m[2] or 'DINPUT' in m[2].upper() or 'ddraw' in m[2].lower()])

# 全スレッドのスタック
if len(sys.argv) > 2:
    sz, r = streams[3]; n = struct.unpack_from('<I', d, r)[0]
    for i in range(n):
        o = r + 4 + 48 * i
        tid = struct.unpack_from('<I', d, o)[0]
        sstart, ssz, srva = struct.unpack_from('<QII', d, o + 24)
        csz, crva = struct.unpack_from('<II', d, o + 40)
        c = d[crva:crva + csz]
        rg = dict(zip('edi esi ebx edx ecx eax ebp eip cs eflags esp'.split(), struct.unpack_from('<11I', c, 0x9c)))
        print('== thread', tid, 'eip', sym(rg['eip']), 'esp', hex(rg['esp']))
        esp = rg['esp']; cnt = 0
        for k in range(0, 0x3000, 4):
            b = rd(esp + k, 4)
            if not b: break
            v = struct.unpack('<I', b)[0]; s = sym(v)
            if s: print('   [+%04x] %08x %s' % (k, v, s)); cnt += 1
            if cnt > 60: break
