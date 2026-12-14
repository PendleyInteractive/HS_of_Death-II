"""Original sound set for HS of Death II. Nothing from the first game is reused.

Run with Blender's Python (it ships numpy):
  D:\\5.3\\python\\bin\\python.exe -I Tools/audio/make_sounds.py [out_dir]

Effects are synthesized: modal resonators for wood, glass and bells, shaped noise for breath,
static and scrapes, stick-slip pulse trains for creaks. Whispers start as offline Windows speech
(speak_lines.ps1) and lose their pitch by phase randomization, which leaves only breath.
Writes 48 kHz mono 16-bit WAVs named h2_<cue>[_<variant>].wav and h2_w_<mood>_<n>.wav,
plus levels.csv (duration, peak and RMS) as the objective check, since nobody listened in the session.
"""
import csv
import json
import os
import sys
import wave

import numpy as np

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "Unreal", "Saved", "Sounds2")
VOICE = os.path.join(OUT, "voice")
SR = 48000
rng = np.random.default_rng(1406)
levels = []


def t(seconds):
    return np.arange(int(seconds * SR)) / SR


def silence(seconds):
    return np.zeros(int(seconds * SR))


def band(x, lo, hi, soft=0.15):
    """Zero-phase band-pass by shaping the spectrum with soft edges."""
    spec = np.fft.rfft(x)
    np.seterr(over="ignore")
    f = np.fft.rfftfreq(len(x), 1 / SR)
    gain = np.ones_like(f)
    if lo > 0:
        gain *= 1 / (1 + np.exp(-(f - lo) / max(lo * soft, 1)))
    if hi < SR / 2:
        gain *= 1 / (1 + np.exp((f - hi) / max(hi * soft, 1)))
    return np.fft.irfft(spec * gain, len(x))


def noise(seconds):
    return rng.standard_normal(int(seconds * SR))


def env(seconds, attack, decay):
    tt = t(seconds)
    a = np.clip(tt / max(attack, 1e-4), 0, 1)
    return a * np.exp(-np.maximum(tt - attack, 0) / decay)


def modes(seconds, partials):
    """Sum of decaying sines: (frequency, amplitude, decay seconds)."""
    tt = t(seconds)
    out = np.zeros_like(tt)
    for f, a, d in partials:
        out += a * np.sin(2 * np.pi * f * tt + rng.uniform(0, 6.28)) * np.exp(-tt / d)
    return out


def place(dest, src, at):
    i = int(at * SR)
    n = min(len(src), len(dest) - i)
    if n > 0:
        dest[i:i + n] += src[:n]
    return dest


def reverb(x, seconds=0.8, wet=0.25, lo=150, hi=5000):
    ir = band(noise(seconds), lo, hi) * np.exp(-t(seconds) / (seconds / 5))
    ir /= np.sqrt(np.sum(ir ** 2)) + 1e-9
    n = len(x) + len(ir)
    y = np.fft.irfft(np.fft.rfft(x, n) * np.fft.rfft(ir, n), n)
    return np.concatenate([x, np.zeros(len(ir))]) * (1 - wet) + y * wet


def write(name, x, peak_db=-3.0, fade=0.01):
    x = np.asarray(x, dtype=np.float64)
    nf = int(fade * SR)
    if nf and len(x) > 2 * nf:
        x[-nf:] *= np.linspace(1, 0, nf)
    peak = np.max(np.abs(x)) + 1e-12
    x = x / peak * (10 ** (peak_db / 20))
    pcm = np.int16(np.clip(x, -1, 1) * 32767)
    path = os.path.join(OUT, name + ".wav")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(pcm.tobytes())
    rms = 20 * np.log10(np.sqrt(np.mean((pcm / 32767.0) ** 2)) + 1e-12)
    levels.append((name, round(len(x) / SR, 3), round(20 * np.log10(np.max(np.abs(pcm)) / 32767), 2), round(rms, 2)))


# ------------------------------------------------------------------ pieces
def knock(pitch=1.0):
    body = modes(0.25, [(170 * pitch, 1.0, 0.07), (395 * pitch, 0.6, 0.04), (760 * pitch, 0.35, 0.025), (1310 * pitch, 0.2, 0.015)])
    click = band(noise(0.01), 1200, 5000) * env(0.01, 0.0005, 0.003) * 0.6
    return place(body, click, 0)


def step(weight=1.0, creak=False):
    thump = modes(0.3, [(62, 1.0, 0.06), (131, 0.5, 0.04)]) * weight
    scuff = band(noise(0.12), 80, 900) * env(0.12, 0.004, 0.03) * 0.5
    out = place(thump, scuff, 0)
    if creak:
        out = place(np.concatenate([out, silence(0.5)]), creak_tone(0.35, 260, 420) * 0.25, 0.05)
    return out


