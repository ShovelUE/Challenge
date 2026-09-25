"""Day 12 — synthesize the SFX + the theme (stdlib only, no samples, no AI): the honest "generated audio" tier.

Outputs (Saved/Generated/Audio/):
  day12_whoosh.wav        0.6 s  resonant band-pass noise whose centre sweeps 2.2 kHz -> 300 Hz  -> SW_AttackWhoosh (replaces the Day 9 wave)
  day12_hit.wav           0.3 s  pitch-dropping sine thump + a short crack                        -> SW_Hit (GCN_Attack_Impact)
  day12_chime.wav         0.6 s  four inharmonic partials with decays                             -> SW_Chime (the ranger's quest sting)
  day12_theme_valley.wav 24.0 s  Am-F-C-G additive pads, seeded pentatonic pluck melody, bass,
                                 a wind bed, crossfade loop                                       -> SW_ThemeValley (Music_Campfire)

Usage: python Scripts/synth_audio.py [out_dir]
Reuses write_wav / normalize / crossfade_loop / wind from Scripts/gen_ambient_waves.py (Day 9).
"""
import math
import os
import random
import sys
import wave

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_ambient_waves import RATE, crossfade_loop, normalize, wind, write_wav  # noqa: E402


class BandPass:
    """Chamberlin state-variable filter; call with the input sample and the centre frequency in Hz."""

    def __init__(self, q=4.0):
        self.low = 0.0
        self.band = 0.0
        self.q1 = 1.0 / q

    def __call__(self, x, fc):
        f1 = 2.0 * math.sin(math.pi * min(fc, RATE * 0.45) / RATE)
        self.low += f1 * self.band
        high = x - self.low - self.q1 * self.band
        self.band += f1 * high
        return self.band


def whoosh(seconds=0.6, seed=1201):
    rng = random.Random(seed)
    n = int(seconds * RATE)
    bp = BandPass(q=3.0)
    out = []
    for i in range(n):
        t = i / float(n)
        fc = 2200.0 * (300.0 / 2200.0) ** t                # exponential sweep down
        env = min(1.0, t / 0.08) * (1.0 - t) ** 1.3        # fast swing-in, long tail
        out.append(bp(rng.uniform(-1.0, 1.0), fc) * env)
    return normalize(out, 0.9)


def hit(seconds=0.3, seed=1202):
    rng = random.Random(seed)
    n = int(seconds * RATE)
    bp = BandPass(q=6.0)
    out = []
    phase = 0.0
    for i in range(n):
        t = i / float(RATE)
        freq = 60.0 + 80.0 * math.exp(-t * 18.0)         # 140 Hz -> 60 Hz thump
        phase += 2.0 * math.pi * freq / RATE
        thump = math.sin(phase) * math.exp(-t * 11.0)
        crack = bp(rng.uniform(-1.0, 1.0), 1500.0) * math.exp(-t * 60.0) * 0.8
        click = rng.uniform(-1.0, 1.0) * 0.5 if t < 0.004 else 0.0
        out.append(thump + crack + click)
    return normalize(out, 0.92)


def chime(seconds=0.6, base=880.0):
    n = int(seconds * RATE)
    partials = [(1.0, 1.0, 4.0), (1.5, 0.55, 5.5), (2.0, 0.35, 6.5), (3.01, 0.18, 9.0)]  # ratio, gain, decay
    out = []
    for i in range(n):
        t = i / float(RATE)
        s = 0.0
        for ratio, gain, decay in partials:
            s += gain * math.sin(2.0 * math.pi * base * ratio * t) * math.exp(-t * decay)
        s *= min(1.0, t / 0.004)
        out.append(s)
    return normalize(out, 0.85)


def _midi(n):
    return 440.0 * 2.0 ** ((n - 69) / 12.0)


