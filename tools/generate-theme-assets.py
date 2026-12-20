#!/usr/bin/env python3
# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Generates the themes' sounds and textures, so every asset in themes/ is the
# project's own work, reproducible from this script (standard library only,
# fixed seeds).
#
# Ember's sounds are synthesized from the descriptions the looks spec approved
# (artbook edition 5.13, "Sound (Ember)") and mastered to its loudness
# targets: momentary loudness (ITU-R BS.1770, 400 ms) for feedback, integrated
# loudness for the ambiance, at full system volume. Petal (the second-theme
# test's theme, not shipped) keeps its placeholder sounds, mastered to Ember's
# targets so a pack switch keeps the levels; its paper grain follows the
# looks spec's texture.
#
# Every sound that is not a loop starts on 0 and ends in a 10 ms raised-cosine
# fade, so nothing clicks; tests/theme_assets_test.cpp checks the files.
#
#   python3 tools/generate-theme-assets.py   (from the project root)

import math
import os
import random
import struct
import wave
import zlib

RATE = 48000  # PipeWire's usual rate: no resampling on the way out
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "themes")


def fade_out(samples, seconds=0.010):
    """A raised-cosine fade over the last `seconds`, ending on 0."""
    out = list(samples)
    n = min(len(out), int(RATE * seconds))
    for i in range(n):
        out[len(out) - n + i] *= 0.5 * (1 + math.cos(math.pi * (i + 1) / n))
    if out:
        out[0] = 0.0
    return out


# TH-06 (maintainer, 2026-12-08): the 400 ms momentary loudness under-reads
# a short transient, so a feedback sound may also not peak above -9 dBTP, and
# its loudest 50 ms keeps the order of the targets (checked in main()).
TRUE_PEAK_CEILING = -9.0
SHORT_WINDOW = 0.05
short_levels = {}  # file -> (target, loudest 50 ms in LUFS)


def true_peak_db(samples, factor=4, taps_per_phase=12):
    """The true peak (ITU-R BS.1770-4 annex 2): the peak of the signal
    oversampled 4x through a windowed-sinc interpolator."""
    half = taps_per_phase // 2
    phases = []
    for p in range(factor):
        frac = p / factor
        taps = []
        for k in range(-half + 1, half + 1):
            x = k - frac
            sinc = 1.0 if abs(x) < 1e-12 else math.sin(math.pi * x) / (math.pi * x)
            window = 0.5 * (1 + math.cos(math.pi * x / half)) if abs(x) < half else 0.0
            taps.append(sinc * window)
        phases.append(taps)
    n = len(samples)
    peak = 0.0
    for i in range(n):
        for taps in phases:
            acc = 0.0
            for j, t in enumerate(taps):
                k = i + j - half + 1
                if 0 <= k < n:
                    acc += samples[k] * t
            peak = max(peak, abs(acc))
    return 20 * math.log10(max(peak, 1e-12))


def short_max_lufs(samples, window=SHORT_WINDOW):
    """The loudest `window` of K-weighted level (the sound padded)."""
    win = int(window * RATE)
    weighted = k_weighting(samples + [0.0] * win)
    hop = max(1, int(0.005 * RATE))
    return max(block_loudness(weighted, i, win) for i in range(0, max(1, len(weighted) - win + 1), hop))


