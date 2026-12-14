"""Summarize a Profile_Shop.ps1 series: frame times from Insights (Frames.csv) and board samples (samples.csv).

Run with the engine's Python:  python.exe -I Tools/analyze_profile.py Evidence/House14Q
(prefix of the series folders; the resolution suffixes 1080, 1440 and 2160 are added).

Frame time is the start-to-start interval of the game-thread frame timer after the first 15 s
(boot, menu). VRAM is board-wide; the first sample, before the game allocates, is reported as the
baseline so other GPU processes can be subtracted or spotted.
"""
import collections
import csv
import os
import sys


def series(prefix):
    for height in (1080, 1440, 2160):
        folder = "%s%d" % (prefix, height)
        if not os.path.isdir(folder):
            continue
        rows = [r for r in csv.DictReader(open(os.path.join(folder, "Frames.csv"))) if r["Depth"] == "0" and r["EndTime"] != "inf"]
        timer = collections.Counter(r["TimerId"] for r in rows).most_common(1)[0][0]
        starts = sorted(float(r["StartTime"]) for r in rows if r["TimerId"] == timer)
        frames = [(b - a) * 1000 for a, b in zip(starts, starts[1:]) if a > 15]
        ordered = sorted(frames)
        pct = lambda q: ordered[int(q * (len(ordered) - 1))]
        span = starts[-1] - 15
        samples = list(csv.DictReader(open(os.path.join(folder, "samples.csv"))))
        vram = [int(s["TotalVRAMMiB"]) for s in samples]
        gpu = [float(s["GpuPct"]) for s in samples[3:]]
        cpu = [float(s["ProcessCpuPct"]) for s in samples[3:]]
        ram = max(float(s["WorkingMiB"]) for s in samples)
        print("|%dp|%.0f|%.2f / %.2f / %.2f / %.0f|%d|%d|%.1f|%.0f|%d / %d|%.0f|" % (
            height, len(frames) / span, pct(.5), pct(.95), pct(.99), ordered[-1],
            sum(f > 50 for f in frames), sum(f > 100 for f in frames),
            sum(cpu) / len(cpu), sum(gpu) / len(gpu), vram[0], max(vram), ram))


if __name__ == "__main__":
    print("| Output | Avg FPS | Median / p95 / p99 / max ms | >50 ms | >100 ms | CPU % | GPU % | VRAM baseline / peak MiB | Peak RAM MiB |")
    print("|---|---:|---|---:|---:|---:|---:|---|---:|")
    series(sys.argv[1])