def creak_tone(seconds, f0, f1, res=(420, 950, 1700)):
    """Stick-slip: a pulse train whose rate wanders from f0 to f1, rung through wood resonances."""
    n = int(seconds * SR)
    rate = np.linspace(f0, f1, n) * (1 + 0.25 * np.sin(np.cumsum(rng.uniform(0, 0.004, n))) + 0.12 * rng.standard_normal(n).cumsum() / np.sqrt(n))
    phase = np.cumsum(np.abs(rate) / SR)
    pulses = np.diff(np.floor(phase), prepend=0) * (0.6 + 0.4 * rng.random(n))
    out = np.zeros(n)
    for f in res:
        out += band(pulses, f * 0.85, f * 1.15)
    return out * np.hanning(n) ** 0.3


def heartbeat(gap):
    lub = modes(0.18, [(52, 1.0, 0.05), (90, 0.3, 0.03)])
    dub = modes(0.15, [(46, 0.7, 0.04), (80, 0.2, 0.03)])
    return band(place(place(silence(gap), lub, 0), dub, 0.19), 20, 220)


def bell(f, seconds, ratios=(0.5, 1, 1.19, 1.56, 2.0, 2.66, 3.0)):
    return modes(seconds, [(f * r, 1 / (1 + i * 0.6), seconds / (1.2 + i * 0.7)) for i, r in enumerate(ratios)])


# ------------------------------------------------------------------ effects
def effects():
    for v, (gap, pitch) in enumerate([(0.31, 1.0), (0.42, 0.9)]):
        x = silence(1.6)
        for k in range(3):
            place(x, knock(pitch * rng.uniform(0.97, 1.03)) * (1 - 0.15 * k), 0.05 + k * gap * rng.uniform(0.9, 1.1))
        write("h2_knock_three_%d" % v, reverb(x, 0.6, 0.3))
    for v in range(3):
        x = silence(3.4)
        for k in range(4):
            place(x, step(rng.uniform(0.8, 1.0), creak=(k == v + 1)), 0.1 + k * 0.78 + rng.uniform(-0.04, 0.04))
        write("h2_footsteps_slow_%d" % v, reverb(x, 0.7, 0.22))
    walk = silence(1.0)
    place(walk, step(0.55), 0.02)
    place(walk, step(0.5), 0.52)
    write("h2_footsteps_normal_0", walk, peak_db=-8, fade=0)
    for v, (f0, f1, dur) in enumerate([(35, 95, 1.4), (70, 40, 1.1)]):
        write("h2_door_open_creaky_%d" % v, reverb(creak_tone(dur, f0, f1), 0.7, 0.25))
    for v in range(2):
        latch = modes(0.08, [(2300, 0.5, 0.01), (3900, 0.3, 0.006)])
        body = modes(0.9, [(88, 1.0, 0.12), (187, 0.7, 0.08), (334, 0.4, 0.05), (610, 0.2, 0.03)])
        rattle = band(noise(0.25), 600, 3000) * env(0.25, 0.002, 0.05) * 0.25
        x = place(place(body, latch, 0), rattle, 0.01)
        write("h2_door_close_%d" % v, reverb(x * (1 + 0.1 * v), 1.0, 0.3))
    write("h2_heartbeat_slow_0", heartbeat(1.0))
    write("h2_heartbeat_fast_0", heartbeat(0.5))
    for v in range(2):
        hiss = band(noise(1.4), 300, 6500) * (0.6 + 0.4 * np.abs(np.sin(2 * np.pi * rng.uniform(3, 7) * t(1.4))))
        pops = np.zeros_like(hiss)
        for at in rng.uniform(0, 1.35, 40):
            place(pops, band(noise(0.004), 1500, 9000) * rng.uniform(1, 3), at)
        hum = 0.15 * np.sin(2 * np.pi * 50 * t(1.4)) + 0.05 * np.sin(2 * np.pi * 150 * t(1.4))
        write("h2_static_burst_%d" % v, (hiss + pops + hum) * env(1.4, 0.01, 0.9))
    for v in range(2):
        x = band(noise(1.2), 2000, 12000) * env(1.2, 0.001, 0.02)
        for at in np.sort(rng.exponential(0.18, 45)):
            if at < 1.0:
                f = rng.uniform(2200, 9500)
                place(x, modes(0.15, [(f, 1, 0.03), (f * 1.73, 0.4, 0.02)]) * rng.uniform(0.2, 0.8) * np.exp(-at * 2), at)
        write("h2_glass_break_01_%d" % v, reverb(x, 0.6, 0.25, 800, 9000))
    for v in range(2):
        x = modes(1.0, [(44, 1.0, 0.18), (96, 0.6, 0.12), (163, 0.35, 0.07)]) + band(noise(1.0), 40, 600) * env(1.0, 0.002, 0.05) * 0.5
        write("h2_thud_01_%d" % v, reverb(x, 1.0, 0.3))
    for v in range(2):
        dur = 0.9
        scrape = band(noise(dur), 300, 2600) * (0.5 + 0.5 * np.abs(np.sin(2 * np.pi * 9 * t(dur))))
        squeak = np.sin(2 * np.pi * np.cumsum(np.linspace(700 + 80 * v, 940, int(dur * SR))) / SR) * 0.25
        write("h2_chair_squeaky_%d" % v, reverb((scrape + squeak) * env(dur, 0.05, 0.5), 0.5, 0.2))
    for v, pitch in enumerate((1.0, 0.85)):
        x = silence(3.6)
        for k, (at, dur, lo, hi, amp) in enumerate([(0.1, 0.9, 500, 2600, 0.8), (1.1, 1.1, 300, 1800, 1.0), (2.3, 0.8, 500, 2500, 0.7)]):
            shape = np.sin(np.pi * np.linspace(0, 1, int(dur * SR))) ** 1.5
            place(x, band(noise(dur), lo * pitch, hi * pitch) * shape * amp, at)
        write("h2_breathing_%d" % v, reverb(x, 0.4, 0.15))
    write("h2_click_0", modes(0.05, [(2200, 1, 0.008), (5100, 0.5, 0.004)]) + band(noise(0.05), 3000, 9000) * env(0.05, 0.0005, 0.002) * 0.3)
    ring = silence(2.0)
    for burst in (0.0, 0.6):
        for k in range(int(0.4 * 20)):
            place(ring, bell(980, 0.25, (1, 1.17, 2.3)) * 0.6, burst + k / 20)
    write("h2_cellphone_ring_0", reverb(ring, 0.5, 0.25))
    for v, (root, name) in enumerate([(55, "h2_stinger_braam_0"), (49, "h2_stinger_slam_0")]):
        dur = 2.6
        tt = t(dur)
        cluster = sum(np.sign(np.sin(2 * np.pi * f * tt)) * a for f, a in [(root, 1), (root * 1.06, 0.8), (root * 1.414, 0.6), (root * 2.02, 0.4)])
        swell = band(cluster, 30, 900) * env(dur, 0.06 if v == 0 else 0.005, 0.9)
        hit = band(noise(dur), 40, 3000) * env(dur, 0.002, 0.08) * (0.6 if v else 0.3)
        write(name, reverb(swell + hit, 1.4, 0.35))
    tick = modes(0.5, [(3100, 1, 0.01)])
    place(tick, modes(0.4, [(2150, 0.8, 0.012)]), 0.5)
    write("h2_clock_tick_tock_01_0", np.concatenate([tick, silence(0.1)]))
    write("h2_clock_chime_0", reverb(bell(440, 4.0), 1.5, 0.3))


