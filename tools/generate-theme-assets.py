#!/usr/bin/env python3
# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Generates the shipped themes' PLACEHOLDER sounds and textures, so every
# asset in themes/ is the project's own work, reproducible from this script
# (standard library only, fixed seeds). The artbook describes each sound in
# words (pp. 28 and 30); the default theme's actual sounds and their volumes
# are an open point (case study p. 63). Replace these when the sounds are
# designed.
#
#   python3 tools/generate-theme-assets.py   (from the project root)

import math
import os
import random
import struct
import wave
import zlib

RATE = 44100
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "themes")


def write_wav(path, samples):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    peak = max(1e-9, max(abs(s) for s in samples))
    scale = 0.89 / peak  # normalize to about -1 dBFS; the theme sets the level
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1, min(1, s * scale)) * 32767)) for s in samples))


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


def loop_crossfade(samples, fade):
    """Makes a loop seamless: the tail fades into the head."""
    n = len(samples) - fade
    out = samples[:n]
    for i in range(fade):
        k = i / fade
        out[i] = samples[n + i] * (1 - k) + samples[i] * k
    return out


# ---- Ember: "glass ticks as the aim crosses each slice, a soft chime on
# select; ambiance: a low, warm room tone" (artbook p. 28) ----

def glass_tick():
    n = int(RATE * 0.045)
    partials = [(3150, 1.0), (5230, 0.55), (7900, 0.25)]
    return [sum(a * math.sin(2 * math.pi * f * i / RATE) for f, a in partials) * env(i / RATE, 0.0006, 0.009) for i in range(n)]


def soft_chime():
    n = int(RATE * 0.9)
    partials = [(880, 1.0, 0.35), (1322.5, 0.5, 0.25), (2640, 0.22, 0.12), (3961, 0.1, 0.08)]
    return [sum(a * math.sin(2 * math.pi * f * i / RATE) * env(i / RATE, 0.006, d) for f, a, d in partials) for i in range(n)]


def warm_room_tone():
    rnd = random.Random(1017)
    n = int(RATE * 4.5)
    brown, y = [], 0.0
    for _ in range(n):
        y = 0.995 * y + rnd.uniform(-1, 1) * 0.06
        brown.append(y)
    bed = lowpass(brown, 380)
    hum = [0.18 * math.sin(2 * math.pi * 55 * i / RATE) + 0.08 * math.sin(2 * math.pi * 110 * i / RATE) for i in range(n)]
    return loop_crossfade([b + h for b, h in zip(bed, hum)], int(RATE * 0.5))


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


# ---- Petal's surface texture: a matte paper grain, tileable ----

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


def paper_grain(size=128):
    rnd = random.Random(5501)
    # Value noise at two scales, wrapped so the tile repeats without seams.
    def lattice(cells):
        return [[rnd.random() for _ in range(cells)] for _ in range(cells)]

    coarse, fine = lattice(16), lattice(64)

    def sample(grid, x, y):
        cells = len(grid)
        gx, gy = x * cells / size, y * cells / size
        x0, y0 = int(gx) % cells, int(gy) % cells
        x1, y1 = (x0 + 1) % cells, (y0 + 1) % cells
        fx, fy = gx - int(gx), gy - int(gy)
        top = grid[y0][x0] * (1 - fx) + grid[y0][x1] * fx
        bottom = grid[y1][x0] * (1 - fx) + grid[y1][x1] * fx
        return top * (1 - fy) + bottom * fy

    rows = []
    for y in range(size):
        row = []
        for x in range(size):
            v = 0.55 * sample(coarse, x, y) + 0.45 * sample(fine, x, y)
            speck = 1.0 if rnd.random() < 0.004 else 0.0
            # Dark fibres on transparent: the theme's grain sets the strength.
            alpha = int(255 * min(1.0, max(0.0, (v - 0.35) * 0.9 + speck * 0.6)))
            row += [70, 58, 44, alpha]
        rows.append(row)
    return rows


def main():
    write_wav(os.path.join(ROOT, "ember", "sounds", "glass-tick.wav"), glass_tick())
    write_wav(os.path.join(ROOT, "ember", "sounds", "soft-chime.wav"), soft_chime())
    write_wav(os.path.join(ROOT, "ember", "sounds", "warm-room-tone.wav"), warm_room_tone())
    write_wav(os.path.join(ROOT, "petal", "sounds", "paper-rustle.wav"), paper_rustle())
    write_wav(os.path.join(ROOT, "petal", "sounds", "muted-pluck.wav"), muted_pluck())
    write_wav(os.path.join(ROOT, "petal", "sounds", "breeze-through-leaves.wav"), breeze())
    write_png(os.path.join(ROOT, "petal", "textures", "paper-grain.png"), 128, 128, paper_grain())


if __name__ == "__main__":
    main()
