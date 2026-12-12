# -*- coding: utf-8 -*-
"""COFF (i386) オブジェクト 1 個から 32bit DLL を作る最小リンカ。

clang --target=i686-pc-windows-msvc -c の出力を想定。
- __imp__Name@N 形式の未定義シンボルを import 表に変換する（DLL は imports 引数で指定）
- exports 引数の名前を export 表に載せる
- DIR32 は .reloc に載せる（ImageBase を動かせる DLL にする）
- VERSIONINFO リソースを付ける
"""
import struct, time

SEC_ALIGN = 0x1000
FILE_ALIGN = 0x200


def align(x, a):
    return (x + a - 1) // a * a


class Obj:
    def __init__(self, path):
        d = open(path, 'rb').read()
        self.d = d
        (mach, nsec, _, symptr, nsym, opt, _) = struct.unpack_from('<HHIIIHH', d, 0)
        assert mach == 0x14c, 'i386 の COFF ではない'
        strtab_off = symptr + nsym * 18
        self.strtab = d[strtab_off:]
        self.sections = []
        for i in range(nsec):
            o = 20 + opt + i * 40
            name = d[o:o + 8].rstrip(b'\0').decode()
            if name.startswith('/'):
                name = self.str_at(int(name[1:]))
            vsize, va, rawsize, rawptr, relptr, _, nrel, _, ch = struct.unpack_from('<IIIIIIHHI', d, o + 8)
            relocs = []
            for r in range(nrel):
                ra, si, ty = struct.unpack_from('<IIH', d, relptr + r * 10)
                relocs.append((ra, si, ty))
            data = d[rawptr:rawptr + rawsize] if (ch & 0x80) == 0 else b'\0' * rawsize
            al = (ch >> 20) & 0xF
            self.sections.append(dict(name=name, data=bytearray(data), size=rawsize, ch=ch,
                                      relocs=relocs, align=(1 << (al - 1)) if al else 16))
        self.syms = {}
        i = 0
        while i < nsym:
            o = symptr + i * 18
            raw = d[o:o + 8]
            if raw[:4] == b'\0\0\0\0':
                name = self.str_at(struct.unpack_from('<I', raw, 4)[0])
            else:
                name = raw.rstrip(b'\0').decode()
            val, secn, ty, scl, naux = struct.unpack_from('<IhHBB', d, o + 8)
            self.syms[i] = dict(name=name, value=val, sec=secn, scl=scl)
            i += 1 + naux

    def str_at(self, off):
        e = self.strtab.find(b'\0', off)
        return self.strtab[off:e].decode()


def kind_of(sec):
    n, ch = sec['name'], sec['ch']
    if ch & 0x800 or n.startswith('.debug') or n.startswith('.llvm') or n == '.drectve':
        return None
    if ch & 0x20:
        return 'text'
    if ch & 0x80:
        return 'bss'
    if ch & 0x80000000:
        return 'data'
    return 'rdata'


def make_version_res(info):
    """VS_VERSIONINFO を作る。info: dict(FileVersion=(1,0,0,0), strings={...})"""
    def block(key, value_bytes, children, vtype):
        k = (key + '\0').encode('utf-16le')
        out = bytearray(struct.pack('<HHH', 0, 0, vtype)) + k
        while len(out) % 4:
            out += b'\0'
        out += value_bytes
        vlen = len(value_bytes)
        if vtype == 1:
            vlen = len(value_bytes) // 2
        while len(out) % 4:
            out += b'\0'
        for c in children:
            out += c
            while len(out) % 4:
                out += b'\0'
        struct.pack_into('<HH', out, 0, len(out), vlen)
        return bytes(out)
    # 末尾の詰め物は親の長さに含めない


    fv = info['FileVersion']
    ms = (fv[0] << 16) | fv[1]
    ls = (fv[2] << 16) | fv[3]
    ffi = struct.pack('<13I', 0xFEEF04BD, 0x00010000, ms, ls, ms, ls, 0x3F, 0, 0x40004, 2, 0, 0, 0)
    strs = []
    for k, v in info['strings'].items():
        strs.append(block(k, (v + '\0').encode('utf-16le'), [], 1))
    st = block('041104B0', b'', strs, 1)
    sfi = block('StringFileInfo', b'', [st], 1)
    var = block('Translation', struct.pack('<HH', 0x0411, 0x04B0), [], 0)
    vfi = block('VarFileInfo', b'', [var], 1)
    return block('VS_VERSION_INFO', ffi, [sfi, vfi], 0)