# ------------------------------------------------------------------ whispers
def read_wav(path):
    with wave.open(path, "rb") as w:
        sr = w.getframerate()
        x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).astype(np.float64) / 32768
    n = int(len(x) * SR / sr)
    return np.interp(np.linspace(0, len(x) - 1, n), np.arange(len(x)), x)


def whisperize(x, close):
    """Keep the speech's spectral envelope, discard its pitch: random phase per STFT frame."""
    n, hop = 2048, 512
    win = np.hanning(n)
    x = np.concatenate([np.zeros(n), x, np.zeros(n)])
    frames = 1 + (len(x) - n) // hop
    out = np.zeros(len(x))
    norm = np.zeros(len(x))
    for i in range(frames):
        seg = x[i * hop:i * hop + n] * win
        mag = np.abs(np.fft.rfft(seg))
        ph = np.exp(1j * rng.uniform(0, 2 * np.pi, len(mag)))
        out[i * hop:i * hop + n] += np.fft.irfft(mag * ph, n) * win
        norm[i * hop:i * hop + n] += win ** 2
    y = out / np.maximum(norm, 1e-6)
    y = band(y, 350, 7500)  # breathy: no chest, a little air on top
    y = y + band(y, 2500, 9000) * 0.6
    trim = np.nonzero(np.abs(y) > 0.02 * np.max(np.abs(y)))[0]
    y = y[max(trim[0] - 2400, 0):trim[-1] + 4800]
    return reverb(y, 0.35, 0.08) if close else reverb(y, 1.2, 0.4, 200, 6000)


def whispers():
    lines = json.load(open(os.path.join(os.path.dirname(__file__), "whisper_lines.json"), encoding="utf-8"))
    for mood, texts in lines.items():
        if mood.startswith("_"):
            continue
        for i in range(len(texts)):
            src = os.path.join(VOICE, "w_%s_%d.wav" % (mood, i))
            if not os.path.isfile(src):
                raise FileNotFoundError(src + " (run speak_lines.ps1 first)")
            write("h2_w_%s_%d" % (mood, i), whisperize(read_wav(src), close=mood in ("ambient", "hidden", "spot")), peak_db=-4)
    # The generic cue names still used by the prototype shop route.
    write("h2_whisper_behind_0", whisperize(read_wav(os.path.join(VOICE, "w_ambient_0.wav")), True), peak_db=-4)
    write("h2_whisper_found_0", whisperize(read_wav(os.path.join(VOICE, "w_spot_2.wav")), True), peak_db=-4)


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    effects()
    whispers()
    with open(os.path.join(OUT, "levels.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["name", "seconds", "peak_dbfs", "rms_dbfs"])
        w.writerows(levels)
    print("HSII sounds: %d files in %s" % (len(levels), OUT))
