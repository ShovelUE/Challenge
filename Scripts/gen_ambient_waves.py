"""Day 9 — synthesize the three ambient WAVs (stdlib only) that seed the audio foundation.

Outputs (Saved/Generated/):
  day9_wind_loop.wav    8 s  brown noise with a one-cycle swell, seamless loop  -> SW_WindLoop  (PC ambient bed)
  day9_river_loop.wav   6 s  low-passed noise with a slow burble, seamless loop -> SW_RiverLoop (AmbientSound at the ford)
  day9_attack_whoosh.wav 0.35 s noise burst whose low-pass sweeps down          -> SW_AttackWhoosh (melee sweep)

Usage: python Scripts/gen_ambient_waves.py [out_dir]
"""
import math
import os
import random
import struct
import sys
import wave

RATE = 22050


def crossfade_loop(samples, fade_seconds):
    """Blend the tail into the head so the clip loops without a click; the tail is dropped."""
    n = int(fade_seconds * RATE)
    if n <= 0 or n * 2 > len(samples):
        return samples
    body = samples[:-n]
    tail = samples[-n:]
    for i in range(n):
        t = i / float(n)
        body[i] = body[i] * t + tail[i] * (1.0 - t)
    return body


def normalize(samples, peak):
    m = max(abs(s) for s in samples) or 1.0
    k = peak / m
    return [s * k for s in samples]


def write_wav(path, samples):
    data = struct.pack('<%dh' % len(samples), *[int(max(-1.0, min(1.0, s)) * 32767) for s in samples])
    with wave.open(path, 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(data)


def wind(seconds=8.0, seed=9):
    rng = random.Random(seed)
    n = int(seconds * RATE)
    out = []
    brown = 0.0
    for i in range(n):
        brown = 0.997 * brown + rng.uniform(-1.0, 1.0) * 0.02
        t = i / float(RATE)
        swell = 0.6 + 0.4 * math.sin(2.0 * math.pi * t / seconds)  # one full cycle per loop
        out.append(brown * swell)
    return normalize(crossfade_loop(out, 0.5), 0.8)


def river(seconds=6.0, seed=19):
    rng = random.Random(seed)
    n = int(seconds * RATE)
    out = []
    lp = 0.0
    lp2 = 0.0
    for i in range(n):
        white = rng.uniform(-1.0, 1.0)
        lp = lp + 0.22 * (white - lp)        # ~1 kHz one-pole low-pass
        lp2 = lp2 + 0.6 * (lp - lp2)          # a second, softer stage
        t = i / float(RATE)
        burble = 0.8 + 0.2 * math.sin(2.0 * math.pi * 0.5 * t)  # 3 cycles per loop
        out.append((0.7 * lp2 + 0.3 * lp) * burble)
    return normalize(crossfade_loop(out, 0.3), 0.8)


def whoosh(seconds=0.35, seed=29):
    rng = random.Random(seed)
    n = int(seconds * RATE)
    out = []
    lp = 0.0
    for i in range(n):
        t = i / float(n)
        alpha = 0.75 * (1.0 - t) + 0.05 * t   # low-pass sweeps down as the swing decays
        lp = lp + alpha * (rng.uniform(-1.0, 1.0) - lp)
        env = min(1.0, t / 0.06) * (1.0 - t) ** 1.5
        out.append(lp * env)
    return normalize(out, 0.9)


def main():
    out_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'Saved', 'Generated')
    os.makedirs(out_dir, exist_ok=True)
    for name, samples in (('day9_wind_loop.wav', wind()), ('day9_river_loop.wav', river()), ('day9_attack_whoosh.wav', whoosh())):
        path = os.path.join(out_dir, name)
        write_wav(path, samples)
        with wave.open(path, 'rb') as w:
            print('%s rate=%d channels=%d frames=%d duration=%.3fs bytes=%d' % (
                name, w.getframerate(), w.getnchannels(), w.getnframes(), w.getnframes() / float(w.getframerate()), os.path.getsize(path)))


if __name__ == '__main__':
    main()