def theme(seconds=24.0, seed=1203, bpm=80.0):
    rng = random.Random(seed)
    n = int(seconds * RATE)
    beat = 60.0 / bpm                                     # 0.75 s; 32 beats = 8 bars = 24 s
    chords = [(57, 60, 64), (53, 57, 60), (48, 52, 55), (55, 59, 62)]  # Am, F, C, G (MIDI)
    chord_len = seconds / len(chords)                     # 6 s each = 2 bars
    penta = [69, 72, 74, 76, 79, 81, 84]                  # A minor pentatonic, octave 5
    # melody: one note per beat with a seeded random walk, rests now and then
    melody = []
    idx = 3
    for b in range(int(seconds / beat)):
        if rng.random() < 0.18:
            melody.append(None)
            continue
        idx = max(0, min(len(penta) - 1, idx + rng.choice((-2, -1, -1, 0, 1, 1, 2))))
        melody.append(penta[idx])
    out = [0.0] * n
    # pads + bass per chord with cosine crossfades
    for ci, chord in enumerate(chords):
        start = int(ci * chord_len * RATE)
        end = min(n, int((ci + 1) * chord_len * RATE) + int(0.6 * RATE))
        for i in range(start, end):
            t = (i - start) / float(RATE)
            env = min(1.0, t / 0.6)
            if i > n - 1:
                break
            tail = end - i
            if tail < int(0.6 * RATE):
                env *= tail / float(int(0.6 * RATE))
            vib = 1.0 + 0.004 * math.sin(2.0 * math.pi * 5.0 * t)
            s = 0.0
            for note in chord:
                f = _midi(note - 12) * vib
                s += (math.sin(2.0 * math.pi * f * i / RATE)
                      + 0.5 * math.sin(2.0 * math.pi * 2.0 * f * i / RATE)
                      + 0.25 * math.sin(2.0 * math.pi * 3.0 * f * i / RATE)) / 3.0
            out[i] += 0.22 * env * s / len(chord)
            # bass on beats 1 and 3 of every bar
            tb = t % (4.0 * beat)
            for on in (0.0, 2.0 * beat):
                dt = tb - on
                if 0.0 <= dt < 1.2:
                    fb = _midi(chord[0] - 24)
                    out[i] += 0.18 * math.sin(2.0 * math.pi * fb * i / RATE) * math.exp(-dt * 3.0) * min(1.0, dt / 0.01)
    # plucked melody
    for b, note in enumerate(melody):
        if note is None:
            continue
        start = int(b * beat * RATE)
        length = int(1.4 * RATE)
        f = _midi(note)
        for k in range(length):
            i = start + k
            if i >= n:
                break
            t = k / float(RATE)
            s = (math.sin(2.0 * math.pi * f * t)
                 + math.sin(2.0 * math.pi * 3.0 * f * t) / 9.0
                 + math.sin(2.0 * math.pi * 5.0 * f * t) / 25.0)
            out[i] += 0.16 * s * math.exp(-t * 4.0) * min(1.0, t / 0.006)
    # wind bed underneath (Day 9 generator, one swell per loop)
    bed = wind(seconds=seconds, seed=seed + 7)
    for i in range(n):
        out[i] += 0.10 * bed[i % len(bed)]
    return normalize(crossfade_loop(out, 0.5), 0.85)


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(root, 'Saved', 'Generated', 'Audio')
    os.makedirs(out_dir, exist_ok=True)
    jobs = (('day12_whoosh.wav', whoosh), ('day12_hit.wav', hit), ('day12_chime.wav', chime), ('day12_theme_valley.wav', theme))
    for name, fn in jobs:
        path = os.path.join(out_dir, name)
        write_wav(path, fn())
        with wave.open(path, 'rb') as w:
            print('%s rate=%d channels=%d frames=%d duration=%.3fs bytes=%d' % (
                name, w.getframerate(), w.getnchannels(), w.getnframes(), w.getnframes() / float(w.getframerate()), os.path.getsize(path)))


if __name__ == '__main__':
    main()
