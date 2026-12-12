# -*- coding: utf-8 -*-
"""書き起こしの JSON から字幕の下書き（時刻と英語）を出す。
長い区間は単語の時刻を使って文の切れ目で分ける。終了は 0.5 秒延ばし、次の開始で切る。
使い方: python tools/skeleton.py <json フォルダ> <ファイル名...>"""
import json, os, sys


def split(seg, maxlen=6.0):
    w = seg.get('words') or []
    if seg['end'] - seg['start'] <= maxlen or len(w) < 4:
        return [(seg['start'], seg['end'], seg['text'].strip())]
    # 句読点で終わる単語の後ろで切る候補
    cands = [i for i in range(len(w) - 1) if w[i][2].strip()[-1:] in '.,?!;:']
    if not cands:
        return [(seg['start'], seg['end'], seg['text'].strip())]
    mid = (seg['start'] + seg['end']) / 2
    i = min(cands, key=lambda k: abs(w[k][1] - mid))
    a = {'start': seg['start'], 'end': w[i][1], 'text': ''.join(x[2] for x in w[:i + 1]), 'words': w[:i + 1]}
    b = {'start': w[i + 1][0], 'end': seg['end'], 'text': ''.join(x[2] for x in w[i + 1:]), 'words': w[i + 1:]}
    return split(a, maxlen) + split(b, maxlen)


d = sys.argv[1]
for name in sys.argv[2:]:
    j = json.load(open(os.path.join(d, name + '.json'), encoding='utf-8'))
    segs = []
    for s in j['segments']:
        segs += split(s)
    print('@' + name)
    for i, (s, e0, t) in enumerate(segs):
        e = e0 + 0.5
        if i + 1 < len(segs): e = min(e, segs[i + 1][0] - 0.05)
        e = min(max(e, e0), j['duration'])
        print('# EN: ' + t)
        print('%.2f\t%.2f\t' % (s, e))
    print()
