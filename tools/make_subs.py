# -*- coding: utf-8 -*-
"""text/subtitles_ja.txt（英語の注釈つき）を検査し、build/TR4JP/SUBTITLE.TXT を作る。
書式:
  @ファイル名                 （音声トラックは audio フォルダのファイル名、ムービーは fmvNN.bik）
  開始秒<TAB>終了秒<TAB>訳文   （\\n は改行。# で始まる行は注釈で、配布物には入れない）
検査: 時刻の順序、重なり、長さ、1 行の文字数、ファイルの有無。"""
import os, re, sys, unicodedata
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = r'D:\GOG Galaxy\Games\Tomb Raider 4'
src = os.path.join(ROOT, 'text', 'subtitles_ja.txt')
dst = os.path.join(ROOT, 'build', 'TR4JP', 'SUBTITLE.TXT')


def width(s):
    return sum(2 if unicodedata.east_asian_width(c) in 'WF' else 1 for c in s)


errors, warns, out = [], [], []
groups = {}
cur = None
last_end = -1
for no, line in enumerate(open(src, encoding='utf-8-sig'), 1):
    line = line.rstrip('\r\n')
    if not line.strip() or line.startswith('#'):
        continue
    if line.startswith('@'):
        cur = line[1:].strip()
        if cur in groups:
            errors.append('%d: %s が二度ある' % (no, cur))
        groups[cur] = 0
        sub = 'fmv' if cur.lower().endswith('.bik') else 'audio'
        if not any(f.lower() == cur.lower() for f in os.listdir(os.path.join(GAME, sub))):
            errors.append('%d: %s がゲームにない' % (no, cur))
        last_end = -1
        out.append('@' + cur)
        continue
    m = re.match(r'^(\d+(?:\.\d+)?)\t(\d+(?:\.\d+)?)\t(.+)$', line)
    if not m or cur is None:
        errors.append('%d: 書式が違う: %s' % (no, line))
        continue
    s, e, t = float(m.group(1)), float(m.group(2)), m.group(3).strip()
    if e <= s:
        errors.append('%d: 終了が開始より前' % no)
    if s < last_end - 0.001:
        errors.append('%d: 前の字幕と重なる（%.2f < %.2f）' % (no, s, last_end))
    if e - s < 0.7:
        warns.append('%d: 表示が短い（%.2f 秒）: %s' % (no, e - s, t))
    # 自動で折り返す。4:3 の画面で 1 行およそ 19 文字なので、2 行（幅 78）を超えたら知らせる
    if width(t.replace('\\n', '')) > 78:
        warns.append('%d: 長い（幅 %d、3 行になるかもしれない）: %s' % (no, width(t), t))
    if t.count('\\n') > 1:
        warns.append('%d: 3 行以上: %s' % (no, t))
    last_end = e
    groups[cur] += 1
    out.append('%.2f\t%.2f\t%s' % (s, e, t))

for w in warns:
    print('注意', w)
for x in errors:
    print('誤り', x)
if errors:
    sys.exit(1)
os.makedirs(os.path.dirname(dst), exist_ok=True)
with open(dst, 'w', encoding='utf-8', newline='\r\n') as f:
    f.write('# Tomb Raider: The Last Revelation 日本語化パッチの字幕（UTF-8）\n')
    f.write('\n'.join(out) + '\n')
print('%d グループ、%d 字幕 -> %s (%d バイト)' % (len(groups), sum(groups.values()), dst, os.path.getsize(dst)))
