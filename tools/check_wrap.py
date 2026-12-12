# -*- coding: utf-8 -*-
"""SUBTITLE.TXT の各字幕が 640x480（4:3 で最も狭い）で何行に折り返されるかを、DLL と同じ規則で模擬する。"""
import os, sys
from PIL import ImageFont
sys.stdout.reconfigure(encoding='utf-8')
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W, H = 640, 480
em = H * 100 // 100 * 100 // (17 * 100)
font = ImageFont.truetype(r'C:\Windows\Fonts\BIZ-UDGothicR.ttc', em, index=1)  # BIZ UDPGothic
maxw = W * 86 // 100
NOHEAD = set('、。，．・：；？！ー－）」』】〕｝〉》…‥ぁぃぅぇぉっゃゅょゎァィゥェォッャュョヮヵヶ々ゝゞヽヾ）],.!?:;%')
NOTAIL = set('（「『【〔｛〈《([{')
def kata(c): return '\u30a1' <= c <= '\u30fa' or c == '\u30fc'
def word(c): return c.isascii() and (c.isalnum() or c in "'-")
def hira(c): return '\u3041' <= c <= '\u3096'
def kanji(c): return '\u4e00' <= c <= '\u9fff' or c == '\u3005'
def punct(c): return c in '、。！？…'
def bad(p, i):
    return p[i] in NOHEAD or p[i - 1] in NOTAIL or (word(p[i]) and word(p[i - 1])) or (kata(p[i]) and kata(p[i - 1]))
def wrap(t):
    lines = []
    for p in t.split('\\n'):
        ext = [int(font.getlength(p[:i + 1])) for i in range(len(p))]
        m = len(p); st = 0
        while st < m:
            base = ext[st - 1] if st else 0
            rem = ext[-1] - base
            if rem <= maxw: end = m
            else:
                left = (rem + maxw - 1) // maxw; target = rem // left
                k = st
                while k < m and ext[k] - base <= maxw: k += 1
                k = max(k, st + 1)
                end = st
                while end < k and ext[end] - base <= target: end += 1
                best, bd = -1, 1 << 30
                for j in range(st + 1, min(k, m - 1) + 1):
                    if punct(p[j - 1]) and p[j] not in NOHEAD:
                        d = abs(ext[j - 1] - base - target)
                        if d < bd and d <= target * 3 // 10 and rem - (ext[j - 1] - base) <= (left - 1) * maxw: bd, best = d, j
                if best < 0:
                    for j in range(st + 1, min(k, m - 1) + 1):
                        if hira(p[j - 1]) and (kanji(p[j]) or kata(p[j]) or p[j] == '「') and not bad(p, j):
                            d = abs(ext[j - 1] - base - target)
                            if d < bd and d <= target // 4 and rem - (ext[j - 1] - base) <= (left - 1) * maxw: bd, best = d, j
                if best > 0: end = best
                else:
                    end = max(end, st + 1); j = end
                    while end > st + 1 and bad(p, end): end -= 1
                    if end <= st + 1:
                        end = j
                        while end < k and end < m and bad(p, end): end += 1
            lines.append(p[st:end]); st = end
            while st < m and p[st] in ' \u3000': st += 1
    return lines
n = 0
for line in open(os.path.join(ROOT, 'build', 'TR4JP', 'SUBTITLE.TXT'), encoding='utf-8'):
    p = line.rstrip('\r\n').split('\t')
    if len(p) != 3: continue
    ls = wrap(p[2])
    if len(ls) > 2 or min(len(x) for x in ls) <= 3 or '-v' in sys.argv:
        n += 1; print(len(ls), ' / '.join(ls))
print('3 行以上・ぶら下がり:', n)
