"""配布物を dist/ に組み立てて zip を作る。
bat は CP932 + CRLF、README は BOM 付き UTF-8 + CRLF、ini は BOM 付き UTF-16LE + CRLF。
zip 内の日本語ファイル名は CP932 で書き、UTF-8 フラグは立てない。"""
import os,sys,shutil,zipfile,hashlib,struct
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
VER=sys.argv[1] if len(sys.argv)>1 else '1.0.0'
NAME='TombRaider4_JP_Patch_v%s'%VER
DIST=os.path.join('dist',NAME)
def crlf(s): return s.replace('\r\n','\n').replace('\n','\r\n')
# テスト版 DLL を拒否する
dll=open('build/dinput.dll','rb').read()
for bad in (b'TestRender',b'TR4JP_TEST'):
    assert bad not in dll,'テスト版の DLL です'
if os.path.isdir(DIST): shutil.rmtree(DIST)
os.makedirs(os.path.join(DIST,'patch','TR4JP'))
for fn in ('日本語化パッチを適用.bat','日本語化パッチを元に戻す.bat'):
    s=open('dist_src/'+fn,encoding='utf-8').read()
    open(os.path.join(DIST,fn),'wb').write(crlf(s).encode('cp932'))
s=open('dist_src/README.txt',encoding='utf-8').read()
open(os.path.join(DIST,'README.txt'),'wb').write(b'\xef\xbb\xbf'+crlf(s).encode('utf-8'))
s=open('dist_src/tr4jp.ini',encoding='utf-8').read()
open(os.path.join(DIST,'patch','tr4jp.ini'),'wb').write(b'\xff\xfe'+crlf(s).encode('utf-16-le'))
shutil.copyfile('build/dinput.dll',os.path.join(DIST,'patch','dinput.dll'))
shutil.copyfile('build/TR4JP/JAPANESE.DAT',os.path.join(DIST,'patch','TR4JP','JAPANESE.DAT'))
shutil.copyfile('build/TR4JP/SUBTITLE.TXT',os.path.join(DIST,'patch','TR4JP','SUBTITLE.TXT'))
# DDrawCompat v0.7.2（narzoul/DDrawCompat、0BSD）
shutil.copyfile('third_party/DDrawCompat/ddraw.dll',os.path.join(DIST,'patch','ddraw.dll'))
s=open('third_party/DDrawCompat/LICENSE.txt',encoding='utf-8').read()
open(os.path.join(DIST,'patch','DDrawCompat_LICENSE.txt'),'wb').write(crlf(s).encode('ascii'))
assert hashlib.sha256(open(os.path.join(DIST,'patch','ddraw.dll'),'rb').read()).hexdigest().startswith('94895cf6ede8fd0f')
# zip（CP932 名、UTF-8 フラグなし）
class ZI(zipfile.ZipInfo):
    def _encodeFilenameFlags(self):
        try: return self.filename.encode('ascii'),self.flag_bits
        except UnicodeEncodeError: return self.filename.encode('cp932'),self.flag_bits & ~0x800
zpath=os.path.join('dist',NAME+'.zip')
if os.path.exists(zpath): os.remove(zpath)
with zipfile.ZipFile(zpath,'w',zipfile.ZIP_DEFLATED) as z:
    for dp,dn,fns in os.walk(DIST):
        dn.sort()
        rel=os.path.relpath(dp,'dist').replace('\\','/')
        zi=ZI(rel+'/'); zi.external_attr=0o40775<<16|0x10; z.writestr(zi,b'')
        for fn in sorted(fns):
            p=os.path.join(dp,fn)
            zi=ZI(rel+'/'+fn,date_time=(2026,12,12,0,0,0)); zi.compress_type=zipfile.ZIP_DEFLATED
            zi.external_attr=0o100644<<16
            z.writestr(zi,open(p,'rb').read())
# 確認
with zipfile.ZipFile(zpath) as z:
    for i in z.infolist():
        raw=i.orig_filename if not (i.flag_bits&0x800) else None
        assert not (i.flag_bits&0x800)
        assert '\\' not in i.filename
        print(' ',i.filename.encode('cp437').decode('cp932') if i.filename!=i.filename.encode('ascii','ignore').decode() else i.filename, i.file_size)
print(zpath,os.path.getsize(zpath),'bytes  sha256',hashlib.sha256(open(zpath,'rb').read()).hexdigest()[:16])