def write_wav(path, samples, loudness=None, integrated=False, loop=False):
    """Writes 16-bit mono. With `loudness` (LUFS), scales the sound to it;
    without, normalizes the peak to about -1 dBFS. A sound that is not a
    loop gets fade_out()."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if not loop:
        samples = fade_out(samples)
    peak = max(1e-9, max(abs(s) for s in samples))
    if loudness is None:
        scale = 0.89 / peak
    else:
        measured = integrated_lufs(samples) if integrated else momentary_max_lufs(samples)
        scale = 10 ** ((loudness - measured) / 20)
        if peak * scale > 0.99:
            raise SystemExit(f"{path}: {loudness} LUFS would clip")
    out = [max(-1.0, min(1.0, s * scale)) for s in samples]
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(round(s * 32767))) for s in out))
    if loudness is not None:
        quantized = [int(round(s * 32767)) / 32767 for s in out]
        got = integrated_lufs(quantized) if integrated else momentary_max_lufs(quantized)
        line = f"{os.path.relpath(path, ROOT)}: {got:.1f} LUFS ({'integrated' if integrated else 'momentary'}, target {loudness})"
        if not loop:
            tp = true_peak_db(quantized)
            short = short_max_lufs(quantized)
            short_levels[os.path.relpath(path, ROOT)] = (loudness, short)
            line += f", true peak {tp:.1f} dBTP, 50 ms {short:.1f} LUFS"
            # Ember's feedback under -9 dBTP; Petal, a test theme, under -1.
            ceiling = TRUE_PEAK_CEILING if os.path.relpath(path, ROOT).startswith("ember/") else -1.0
            if tp > ceiling:
                raise SystemExit(f"{line}: true peak above {ceiling} dBTP")
        print(line)


# ---- loudness (ITU-R BS.1770-4), mono ----

def biquad(samples, b, a):
    out = []
    x1 = x2 = y1 = y2 = 0.0
    for x in samples:
        y = b[0] * x + b[1] * x1 + b[2] * x2 - a[1] * y1 - a[2] * y2
        x2, x1, y2, y1 = x1, x, y1, y
        out.append(y)
    return out


def k_weighting(samples):
    """The two K-weighting stages, designed for RATE (as in the standard)."""
    # Stage 1: high shelf, +4 dB above about 1.7 kHz.
    f0, gain, q = 1681.974450955533, 3.999843853973347, 0.7071752369554196
    k = math.tan(math.pi * f0 / RATE)
    vh = 10 ** (gain / 20)
    vb = vh ** 0.4996667741545416
    a0 = 1 + k / q + k * k
    b = [(vh + vb * k / q + k * k) / a0, 2 * (k * k - vh) / a0, (vh - vb * k / q + k * k) / a0]
    a = [1.0, 2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0]
    s1 = biquad(samples, b, a)
    # Stage 2: high pass at about 38 Hz.
    f0, q = 38.13547087602444, 0.5003270373238773
    k = math.tan(math.pi * f0 / RATE)
    a0 = 1 + k / q + k * k
    b = [1.0, -2.0, 1.0]
    a = [1.0, 2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0]
    return biquad(s1, b, a)


def block_loudness(weighted, start, length):
    seg = weighted[start:start + length]
    power = sum(v * v for v in seg) / length
    return -0.691 + 10 * math.log10(max(power, 1e-20))


def momentary_max_lufs(samples):
    """The loudest 400 ms window (the sound padded with silence)."""
    win = int(0.4 * RATE)
    weighted = k_weighting(samples + [0.0] * win)
    hop = int(0.01 * RATE)
    return max(block_loudness(weighted, i, win) for i in range(0, max(1, len(weighted) - win + 1), hop))


def integrated_lufs(samples):
    """Gated integrated loudness: 400 ms blocks, 75 % overlap."""
    weighted = k_weighting(samples)
    win, hop = int(0.4 * RATE), int(0.1 * RATE)
    blocks = [block_loudness(weighted, i, win) for i in range(0, len(weighted) - win + 1, hop)]
    gated = [l for l in blocks if l > -70]
    mean = lambda ls: -0.691 + 10 * math.log10(sum(10 ** ((l + 0.691) / 10) for l in ls) / len(ls))
    relative = mean(gated) - 10
    return mean([l for l in gated if l > relative])


def env(t, attack, decay):
    """Fast attack, exponential decay."""
    a = min(1.0, t / attack) if attack > 0 else 1.0
    return a * math.exp(-t / decay)


def lowpass(samples, cutoff):
    rc = 1 / (2 * math.pi * cutoff)
    alpha = (1 / RATE) / (rc + 1 / RATE)
    out, y = [], 0.0
    for s in samples:
        y += alpha * (s - y)
        out.append(y)
    return out


def highpass(samples, cutoff):
    low = lowpass(samples, cutoff)
    return [s - l for s, l in zip(samples, low)]


def bandpass_sweep(samples, f_from, f_to, q=2.0):
    """A resonant band pass whose center glides from f_from to f_to."""
    out = []
    x1 = x2 = y1 = y2 = 0.0
    n = len(samples)
    for i, x in enumerate(samples):
        f = f_from * (f_to / f_from) ** (i / max(1, n - 1))
        w = 2 * math.pi * f / RATE
        alpha = math.sin(w) / (2 * q)
        a0 = 1 + alpha
        b0, b2 = alpha / a0, -alpha / a0
        a1, a2 = -2 * math.cos(w) / a0, (1 - alpha) / a0
        y = b0 * x + b2 * x2 - a1 * y1 - a2 * y2
        x2, x1, y2, y1 = x1, x, y1, y
        out.append(y)
    return out


def loop_crossfade(samples, fade):
    """Makes a loop seamless: the tail fades into the head. Equal power, for
    noise (uncorrelated): a linear fade dips 3 dB at its middle."""
    n = len(samples) - fade
    out = samples[:n]
    for i in range(fade):
        k = i / fade
        out[i] = samples[n + i] * math.sqrt(1 - k) + samples[i] * math.sqrt(k)
    return out


def silence(seconds):
    return [0.0] * int(RATE * seconds)


# ---- Ember (looks spec, "Sound (Ember)"). Every event has a sound. ----

# The glass's partials. Re-voiced out of 2-5 kHz, the ear's most sensitive
# band, where clicks repeated over a session tire (audit TH-05, maintainer
# 2026-12-08): a body below 2 kHz and air above 5 kHz, nothing between.
GLASS = [(1760, 1.0), (5600, 0.4), (8400, 0.18)]


def tick(decay=0.009, seconds=0.045, partials=GLASS):
    n = int(RATE * seconds)
    return [sum(a * math.sin(2 * math.pi * f * i / RATE) for f, a in partials) * env(i / RATE, 0.0006, decay) for i in range(n)]


def glass_tick():
    """aim: a glass tick, one per slice crossed."""
    return tick(decay=0.018, seconds=0.08)


def glass_tick_low():
    """back: the glass tick, a fifth lower and softer (softer: its loudness)."""
    return tick(decay=0.016, seconds=0.07, partials=[(1173.3, 1.0), (5280, 0.32)])


def glass_tick_high():
    """submenu: a lighter, higher glass tick (higher, shorter, thinner): its
    air above 5 kHz leads, over a softer body."""
    return tick(decay=0.014, seconds=0.06, partials=[(1568, 0.55), (6272, 0.8)])


def ratchet_tick(bright=False):
    """tick: a sports watch's bezel turning one detent, for every haptic tick:
    the pawl's strike and, 4 ms later, its smaller landing; inharmonic metal
    partials over a very short noise burst. About 30 ms. The metal sits
    below 2 kHz and its sparkle above 5 kHz (TH-05)."""
    partials = [(1520, 1.0), (5650, 0.55), (9800, 0.3)] if bright else [(1240, 1.0), (1790, 0.6), (5400, 0.35)]
    rnd = random.Random(7)
    n = int(RATE * 0.03)
    noise = highpass(highpass([rnd.uniform(-1, 1) for _ in range(n)], 5500), 5500)
    out = [0.0] * n
    for start, level in ((0.0, 1.0), (0.004, 0.45)):
        first = int(RATE * start)
        for i in range(first, n):
            t = (i - first) / RATE
            ring = sum(a * math.sin(2 * math.pi * f * t) for f, a in partials)
            out[i] += level * (ring * env(t, 0.0008, 0.0045) + 0.8 * noise[i - first] * env(t, 0.0003, 0.0008))
    tail = int(RATE * 0.003)
    for i in range(tail):
        out[n - 1 - i] *= i / tail
    return out


def glass_tick_fine():
    """dial: a fine glass tick per step, quieter than the aim tick."""
    return tick(decay=0.008, seconds=0.04, partials=[(1480, 1.0), (5900, 0.45)])


def glass_click():
    """notch: a firm glass click with the haptic click: a lower body under a
    short, high noise transient."""
    rnd = random.Random(6613)
    n = int(RATE * 0.2)
    body = [(990, 1.0), (1585, 0.6), (5300, 0.25)]
    snap = highpass(highpass([rnd.uniform(-1, 1) for _ in range(n)], 5500), 5500)
    out = []
    for i in range(n):
        t = i / RATE
        tone = sum(a * math.sin(2 * math.pi * f * t) for f, a in body) * env(t, 0.002, 0.06)
        out.append(tone + snap[i] * env(t, 0.0003, 0.0015) * 0.5)
    return out


def glass_tap(rising):
    """flip: a two-tone glass tap, rising for on and falling for off."""
    low, high = 1318.5, 1760.0  # a fourth apart, E6 and A6
    first, second = (low, high) if rising else (high, low)
    out = []
    for f, start in ((first, 0.0), (second, 0.07)):
        n0 = int(RATE * start)
        note = [sum(a * math.sin(2 * math.pi * f * r * i / RATE) for r, a in ((1, 1.0), (4.2, 0.3))) * env(i / RATE, 0.0008, 0.02) for i in range(int(RATE * 0.11))]
        out += [0.0] * (n0 + len(note) - len(out))
        for i, v in enumerate(note):
            out[n0 + i] += v
    return out


def glass_breath(f_from=800, f_to=1900, shimmer_hz=5600):
    """open: a glass breath, a short, soft airy swell, rising (its band below
    2 kHz and a shimmer above 5 kHz, TH-05)."""
    rnd = random.Random(7121)
    n = int(RATE * 0.26)
    noise = [rnd.uniform(-1, 1) for _ in range(n)]
    airy = bandpass_sweep(noise, f_from, f_to, q=1.4)
    shimmer = [0.2 * math.sin(2 * math.pi * shimmer_hz * i / RATE) for i in range(n)]
    out = []
    for i in range(n):
        t = i / n
        swell = math.sin(math.pi * min(1.0, t / 0.8) / 2) ** 2 * (1 - max(0.0, (t - 0.8) / 0.2))
        out.append((airy[i] + shimmer[i] * t) * swell)
    return out


def glass_breath_falling():
    """cancel: the glass breath reversed, falling and quieter."""
    return list(reversed(glass_breath()))


def soft_chime():
    """select: a soft chime (rung out until below -60 dB); its upper partial
    moved above 5 kHz (TH-05)."""
    n = int(RATE * 1.6)
    partials = [(880, 1.0, 0.35), (1322.5, 0.5, 0.25), (1760, 0.18, 0.15), (5280, 0.06, 0.06)]
    return [sum(a * math.sin(2 * math.pi * f * i / RATE) * env(i / RATE, 0.006, d) for f, a, d in partials) for i in range(n)]


def two_note_chime():
    """notification: a soft two-note glass chime (rung out until below -60 dB);
    its overtones above 5 kHz, not on the 2-5 kHz harmonics (TH-05)."""
    out = [0.0] * int(RATE * 1.9)
    for f0, start in ((1046.5, 0.0), (1568.0, 0.16)):  # C6, then G6
        n0 = int(RATE * start)
        for i in range(len(out) - n0):
            t = i / RATE
            out[n0 + i] += sum(a * math.sin(2 * math.pi * f0 * r * t) * env(t, 0.005, d) for r, a, d in ((1, 1.0, 0.3), (5.4, 0.12, 0.1)))
    return out


def glass_rim():
    """pull: a finger drawn round the rim of a glass, for a destructive slice
    sliding out (the maintainer, 2026-12-20). A loop of 2 s, recorded as it
    sounds just before the notch: FeedbackSounds::slide() plays it an octave
    lower at the start and brings it up. There its two notes are the notch
    click's own body (990 and 1585 Hz), so the tension ends in the click.
    Each note is a pair a little apart, which shimmers; the finger's catch and
    slip is a ripple of 26 Hz, half as fast at the start. The skin on the glass
    is a little noise above 9 kHz (played an octave lower, 4.5 kHz). Every
    part makes whole cycles in 2 s; the noise loops by a crossfade."""
    rnd = random.Random(1220)
    seconds = 2.0
    fade = int(RATE * 0.25)
    n = int(RATE * seconds)
    white = [rnd.uniform(-1, 1) for _ in range(n + fade)]
    skin = loop_crossfade(highpass(highpass(highpass(white, 9000), 9000), 9000), fade)
    notes = [(990.0, 1.0), (992.5, 0.55), (1585.0, 0.32), (1588.5, 0.18), (5300.0, 0.05)]
    out = []
    for i in range(n):
        t = i / RATE
        slip = 0.5 - 0.5 * math.cos(2 * math.pi * 26 * t)
        tone = sum(a * math.sin(2 * math.pi * f * t) for f, a in notes)
        out.append(tone * (0.62 + 0.38 * slip) + 0.22 * skin[i] * (0.35 + 0.65 * slip))
    return out


# ---- TH-17 (maintainer, 2026-12-08): soft Ember sounds for the three events
# that had none. PLACEHOLDER voices and levels, in the glass family. ----

def glass_fold():
    """notificationFold: a notification folding away, the two-note chime's
    notes falling, short and soft."""
    out = [0.0] * int(RATE * 0.7)
    for f0, start in ((1568.0, 0.0), (1046.5, 0.09)):  # G6, then C6
        n0 = int(RATE * start)
        for i in range(len(out) - n0):
            t = i / RATE
            out[n0 + i] += sum(a * math.sin(2 * math.pi * f0 * r * t) * env(t, 0.004, d) for r, a, d in ((1, 1.0, 0.12), (5.4, 0.08, 0.05)))
    return out


def glass_dodge():
    """timepieceDodge: the Timepiece sliding out of the way, a brief low air
    sweep."""
    return glass_breath(f_from=1500, f_to=600, shimmer_hz=6200)


def glass_wake():
    """timepieceWake: the Timepiece waking, a soft rising glass note over a
    little air."""
    n = int(RATE * 0.35)
    breath = glass_breath(f_from=700, f_to=1500, shimmer_hz=5800)
    out = [0.0] * n
    for i in range(n):
        t = i / RATE
        phase = 2 * math.pi * (1175 * t + 300 * (min(t, 0.2) ** 2 / 0.4 + max(0.0, t - 0.2)))  # D6 gliding up 300 Hz
        out[i] = 0.5 * math.sin(phase) * env(t, 0.02, 0.09) + 0.6 * (breath[i] if i < len(breath) else 0.0)
    return out


def warm_room_tone():
    """ambiance: a low, warm room tone (a loop of 4 s). Warm, but where a
    laptop speaker plays it (audit 2026-12-06 TH-01: the first take had 93 %
    of its power below 150 Hz and was silent on speakers): a brown-noise
    floor high-passed at 45 Hz (third order), a band of noise at 150 to
    600 Hz, and a soft hum at 110, 165 and 220 Hz. The hum's partials make whole cycles in
    4 s, so it loops by itself; the noise loops by an equal-power crossfade."""
    rnd = random.Random(1017)
    fade = int(RATE * 0.5)
    n = int(RATE * 4.0) + fade
    brown, y = [], 0.0
    for _ in range(n):
        y = 0.995 * y + rnd.uniform(-1, 1) * 0.06
        brown.append(y)
    floor = lowpass(highpass(highpass(highpass(brown, 45), 45), 45), 300)
    white = [rnd.uniform(-1, 1) for _ in range(n)]
    band = lowpass(lowpass(highpass(highpass(white, 150), 150), 600), 600)
    bed = loop_crossfade([0.55 * f + 0.9 * b for f, b in zip(floor, band)], fade)
    hum = [0.020 * math.sin(2 * math.pi * 110 * i / RATE) + 0.014 * math.sin(2 * math.pi * 165 * i / RATE)
           + 0.010 * math.sin(2 * math.pi * 220 * i / RATE) for i in range(len(bed))]
    return [b + h for b, h in zip(bed, hum)]


# ---- Petal: "a paper rustle on open, a muted pluck per slice; ambiance: a
# light breeze through leaves" (artbook p. 28) ----

def paper_rustle():
    rnd = random.Random(2203)
    n = int(RATE * 0.28)
    noise = highpass([rnd.uniform(-1, 1) for _ in range(n)], 1800)
    out = []
    crackle = 0.0
    for i, s in enumerate(noise):
        t = i / RATE
        if rnd.random() < 0.004:
            crackle = rnd.uniform(0.6, 1.0)
        crackle *= 0.995
        shape = min(1.0, t / 0.02) * math.exp(-max(0.0, t - 0.06) / 0.07)
        out.append(s * shape * (0.35 + crackle))
    return lowpass(out, 7000)


def muted_pluck():
    """Karplus-Strong with heavy damping: a muted string."""
    rnd = random.Random(3307)
    period = int(RATE / 330)
    buf = [rnd.uniform(-1, 1) for _ in range(period)]
    n = int(RATE * 0.22)
    out = []
    for i in range(n):
        s = buf[i % period]
        nxt = buf[(i + 1) % period]
        buf[i % period] = 0.47 * (s + nxt)  # 0.94 overall: muted
        out.append(s * env(i / RATE, 0.001, 0.06))
    return lowpass(out, 2400)


def two_plucks():
    """Petal's notification: two muted plucks a fifth apart (PLACEHOLDER: the
    artbook gives Petal no notification sound; the shape of Ember's two-note
    chime in Petal's voice)."""
    rnd = random.Random(3311)
    out = [0.0] * int(RATE * 0.6)
    for freq, start in ((392.0, 0.0), (587.3, 0.15)):  # G4, then D5
        period = int(RATE / freq)
        buf = [rnd.uniform(-1, 1) for _ in range(period)]
        n0 = int(RATE * start)
        for i in range(len(out) - n0):
            s = buf[i % period]
            buf[i % period] = 0.48 * (s + buf[(i + 1) % period])
            out[n0 + i] += s * env(i / RATE, 0.001, 0.14)
    # The random string start carries DC: high-passed out.
    return lowpass(highpass(highpass(out, 90), 90), 2600)


