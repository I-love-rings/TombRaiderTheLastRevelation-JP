# -*- coding: utf-8 -*-
"""書き起こし/*.json を読みやすい一覧（書き起こし/一覧.txt）にまとめる。
各区間に開始・終了秒、確からしさ（avg_logprob、no_speech_prob）を添える。"""
import json, os, glob
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D = os.path.join(ROOT, '書き起こし')
out = []
for p in sorted(glob.glob(os.path.join(D, '*.json'))):
    j = json.load(open(p, encoding='utf-8'))
    segs = j['segments']
    out.append('@%s  (%.1fs, %d)' % (j['file'], j['duration'], len(segs)))
    for s in segs:
        out.append('%7.2f %7.2f  lp=%5.2f ns=%.2f  %s' % (s['start'], s['end'], s['avg_logprob'], s['no_speech_prob'], s['text'].strip()))
    out.append('')
open(os.path.join(D, '一覧.txt'), 'w', encoding='utf-8').write('\n'.join(out))
print(len(out))
