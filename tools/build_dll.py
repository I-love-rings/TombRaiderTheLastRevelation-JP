# -*- coding: utf-8 -*-
"""src/tr4jp.c から build/dinput.dll を作る。
clang（--target=i686-pc-windows-msvc）でオブジェクトを作り、tools/minilink.py でリンクする。
使い方: python tools/build_dll.py [clang.exe のパス]
"""
import os, subprocess, sys
sys.path.insert(0, os.path.dirname(__file__))
import minilink

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CLANG = sys.argv[1] if len(sys.argv) > 1 and not sys.argv[1].startswith('--') else r'D:\Games\SSF\clang.exe'
VERSION = (1, 1, 0, 0)

src = os.path.join(ROOT, 'src', 'tr4jp.c')
obj = os.path.join(ROOT, 'build', 'tr4jp.obj')
out = os.path.join(ROOT, 'build', 'dinput.dll')
os.makedirs(os.path.join(ROOT, 'build'), exist_ok=True)

cmd = [CLANG, '--target=i686-pc-windows-msvc', '-c', '-O2', '-msse2', '-ffreestanding', '-fno-builtin',
       '-fno-stack-protector', '-fno-asynchronous-unwind-tables', '-mno-stack-arg-probe', '-fdeclspec',
       '-Wall', '-Wno-incompatible-pointer-types', '-Wno-unused-function', '-o', obj, src]
subprocess.check_call(cmd)

imports = {
    'KERNEL32.dll': ['LoadLibraryA', 'GetProcAddress', 'GetSystemDirectoryA', 'VirtualProtect', 'VirtualAlloc',
                     'FlushInstructionCache', 'GetCurrentProcess', 'GetModuleFileNameW', 'GetModuleFileNameA', 'GetModuleHandleW',
                     'GetPrivateProfileIntW', 'GetPrivateProfileStringW', 'GetFileAttributesA',
                     'MultiByteToWideChar', 'OutputDebugStringA', 'DisableThreadLibraryCalls',
                     'CreateFileA', 'ReadFile', 'CloseHandle', 'GetFileSize', 'GetTickCount'],
    'USER32.dll': ['SendMessageW', 'EnumChildWindows'],
    'GDI32.dll': ['CreateCompatibleDC', 'CreateFontW', 'SelectObject', 'DeleteObject', 'GetTextExtentExPointW',
                  'GetTextMetricsW', 'SetBkMode', 'SetTextColor', 'SetTextAlign', 'TextOutW', 'SaveDC', 'RestoreDC',
                  'IntersectClipRect', 'EnumFontFamiliesExW'],
}
exports = {n: '_P_' + n for n in ['DirectInputCreateA', 'DirectInputCreateEx', 'DirectInputCreateW',
                                  'DllCanUnloadNow', 'DllGetClassObject', 'DllRegisterServer',
                                  'DllUnregisterServer']}
ver = dict(FileVersion=VERSION, strings={
    'CompanyName': 'I-love-rings',
    'FileDescription': 'Tomb Raider: The Last Revelation 日本語化パッチ（dinput.dll 中継）',
    'FileVersion': '%d.%d.%d.%d' % VERSION,
    'InternalName': 'tr4jp',
    'LegalCopyright': 'I-love-rings',
    'OriginalFilename': 'dinput.dll',
    'ProductName': 'Tomb Raider: The Last Revelation 日本語化パッチ',
    'ProductVersion': '%d.%d.%d' % VERSION[:3],
    'Comments': 'https://github.com/I-love-rings',
})
info = minilink.link(obj, out, imports, exports, '_DllMain@12', version=ver)
print(out, info)

# テスト用ビルド（配布しない）: python tools/build_dll.py --test
if '--test' in sys.argv:
    tobj = os.path.join(ROOT, 'work', 'tr4jp_test.obj')
    tout = os.path.join(ROOT, 'work', 'tr4jp_test.dll')
    subprocess.check_call(cmd[:-3] + ['-DTR4JP_TEST', '-o', tobj, src])
    imports2 = dict(imports)
    imports2['KERNEL32.dll'] = imports['KERNEL32.dll'] + ['WriteFile']
    imports2['GDI32.dll'] = imports['GDI32.dll'] + ['CreateDIBSection']
    ex2 = dict(exports)
    ex2['TestRender'] = '_TestRender@20'
    print(minilink.link(tobj, tout, imports2, ex2, '_DllMain@12', version=ver))
