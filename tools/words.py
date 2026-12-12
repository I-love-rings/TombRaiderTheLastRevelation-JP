# -*- coding: utf-8 -*-
"""書き起こし JSON の単語ごとの時刻と確率を出す。使い方: python tools/words.py <json> [開始秒] [終了秒]"""
import json, sys
sys.stdout.reconfigure(encoding='utf-8')
j = json.load(open(sys.argv[1], encoding='utf-8'))
a = float(sys.argv[2]) if len(sys.argv) > 2 else 0
b = float(sys.argv[3]) if len(sys.argv) > 3 else 1e9
for s in j['segments']:
    for w in s['words']:
        if a <= w[0] <= b: print('%7.2f %7.2f %s' % (w[0], w[1], w[2]))
