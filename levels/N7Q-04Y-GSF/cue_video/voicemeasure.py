#!/usr/bin/env python3
"""Measure spoken words made by macOS `say`: where the sound really starts and ends, level, pitch, brightness.

Usage: .venv/bin/python -I levels/N7Q-04Y-GSF/cue_video/voicemeasure.py <file.wav> ...     (prints one line per file)
Also imported by cues.py (measure()).

Onset/offset: the first and last 2 ms window whose RMS is within 40 dB of the word's loudest 10 ms window (the
synthesizer pads the front and back with silence or near-silence). Pitch: median of autocorrelation estimates over
the voiced 20 ms windows (70-400 Hz). Brightness: spectral centroid of the voiced part.
"""
import struct, sys, wave
import numpy as np


def read_wav(path):
    """mono float32 and the sample rate; reads 16-bit PCM and 32-bit float WAVE"""
    with open(path, 'rb') as f: d = f.read()
    assert d[:4] == b'RIFF' and d[8:12] == b'WAVE', path
    o, fmt, data = 12, None, None
    while o + 8 <= len(d):
        cid, sz = d[o:o + 4], struct.unpack_from('<I', d, o + 4)[0]
        body = d[o + 8:o + 8 + sz]
        if cid == b'fmt ': fmt = struct.unpack_from('<HHIIHH', body, 0)
        elif cid == b'data': data = body
        o += 8 + sz + (sz & 1)
    tag, ch, rate, _, _, bits = fmt
    if tag == 3 or (tag == 0xFFFE and bits == 32): x = np.frombuffer(data, '<f4').astype(np.float64)
    elif bits == 16: x = np.frombuffer(data, '<i2').astype(np.float64) / 32768.0
    else: raise ValueError(f'{path}: format {tag}/{bits}')
    x = x.reshape(-1, ch).mean(axis=1)
    return x, rate


def yin_f0(seg, rate, fmin=60.0, fmax=400.0, thr=0.15):
    """YIN (de Cheveigne & Kawahara 2002): the first lag whose cumulative-mean-normalised difference dips below thr"""
    W = len(seg) // 2
    lo, hi = int(rate / fmax), int(rate / fmin)
    if hi >= W: return 0.0
    d = np.array([np.sum((seg[:W] - seg[t:t + W]) ** 2) for t in range(hi + 2)])
    cm = d.copy(); cm[0] = 1.0
    cs = np.cumsum(d[1:])
    cm[1:] = d[1:] * np.arange(1, len(d)) / np.maximum(cs, 1e-20)
    for t in range(lo, hi):
        if cm[t] < thr:
            while t + 1 < hi and cm[t + 1] < cm[t]: t += 1
            a, b, c = cm[t - 1], cm[t], cm[t + 1]          # parabolic refinement
            den = a - 2 * b + c
            return rate / (t + (0.5 * (a - c) / den if den else 0.0))
    return 0.0


def measure(x, rate, floor_db=-30.0):
    w = int(rate * 0.002)
    n = len(x) // w
    rms = np.sqrt(np.mean(x[:n * w].reshape(n, w) ** 2, axis=1) + 1e-20)
    w10 = 5
    loud = np.sqrt(np.convolve(rms ** 2, np.ones(w10) / w10, mode='same'))
    top = loud.max()
    on = np.where(rms > top * 10 ** (floor_db / 20))[0]
    onset, offset = on[0] * w / rate, (on[-1] + 1) * w / rate
    vowel = np.where(rms > top * 10 ** (-10 / 20))[0][0] * w / rate     # where the vowel is in full voice
    # loudness of the voiced part (RMS over windows within 20 dB of the top)
    v = rms > top * 0.1
    voiced_rms = np.sqrt(np.mean(rms[v] ** 2))
    # pitch contour (YIN on 40 ms windows every 10 ms where the word is within 15 dB of its top)
    f0s, cents = [], []
    W = int(rate * 0.04)
    for i in range(int(onset * rate), int(offset * rate) - W, int(rate * 0.01)):
        seg = x[i:i + W]
        if np.sqrt(np.mean(seg ** 2)) < top * 10 ** (-15 / 20): continue
        f = yin_f0(seg, rate)
        if f: f0s.append(f)
        sp = np.abs(np.fft.rfft(seg * np.hanning(W))); fr = np.fft.rfftfreq(W, 1 / rate)
        cents.append(float((sp * fr).sum() / (sp.sum() + 1e-12)))
    f0s = np.array(f0s)
    q = max(1, len(f0s) // 4)
    return dict(onset=float(onset), vowel=float(vowel), offset=float(offset), dur=float(offset - onset), length=len(x) / rate,
                peak_db=float(20 * np.log10(np.abs(x).max() + 1e-12)), rms_db=float(20 * np.log10(voiced_rms + 1e-12)),
                f0=float(np.median(f0s)) if len(f0s) else 0.0,
                f0_start=float(np.median(f0s[:q])) if len(f0s) else 0.0, f0_end=float(np.median(f0s[-q:])) if len(f0s) else 0.0,
                centroid=float(np.median(cents)) if cents else 0.0, clipped=int((np.abs(x) >= 0.999).sum()),
                first_sample=float(abs(x[0])))


if __name__ == '__main__':
    for p in sys.argv[1:]:
        x, r = read_wav(p)
        m = measure(x, r)
        print(f"{p.rsplit('/', 1)[-1]:36s} {r} Hz onset {m['onset']*1000:5.1f} vowel {m['vowel']*1000:5.1f} word {m['dur']*1000:5.1f} "
              f"file {m['length']*1000:5.1f} ms | peak {m['peak_db']:5.1f} rms {m['rms_db']:5.1f} dB | f0 {m['f0']:5.1f} "
              f"({m['f0_start']:5.1f} -> {m['f0_end']:5.1f}) Hz | centroid {m['centroid']:5.0f} Hz | clip {m['clipped']}")
