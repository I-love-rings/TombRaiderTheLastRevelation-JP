"""公開用のファイルを github/ に写す。英語の原文（english.tsv、書き起こし、字幕原稿の「# EN:」行）は写さない。"""
import os, shutil, glob
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
OUT = 'github'
def put(src, dst=None):
    dst = os.path.join(OUT, dst or src)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copyfile(src, dst)
for d in ('src', 'tools', 'dist_src', 'text', 'third_party'):
    if os.path.isdir(os.path.join(OUT, d)): shutil.rmtree(os.path.join(OUT, d))
put('src/tr4jp.c')
for p in sorted(glob.glob('tools/*.py')): put(p)
for p in sorted(glob.glob('dist_src/*')): put(p)
put('text/japanese.tsv')
g = open('用語集.md', encoding='utf-8').read()
g = g.replace('- 原文は text\\subtitles_ja.txt に「# EN:」として残しています。聞き取りに自信がない台詞には「# 注:」を付けました。',
              '- 公開版の text/subtitles_ja.txt には英語の原文を入れていません。聞き取りに自信がない台詞には「# 注:」を付けました。')
assert '公開版の' in g
os.makedirs(os.path.join(OUT, 'text'), exist_ok=True)
open(os.path.join(OUT, 'text', '用語集.md'), 'w', encoding='utf-8', newline='\n').write(g)
lines = open('text/subtitles_ja.txt', encoding='utf-8').read().split('\n')
os.makedirs(os.path.join(OUT, 'text'), exist_ok=True)
open(os.path.join(OUT, 'text', 'subtitles_ja.txt'), 'w', encoding='utf-8', newline='\n').write(
    '\n'.join(l for l in lines if not l.startswith('# EN:')))
put('third_party/DDrawCompat/ddraw.dll')
put('third_party/DDrawCompat/LICENSE.txt')
print('ok')