def breeze():
    rnd = random.Random(4409)
    n = int(RATE * 5.0)
    noise = [rnd.uniform(-1, 1) for _ in range(n)]
    band = lowpass(highpass(noise, 300), 2200)
    out = []
    for i, s in enumerate(band):
        t = i / RATE
        gust = 0.55 + 0.3 * math.sin(2 * math.pi * 0.2 * t) + 0.15 * math.sin(2 * math.pi * 0.53 * t + 1.3)
        out.append(s * gust)
    return loop_crossfade(out, int(RATE * 0.6))


# ---- Petal's surface texture (looks spec): matte paper grain, fractal
# noise of 2 octaves at a base frequency of 0.9 per pixel, seed 3, warm brown
# (0.35, 0.30, 0.25). The spec's noise is SVG's feTurbulence; this is a
# tileable value-noise stand-in with the same octaves, frequency and color.
# The theme's grain (0.1) is the spec's opacity. ----

def write_png(path, width, height, rgba_rows):
    os.makedirs(os.path.dirname(path), exist_ok=True)

    def chunk(kind, data):
        c = struct.pack(">I", len(data)) + kind + data
        return c + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    raw = b"".join(b"\x00" + bytes(row) for row in rgba_rows)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def paper_grain(size=128, base_frequency=0.9, octaves=2, seed=3, color=(0.35, 0.30, 0.25)):
    rnd = random.Random(seed)
    grids = []
    for o in range(octaves):
        cells = max(1, int(round(size * base_frequency * 2 ** o)))
        grids.append([[rnd.random() for _ in range(cells)] for _ in range(cells)])

    def sample(grid, x, y):
        cells = len(grid)
        gx, gy = x * cells / size, y * cells / size
        x0, y0 = int(gx) % cells, int(gy) % cells
        x1, y1 = (x0 + 1) % cells, (y0 + 1) % cells
        fx, fy = gx - int(gx), gy - int(gy)
        top = grid[y0][x0] * (1 - fx) + grid[y0][x1] * fx
        bottom = grid[y1][x0] * (1 - fx) + grid[y1][x1] * fx
        return top * (1 - fy) + bottom * fy

    rgb = [int(round(255 * c)) for c in color]
    rows = []
    for y in range(size):
        row = []
        for x in range(size):
            v = sum(sample(g, x, y) / 2 ** o for o, g in enumerate(grids)) / sum(1 / 2 ** o for o in range(octaves))
            row += rgb + [int(round(255 * v))]
        rows.append(row)
    return rows


