#!/usr/bin/env python3
"""The lead singer's words, checked (SingerDesign.md 13, "Words (H3)"; 17, step 4).

  tools/singerwords.py SCORE [--bin ./pajupilli] [--lang fr] [--model large-v3] [--only chN] [--keep DIR [--reuse]]

Renders SCORE with the singer's voice written alone and dry (PJ_SINGER_DUMP) and its landmarks printed
(PJ_SINGER_LANDMARKS), then:
  - the landmarks: each vowel's beginning against its beat, each phrase's last sound against the written cut-off;
  - the consonants: a note's consonants before its beat are not louder than its vowel (10 ms levels);
  - the words: a speech recogniser (faster-whisper, as puhuja's word test uses; run this with a Python that has it,
    e.g. puhuja's stt/venv) hears the dry voice, phrase by phrase, and its words are set against the sung text.
One singer at a time (the dump is one voice's): --only chN for a piece with several.
"""
import argparse, os, re, subprocess, sys, tempfile, unicodedata
import numpy as np

FS = 48000


def norm(w):
    w = unicodedata.normalize('NFKD', w.lower())
    w = ''.join(c for c in w if not unicodedata.combining(c))
    return re.sub(r"[^a-z0-9]+", '', w)


def align(ref, hyp):
    """Words of ref found in hyp, by the longest common subsequence; alike spellings count (one edit in a word of 4+)."""
    def same(a, b):
        if a == b: return True
        if min(len(a), len(b)) < 4 or abs(len(a) - len(b)) > 1: return False
        if len(a) == len(b): return sum(x != y for x, y in zip(a, b)) <= 1
        s, l = (a, b) if len(a) < len(b) else (b, a)
        return any(l[:i] + l[i + 1:] == s for i in range(len(l)))
    n, m = len(ref), len(hyp)
    d = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(n):
        for j in range(m):
            d[i + 1][j + 1] = d[i][j] + 1 if same(ref[i], hyp[j]) else max(d[i][j + 1], d[i + 1][j])
    hit, i, j = [False] * n, n, m
    while i and j:
        if same(ref[i - 1], hyp[j - 1]) and d[i][j] == d[i - 1][j - 1] + 1: hit[i - 1] = True; i -= 1; j -= 1
        elif d[i - 1][j] >= d[i][j - 1]: i -= 1
        else: j -= 1
    return hit


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('score')
    ap.add_argument('--bin', default='./pajupilli')
    ap.add_argument('--lang', default=None)
    ap.add_argument('--model', default='large-v3')
    ap.add_argument('--models', default='/home/jyrki/puhuja/stt/models')
    ap.add_argument('--only', default=None)
    ap.add_argument('--keep', default=None)
    ap.add_argument('--no-words', action='store_true')
    ap.add_argument('--pass-words', type=float, default=0.7)
    ap.add_argument('--speak', default='/home/jyrki/puhuja/puhuja', help='the speaker that reads the same text, for the spoken reading the sung one is set against ("": none)')
    ap.add_argument('--reuse', action='store_true', help='with --keep DIR: the render already there')
    a = ap.parse_args()
    d = a.keep or tempfile.mkdtemp()
    os.makedirs(d, exist_ok=True)
    dump, log = os.path.join(d, 'voice.f32'), os.path.join(d, 'log.txt')
    env = dict(os.environ, PJ_SINGER_DUMP=dump, PJ_SINGER_LANDMARKS='1')
    cmd = [a.bin, '-play', a.score, '-o', os.path.join(d, 'song.wav')] + (['-only', a.only] if a.only else [])
    if not (a.reuse and os.path.exists(dump) and os.path.exists(log)):
        with open(log, 'w') as f:
            subprocess.run(cmd, env=env, stderr=f, stdout=subprocess.DEVNULL, check=True)
    marks, words, reach = [], [], None
    lang = a.lang
    for l in open(log, errors='replace'):
        # (a trace line may follow the rendering's progress on its line)
        for key in ('landmark ', 'landword ', 'landkey ', 'reach '):
            if key in l: l = l[l.index(key):]
        f = l.split()
        if l.startswith('landmark '):
            marks.append(dict(on=float(f[2]), off=float(f[3]), cons=float(f[5]), vowel=float(f[7]), vend=float(f[9]), wend=float(f[11]), pos=f[12]))
        elif l.startswith('landword '):
            t, s = float(f[2]), ' '.join(f[3:])
            if s.startswith('+') or not words: words.append([t, s.lstrip('+')])
            else: words[-1][1] += s
        elif l.startswith('landkey '):
            if marks: marks[-1]['key'], marks[-1]['quick'] = int(f[3]), float(f[4])
        elif l.startswith('reach '):
            reach = [int(v) for v in f[1:4]]
        elif lang is None and ('sung by a' in l or 'choir section' in l) and 'in its words,' in l:
            name = l.split('in its words,')[1].split(',')[0].strip().lower()
            lang = {'french': 'fr', 'german': 'de', 'english': 'en', 'italian': 'it', 'latin': 'la', 'spanish': 'es', 'portuguese': 'pt', 'finnish': 'fi',
                    'russian': 'ru', 'japanese': 'ja', 'mandarin': 'zh', 'estonian': 'et', 'arabic': 'ar', 'hindi': 'hi', 'swahili': 'sw'}.get(name.split()[-1])
    x = np.fromfile(dump, dtype=np.float32).astype(np.float64)
    print('%s: %d notes, %d words, %.0f s of voice, language %s' % (os.path.basename(a.score), len(marks), len(words), len(x) / FS, lang))
    bad = 0
    # the landmarks
    v = [abs(m['vowel']) for m in marks]
    last = [m['wend'] for m in marks if m['pos'] == 'last']
    print('landmarks: vowels off their beats %.1f ms on average, %.1f at worst (over 30 ms: %d); phrase ends against the cut-off %+.0f ms on average, %+.0f .. %+.0f' %
          (np.mean(v), max(v), sum(e > 30 for e in v), np.mean(last), min(last), max(last)))
    bad += sum(e > 30 for e in v) + sum(abs(e) > 30 for e in last)
    # (the consonants' room: a syllable's consonants stand before its beat, in the note before; over half of that note: crowded)
    fit = [(m['cons'] / (1e3 * (m['on'] - p['on'])), m['on']) for p, m in zip(marks, marks[1:]) if p['pos'] != 'last' and m['cons'] > 0 and m['on'] > p['on']]
    crowd = sorted((q for q in fit if q[0] > 0.55), reverse=True)
    if fit: print('room: the consonants before a beat take %.0f %% of the note before on average; over 55 %% of it: %d%s' % (100 * np.mean([q[0] for q in fit]), len(crowd), ''.join(' (%.1f s %.0f %%)' % (t, 100 * q) for q, t in crowd[:6])))
    bad += len(crowd)
    quick = [m for m in marks if m.get('quick', 1) < 1]
    if quick: print('  made quicker to fit by the rehearsal: %d (%s)' % (len(quick), ' '.join('%.1f s x%.2f' % (m['on'], m['quick']) for m in quick[:8])))
    # (the gesture's speed, SingerDesign.md 6.7: the folds need some 65 to 80 ms for a step of pitch, whatever its size
    # (Sundberg 1979: trained singers the quicker); a note with a new pitch and under 65 ms is asked faster than its row moves)
    fast = [(1e3 * (m['off'] - m['on']), m['on']) for p, m in zip(marks, marks[1:]) if 'key' in m and 'key' in p and m['key'] != p['key'] and p['pos'] != 'last' and m['off'] - m['on'] < 0.065]
    print('speed: notes on a new pitch shorter than the 65 ms a step of pitch takes: %d%s' % (len(fast), ''.join(' (%.1f s %.0f ms)' % (t, ms) for ms, t in sorted(fast)[:6])))
    bad += len(fast)
    if reach: print('reach: of the levels asked, %.1f %% lay more than 1 dB under what the voice has on its key and %.1f %% over (sung as the nearest)' % (100.0 * reach[1] / reach[0], 100.0 * reach[2] / reach[0]))
    # the consonants against their vowels
    def lv(t0, t1):
        i0, i1 = max(0, int(t0 * FS)), min(len(x), int(t1 * FS))
        if i1 - i0 < 480: return None
        seg = x[i0:i0 + (i1 - i0) // 480 * 480].reshape(-1, 480)
        return 10 * np.log10((seg ** 2).mean(axis=1) + 1e-20)
    loud = []
    for m in marks:
        if m['cons'] < 20: continue
        t = m['on'] + m['vowel'] / 1e3
        c, w = lv(t - m['cons'] / 1e3, t), lv(t + 0.02, m['off'] + m['vend'] / 1e3)  # (the vowel alone: to its own end, without the closing consonants)
        if c is None or w is None: continue
        loud.append((c.max() - np.median(w), t))
    over = [q for q in loud if q[0] > 2]
    print('consonants: %d notes with consonants before the beat; the consonants\' loudest 10 ms against the vowel: median %+.1f dB; louder than the vowel by over 2 dB: %d%s' %
          (len(loud), np.median([q[0] for q in loud]) if loud else 0, len(over), ''.join(' (%.1f s %+.1f dB)' % (t, q) for q, t in sorted(over, reverse=True)[:6])))
    bad += len(over)
    if a.no_words or not words:
        print('marks missed: %d' % bad)
        return 1 if bad else 0
    # the words
    try:
        from faster_whisper import WhisperModel
    except ImportError:
        print('words: not checked (no faster_whisper in this Python; try puhuja\'s stt/venv/bin/python)')
        return 0
    # (16 kHz: a mean of three samples, then every third)
    y = (x[:len(x) // 3 * 3].reshape(-1, 3).mean(axis=1)).astype(np.float32)
    y /= max(1e-9, np.abs(y).max())
    # (ctranslate2's CUDA libraries are pip wheels in the recogniser's own Python, not system-wide: loaded from there,
    # as puhuja's tools/stt_device.py does; without a usable GPU: the CPU)
    import ctypes, glob
    for base in glob.glob(os.path.join(sys.prefix, 'lib', 'python3*', 'site-packages')):
        for pat in ('nvidia/cublas/lib/libcublasLt.so.12', 'nvidia/cublas/lib/libcublas.so.12', 'nvidia/cudnn/lib/libcudnn.so.9'):
            for lib in glob.glob(os.path.join(base, pat)):
                try: ctypes.CDLL(lib, mode=ctypes.RTLD_GLOBAL)
                except OSError: pass
    try:
        import ctranslate2
        gpu = ctranslate2.get_cuda_device_count() > 0
    except Exception:
        gpu = False
    model = WhisperModel(a.model, device='cuda' if gpu else 'cpu', compute_type='float16' if gpu else 'int8', download_root=a.models)
    # (phrase by phrase, as the singer breathes: the recogniser given a whole song of singing makes up text)
    spans, t0 = [], None
    for m in marks:
        if t0 is None: t0 = m['on']
        if m['pos'] == 'last': spans.append((t0, m['off'])); t0 = None
    ref = [(t, w, norm(w)) for t, w in words if norm(w)]
    PADS = (0.25, 0.4, 0.6)
    hit, hyp, said = [0.0] * len(ref), [], [False] * len(ref)
    firsts = set()  # (each phrase's first word)
    words_at = {t: w for t, w in words}
    for (b, e) in spans:
        idx = [i for i, r in enumerate(ref) if b - 0.3 <= r[0] <= e + 0.05]
        if idx: firsts.add(idx[0])
        # (heard three times, with 0.25, 0.4 and 0.6 s around the phrase: the recogniser takes or loses a whole phrase
        # by a few ms of silence, and one hearing moved the hymn's count by a quarter; a word counts by its share of the three)
        for pad in PADS:
            seg = y[max(0, int((b - pad) * 16000)):int((e + pad) * 16000)]
            if len(seg) < 4000: continue
            segs, _ = model.transcribe(seg, language=lang, beam_size=5, condition_on_previous_text=False, vad_filter=False, temperature=0.0)
            h = [w for w in (norm(w) for s in segs for w in s.text.split()) if w]
            for i, ok in zip(idx, align([ref[i][2] for i in idx], h)): hit[i] += ok / len(PADS)
            if pad == PADS[1]: hyp += h + ['|']
        # (the spoken reading of the same words, by the same recogniser: what it hears of the speaker is the measure's top)
        if a.speak and os.path.exists(a.speak) and lang in ('en', 'de', 'fr', 'it', 'fi') and idx:
            text = ' '.join(re.sub(r"-(?=\w)", '', re.sub(r"\s+", '', words_at[ref[i][0]])) for i in idx)
            flag = {'en': ['-en'], 'fi': []}.get(lang, ['-lang', lang])
            raw = subprocess.run([a.speak] + flag + ['-r', text], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL).stdout
            sp = np.frombuffer(raw[:len(raw) // 4 * 4], dtype=np.float32).astype(np.float64)
            if len(sp) > 4000:
                sp = sp[:len(sp) // 3 * 3].reshape(-1, 3).mean(axis=1).astype(np.float32)  # (48 kHz to 16)
                sp /= max(1e-9, np.abs(sp).max())
                segs, _ = model.transcribe(sp, language=lang, beam_size=5, condition_on_previous_text=False, vad_filter=False, temperature=0.0)
                hs = [w for w in (norm(w) for s in segs for w in s.text.split()) if w]
                for i, ok in zip(idx, align([ref[i][2] for i in idx], hs)): said[i] = ok
    print('words: %.1f of %d heard by the recogniser (%.0f %%; the mean of three hearings)' % (sum(hit), len(ref), 100.0 * sum(hit) / max(1, len(ref))))
    ratio = sum(hit) / max(1, sum(said)) if any(said) else None
    if any(said): print('  the same words spoken (%s): %d of %d (%.0f %%); of those heard spoken, heard sung: %.0f %%' % (os.path.basename(a.speak), sum(said), len(ref), 100.0 * sum(said) / len(ref), 100.0 * sum(h for h, s in zip(hit, said) if s) / max(1, sum(said))))
    missed = [(t, w) for (t, w, _), h in zip(ref, hit) if h == 0]
    # (where in the phrase the words are lost: its first word, after the breath, against the others)
    rest = [i for i in range(len(ref)) if i not in firsts]
    if firsts and rest:
        print('  by place: a phrase\'s first word heard %.0f %% sung (%.0f %% spoken), the others %.0f %% (%.0f %%)' % (
            100.0 * sum(hit[i] for i in firsts) / len(firsts), 100.0 * sum(said[i] for i in firsts) / len(firsts),
            100.0 * sum(hit[i] for i in rest) / len(rest), 100.0 * sum(said[i] for i in rest) / len(rest)))
    # (the pass mark: the sung words heard at least --pass-words, 0.7, as often as the same words spoken)
    if ratio is not None:
        ok = ratio >= a.pass_words
        print('  %s: sung against spoken %.2f (the mark %.2f)%s' % ('PASS' if ok else 'FAIL', ratio, a.pass_words, '' if sum(said) >= 0.5 * len(ref) else '; the spoken reading itself is heard under half: the reader\'s to mend first'))
        bad += 0 if ok else 1
    print('  never heard: ' + ' '.join('%s@%.0f' % (w, t) for t, w in missed[:60]))
    print('  the recogniser\'s text: ' + ' '.join(hyp[:80]))
    print('marks missed: %d' % bad)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
