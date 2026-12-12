"""TR4 の音声トラックと FMV を faster-whisper (medium.en) で書き起こす。
使い方: <venv の python> -I transcribe.py [--novad] <出力フォルダ> <ファイル...>
  --novad  無音判定を使わず、音楽の下の台詞も拾う（固有名詞のヒントも渡す）
出力: <出力フォルダ>/<ファイル名>.json（区間と単語ごとの時刻）
venv には何も追加しない。音声の復号は av を直接使う（faster_whisper.decode_audio は av 19 と合わないため）。"""
import sys, os, json, time
import numpy as np
import av
from faster_whisper import WhisperModel


def load_audio(path, sr=16000):
    out = []
    with av.open(path) as c:
        st = next(s for s in c.streams if s.type == 'audio')
        rs = av.AudioResampler(format='flt', layout='mono', rate=sr)
        for fr in c.decode(st):
            for r in rs.resample(fr):
                out.append(r.to_ndarray().reshape(-1))
        for r in rs.resample(None):
            out.append(r.to_ndarray().reshape(-1))
    return np.concatenate(out).astype(np.float32) if out else np.zeros(0, np.float32)


def main():
    args = sys.argv[1:]
    novad = '--novad' in args
    args = [x for x in args if x != '--novad']
    outdir = args[0]
    files = args[1:]
    os.makedirs(outdir, exist_ok=True)
    model = WhisperModel('medium.en', device='cpu', compute_type='int8', cpu_threads=12)
    for p in files:
        name = os.path.basename(p)
        dst = os.path.join(outdir, name + '.json')
        if os.path.exists(dst):
            continue
        t0 = time.time()
        a = load_audio(p)
        if novad:
            segs, info = model.transcribe(
                a, language='en', beam_size=5, word_timestamps=True, vad_filter=False,
                condition_on_previous_text=False, temperature=(0.0, 0.2, 0.4),
                no_speech_threshold=0.8,
                initial_prompt='Lara Croft, Werner Von Croy, Jean-Yves, Set, Horus, Semerkhet, Menkaure, Karnak, Alexandria, Cleopatra, the Citadel, the Iris.')
        else:
            segs, info = model.transcribe(
                a, language='en', beam_size=5, word_timestamps=True,
                vad_filter=True, vad_parameters={'min_silence_duration_ms': 400},
                condition_on_previous_text=False, temperature=0.0)
        res = []
        for s in segs:
            res.append({
                'start': round(s.start, 3), 'end': round(s.end, 3), 'text': s.text.strip(),
                'avg_logprob': round(s.avg_logprob, 3), 'no_speech_prob': round(s.no_speech_prob, 3),
                'words': [[round(w.start, 3), round(w.end, 3), w.word] for w in (s.words or [])],
            })
        tmp = dst + '.tmp'
        with open(tmp, 'w', encoding='utf-8') as f:
            json.dump({'file': name, 'duration': round(len(a) / 16000, 3), 'segments': res}, f, ensure_ascii=False, indent=1)
        os.replace(tmp, dst)
        print('%s %.1fs -> %d segs (%.0fs)' % (name, len(a) / 16000, len(res), time.time() - t0), flush=True)


if __name__ == '__main__':
    main()