def check_short_order(levels, slack=3.0):
    """A sound meant to be quieter (its loudness target) is not more than
    `slack` LU louder than a louder one over its loudest 50 ms (TH-06: the
    tick, the quietest, matched the select chime there)."""
    bad = []
    for a, (ta, sa) in levels.items():
        for b, (tb, sb) in levels.items():
            if ta < tb - 0.5 and sa > sb + slack:
                bad.append(f"{a} (target {ta}, 50 ms {sa:.1f}) is louder than {b} (target {tb}, 50 ms {sb:.1f})")
    if bad:
        raise SystemExit("short-window order:\n  " + "\n  ".join(bad))


def main():
    ember = os.path.join(ROOT, "ember", "sounds")
    write_wav(os.path.join(ember, "glass-breath.wav"), glass_breath(), -28)
    write_wav(os.path.join(ember, "glass-tick.wav"), glass_tick(), -30)
    write_wav(os.path.join(ember, "ratchet-tick.wav"), ratchet_tick(), -34)
    write_wav(os.path.join(ember, "soft-chime.wav"), soft_chime(), -24)
    write_wav(os.path.join(ember, "glass-tick-low.wav"), glass_tick_low(), -32)
    write_wav(os.path.join(ember, "glass-breath-falling.wav"), glass_breath_falling(), -34)
    write_wav(os.path.join(ember, "glass-tick-high.wav"), glass_tick_high(), -30)
    write_wav(os.path.join(ember, "glass-tick-fine.wav"), glass_tick_fine(), -34)
    write_wav(os.path.join(ember, "glass-click.wav"), glass_click(), -27)
    write_wav(os.path.join(ember, "glass-rim.wav"), glass_rim(), -31, integrated=True, loop=True)
    write_wav(os.path.join(ember, "glass-tap-rising.wav"), glass_tap(True), -28)
    write_wav(os.path.join(ember, "glass-tap-falling.wav"), glass_tap(False), -28)
    write_wav(os.path.join(ember, "glass-chime-two-note.wav"), two_note_chime(), -20)
    # TH-17: the three events that had no sound (PLACEHOLDER levels).
    write_wav(os.path.join(ember, "glass-fold.wav"), glass_fold(), -28)
    write_wav(os.path.join(ember, "glass-dodge.wav"), glass_dodge(), -36)
    write_wav(os.path.join(ember, "glass-wake.wav"), glass_wake(), -32)
    write_wav(os.path.join(ember, "warm-room-tone.wav"), warm_room_tone(), -42, integrated=True, loop=True)
    check_short_order({k: v for k, v in short_levels.items() if k.startswith("ember/")})
    # Petal at Ember's targets (audit 2026-12-06 TH-10): open, aim, the
    # notification and the ambiance.
    petal = os.path.join(ROOT, "petal", "sounds")
    write_wav(os.path.join(petal, "paper-rustle.wav"), paper_rustle(), -28)
    write_wav(os.path.join(petal, "muted-pluck.wav"), muted_pluck(), -30)
    write_wav(os.path.join(petal, "two-plucks.wav"), two_plucks(), -20)
    write_wav(os.path.join(petal, "breeze-through-leaves.wav"), breeze(), -42, integrated=True, loop=True)
    write_png(os.path.join(ROOT, "petal", "textures", "paper-grain.png"), 128, 128, paper_grain())


if __name__ == "__main__":
    main()