def make_rsrc(ver_bytes, rva):
    # Type(16) -> Name(1) -> Lang(0x0411) -> data
    out = bytearray()
    def dirhdr(nid):
        return struct.pack('<IIHHHH', 0, 0, 0, 0, 0, nid)
    # root
    root = dirhdr(1) + struct.pack('<II', 16, 0x80000000 | 0x18)
    lvl2 = dirhdr(1) + struct.pack('<II', 1, 0x80000000 | 0x30)
    lvl3 = dirhdr(1) + struct.pack('<II', 0x0411, 0x48)
    entry = struct.pack('<IIII', rva + 0x58, len(ver_bytes), 0, 0)
    out = root + lvl2 + lvl3 + entry
    out += ver_bytes
    return bytes(out)


def link(objpath, outpath, imports, exports, entry, base=0x10000000, version=None):
    obj = Obj(objpath)
    # 出力区分ごとに入力セクションを並べる
    parts = {'text': [], 'rdata': [], 'data': [], 'bss': []}
    for idx, s in enumerate(obj.sections):
        k = kind_of(s)
        if k:
            parts[k].append(idx + 1)
    off_in = {}  # secnum -> (kind, offset)
    buf = {k: bytearray() for k in parts}
    for k, lst in parts.items():
        for sn in lst:
            s = obj.sections[sn - 1]
            while len(buf[k]) % max(s['align'], 4):
                buf[k] += b'\xcc' if k == 'text' else b'\0'
            off_in[sn] = (k, len(buf[k]))
            buf[k] += s['data'] if k != 'bss' else b'\0' * s['size']
    # data と bss はまとめる
    bss_base = align(len(buf['data']), 16)
    buf['data'] += b'\0' * (bss_base - len(buf['data']))
    for sn, (k, o) in list(off_in.items()):
        if k == 'bss':
            off_in[sn] = ('data', bss_base + o)
    buf['data'] += buf['bss']

    # import 名 -> DLL
    imp_of = {}
    for dll, names in imports.items():
        for n in names:
            imp_of[n] = dll
    used_imports = {}
    for i, sym in obj.syms.items():
        if sym['sec'] == 0 and sym['name'].startswith('__imp__'):
            raw = sym['name'][7:]
            base_name = raw.split('@')[0]
            if base_name not in imp_of:
                raise SystemExit('import 先が不明: ' + sym['name'])
            used_imports.setdefault(imp_of[base_name], []).append((base_name, sym['name']))
    undefined = [s['name'] for s in obj.syms.values()
                 if s['sec'] == 0 and s['scl'] == 2 and not s['name'].startswith('__imp__') and s['value'] == 0]
    if undefined:
        raise SystemExit('未定義シンボル: ' + ', '.join(undefined))

    # RVA の割り当て
    text_rva = 0x1000
    rdata_rva = align(text_rva + len(buf['text']), SEC_ALIGN)
    # rdata の後ろに import / export 表を作る
    rd = buf['rdata']
    while len(rd) % 16:
        rd += b'\0'
    imp_start = len(rd)
    dlls = sorted(used_imports)
    # 配置: IDT, ILT 群, IAT 群, 名前
    idt_size = (len(dlls) + 1) * 20
    layout_off = imp_start + idt_size
    ilt_off, iat_off = {}, {}
    for dll in dlls:
        ilt_off[dll] = layout_off
        layout_off += (len(used_imports[dll]) + 1) * 4
    iat_start = layout_off
    for dll in dlls:
        iat_off[dll] = layout_off
        layout_off += (len(used_imports[dll]) + 1) * 4
    iat_end = layout_off
    names_blob = bytearray()
    hint_off = {}
    dllname_off = {}
    for dll in dlls:
        for (n, full) in used_imports[dll]:
            if n in hint_off:
                continue
            while (layout_off + len(names_blob)) % 2:
                names_blob += b'\0'
            hint_off[n] = layout_off + len(names_blob)
            names_blob += struct.pack('<H', 0) + n.encode() + b'\0'
        dllname_off[dll] = layout_off + len(names_blob)
        names_blob += dll.encode() + b'\0'
    rd += b'\0' * (layout_off - len(rd))
    rd += names_blob
    imp_sym_rva = {}
    for di, dll in enumerate(dlls):
        struct.pack_into('<IIIII', rd, imp_start + di * 20,
                         rdata_rva + ilt_off[dll], 0, 0, rdata_rva + dllname_off[dll], rdata_rva + iat_off[dll])
        for j, (n, full) in enumerate(used_imports[dll]):
            struct.pack_into('<I', rd, ilt_off[dll] + j * 4, rdata_rva + hint_off[n])
            struct.pack_into('<I', rd, iat_off[dll] + j * 4, rdata_rva + hint_off[n])
            imp_sym_rva[full] = rdata_rva + iat_off[dll] + j * 4
    rd[imp_start + idt_size - 20: imp_start + idt_size] = b'\0' * 20
    imp_rva, imp_size = rdata_rva + imp_start, idt_size
    iat_rva, iat_size = rdata_rva + iat_start, iat_end - iat_start

    data_rva = None  # 後で決める（export 表の大きさが要る）

    # シンボル -> RVA（data_rva 確定後に計算）
    def sym_rva(si):
        s = obj.syms[si]
        if s['sec'] > 0:
            k, o = off_in[s['sec']]
            return {'text': text_rva, 'rdata': rdata_rva, 'data': data_rva}[k] + o + s['value']
        if s['name'] in imp_sym_rva:
            return imp_sym_rva[s['name']]
        if s['sec'] == -1:
            return s['value']
        raise SystemExit('解決できないシンボル: ' + s['name'])

    by_name = {s['name']: i for i, s in obj.syms.items() if s['sec'] > 0}

    # export 表（rdata の末尾）
    while len(rd) % 16:
        rd += b'\0'
    exp_start = len(rd)
    ex_names = sorted(exports)
    n = len(ex_names)
    dll_name = outpath.replace('\\', '/').split('/')[-1]
    hdr = 40
    funcs_off = exp_start + hdr
    names_off = funcs_off + n * 4
    ords_off = names_off + n * 4
    str_off = ords_off + n * 2
    blob = bytearray(dll_name.encode() + b'\0')
    name_pos = []
    for nm in ex_names:
        name_pos.append(str_off + len(blob))
        blob += nm.encode() + b'\0'
    rd += b'\0' * (str_off - len(rd)) + blob
    exp_size = len(rd) - exp_start
    exp_rva = rdata_rva + exp_start

    data_rva = align(rdata_rva + len(rd), SEC_ALIGN)
    rsrc_rva = align(data_rva + len(buf['data']), SEC_ALIGN)
    rsrc = make_rsrc(make_version_res(version), rsrc_rva) if version else b''
    reloc_rva = align(rsrc_rva + max(len(rsrc), 1), SEC_ALIGN) if version else align(data_rva + len(buf['data']), SEC_ALIGN)

    struct.pack_into('<IIHHIIIIIII', rd, exp_start, 0, 0, 0, 0, rdata_rva + exp_start + hdr + n * 10, 1, n, n,
                     rdata_rva + funcs_off, rdata_rva + names_off, rdata_rva + ords_off)
    for i, nm in enumerate(ex_names):
        target = exports[nm]
        if target not in by_name:
            raise SystemExit('export 対象がない: ' + target)
        struct.pack_into('<I', rd, funcs_off + i * 4, sym_rva(by_name[target]))
        struct.pack_into('<I', rd, names_off + i * 4, rdata_rva + name_pos[i])
        struct.pack_into('<H', rd, ords_off + i * 2, i)

    # 再配置
    relocs_va = []
    secbase = {'text': text_rva, 'rdata': rdata_rva, 'data': data_rva}
    for sn, (k, o) in off_in.items():
        s = obj.sections[sn - 1]
        tgt = buf[k] if k != 'data' else buf['data']
        for (ra, si, ty) in s['relocs']:
            p = o + ra
            S = sym_rva(si)
            P = secbase[k] + p
            if ty == 6:  # DIR32
                A = struct.unpack_from('<I', tgt, p)[0]
                struct.pack_into('<I', tgt, p, (base + S + A) & 0xffffffff)
                relocs_va.append(P)
            elif ty == 7:  # DIR32NB
                A = struct.unpack_from('<I', tgt, p)[0]
                struct.pack_into('<I', tgt, p, (S + A) & 0xffffffff)
            elif ty == 0x14:  # REL32
                A = struct.unpack_from('<i', tgt, p)[0]
                struct.pack_into('<i', tgt, p, S + A - (P + 4))
            else:
                raise SystemExit('未対応の再配置型 %#x (%s)' % (ty, obj.syms[si]['name']))
    # .reloc
    relocs_va.sort()
    reloc = bytearray()
    pages = {}
    for va in relocs_va:
        pages.setdefault(va & ~0xfff, []).append(va & 0xfff)
    for pg in sorted(pages):
        ents = pages[pg]
        if len(ents) % 2:
            ents = ents + [None]
        blk = struct.pack('<II', pg, 8 + 2 * len(ents))
        for e in ents:
            blk += struct.pack('<H', 0 if e is None else (0x3000 | e))
        reloc += blk
    if not reloc:
        reloc = struct.pack('<IIHH', 0, 12, 0, 0)

    sections = [('.text', text_rva, bytes(buf['text']), 0x60000020),
                ('.rdata', rdata_rva, bytes(rd), 0x40000040),
                ('.data', data_rva, bytes(buf['data']), 0xC0000040)]
    if version:
        sections.append(('.rsrc', rsrc_rva, rsrc, 0x40000040))
    sections.append(('.reloc', reloc_rva, bytes(reloc), 0x42000040))
    image_size = align(reloc_rva + len(reloc), SEC_ALIGN)

    hdr_size = align(0x80 + 4 + 20 + 0xE0 + 40 * len(sections), FILE_ALIGN)
    out = bytearray(hdr_size)
    out[0:2] = b'MZ'
    struct.pack_into('<I', out, 0x3c, 0x80)
    pe = 0x80
    out[pe:pe + 4] = b'PE\0\0'
    struct.pack_into('<HHIIIHH', out, pe + 4, 0x14c, len(sections), int(time.time()) if False else 0x5F000000, 0, 0, 0xE0, 0x2102)
    opt = pe + 24
    entry_rva = sym_rva(by_name[entry])
    code_size = align(len(buf['text']), FILE_ALIGN)
    init_size = sum(align(len(s[2]), FILE_ALIGN) for s in sections[1:])
    struct.pack_into('<HBBIIIIIIIIIHHHHHHIIIIHHIIIIII', out, opt,
                     0x10b, 14, 0, code_size, init_size, 0, entry_rva, text_rva, rdata_rva,
                     base, SEC_ALIGN, FILE_ALIGN, 5, 1, 1, 0, 5, 1, 0, image_size, hdr_size, 0,
                     2, 0x0140, 0x100000, 0x1000, 0x100000, 0x1000, 0, 16)
    dd = opt + 96
    dirs = [(exp_rva, exp_size), (imp_rva, imp_size), ((rsrc_rva, len(rsrc)) if version else (0, 0)),
            (0, 0), (0, 0), (reloc_rva, len(reloc)), (0, 0), (0, 0), (0, 0), (0, 0), (0, 0), (0, 0),
            (iat_rva, iat_size), (0, 0), (0, 0), (0, 0)]
    for i, (a, s) in enumerate(dirs):
        struct.pack_into('<II', out, dd + i * 8, a, s)
    sh = opt + 0xE0
    fptr = hdr_size
    body = bytearray()
    for i, (nm, rva, data, ch) in enumerate(sections):
        raw = align(len(data), FILE_ALIGN)
        struct.pack_into('<8sIIIIIIHHI', out, sh + i * 40, nm.encode(), len(data), rva, raw, fptr, 0, 0, 0, 0, ch)
        body += data + b'\0' * (raw - len(data))
        fptr += raw
    open(outpath, 'wb').write(bytes(out + body))
    return dict(text=len(buf['text']), rdata=len(rd), data=len(buf['data']), relocs=len(relocs_va),
                imports={k: [n for n, _ in v] for k, v in used_imports.items()})
