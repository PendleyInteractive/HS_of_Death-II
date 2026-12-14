# Performance | 2026-12-13

Windows Development, UE 5.9, RTX 5070 Ti 16 GB, Ryzen 7 9800X3D, 32 GB RAM. One successful automated shop run per row, D3D12 SM6 offscreen, VSync and audio disabled. The editor was open.

| Output / internal scale | FPS | Mean / p95 / p99 / max ms | >50 ms | CPU % | GPU % | Peak RAM / VRAM MiB | Map load s | Engine init s |
|---|---:|---|---:|---:|---:|---|---:|---:|
|1080p 100%|212.4|4.71 / 5.32 / 5.96 / 79.03|1|64.2|93.5|2087.7 / 14749|1.474|30.23|
|1440p 100%|79.5|12.58 / 14.64 / 15.8 / 176.46|2|7.5|96|1461.7 / 15611|0.024|1.35|
|2160p 100%|19.4|51.67 / 59.56 / 65.14 / 93.57|447|2.6|94.7|3279.7 / 15779|0.030|1.50|
|2160p 67%|66.3|15.08 / 20.5 / 23.07 / 136.48|2|6.8|94|2570.7 / 15364|0.035|1.52|

1080p and 1440p met average goals. Native 4K missed. At 67% internal scale the average cleared 60 but p95 exceeded 16.67 ms. Initial 1080p launch logged 100 PSO creation hitches. Earlier 1440p shadow queue overflow did not recur after instancing and reducing detail shadows. Background load varied. Repeat cold and warm runs with the editor closed before attributing differences to any single change.

Profile_Shop.ps1, Export_Trace.ps1 and Measure_Shop.ps1 produced Evidence/Optimized-summary.csv and Scaled-summary.csv. Unreal Insights game-thread tick intervals approximate throughput over the final automation duration ending at the last tick. Display presentation was not measured. CPU is game process utilization normalized across 16 logical processors. RAM is game working set. GPU and VRAM are board-wide nvidia-smi samples roughly once per second including other applications. Short runs cannot establish leak or streaming behavior. Repeat with production characters and continuous traversal.

## CornerShopV2 with the flat, street, library and scares (Series V4_, 2026-12-13, editor closed)

One automated route per row (the full prelude plus both shop branches, about 70 s). Frame times are from Evidence/V4_<h>/Frames.csv, exported from Insights. Board-wide samples are from samples.csv.

| Output | Median / p95 / p99 ms | CPU avg / max % | GPU avg / max % | Peak VRAM / RAM MiB |
|---|---|---|---|---|
|1080p 100%|4.09 / 4.97 / 5.43|18.4 / 35.2|94 / 99|4281 / 1364|
|1440p 100%|5.92 / 7.40 / 7.95|12.8 / 38.4|97 / 99|4775 / 1487|
|2160p 100%|11.05 / 14.78 / 15.61|7.2 / 41.2|97 / 100|6126 / 1460|

Native 4K now holds p99 under 16.67 ms. Two changes since the earlier table: the material fix (instanced props no longer fall back to the default material), and the editor was closed for these runs. Because of the editor, the two tables are not directly comparable. The scenes are still greybox. Expect much higher costs once realistic assets and characters arrive.

## SSD and House update | 2026-12-13

Earlier frame measurements describe the previous shop only. The C: engine and project copy passed verification. No post-migration frame-rate or load-time results are available yet. Disk performance counters during concurrent work cannot establish a game frame rate.

The new full-room packaged run logged a virtual shadow map non-Nanite marking queue overflow. Disabling decorative box shadows alone did not resolve it. No fresh FPS claim is supported by these tests.

## The House, packaged Development | 2026-12-14 (Claude Code)

HSII.House.Route only (`Profile_Shop.ps1 -Tests HSII.House.Route -TimeoutSeconds 420`). Offscreen D3D12 SM6, audio off, editor closed, RTX 5070 Ti 16 GB. Tables come from `Tools/analyze_profile.py <series prefix>`. Frame time is the start-to-start interval of the game-thread frame after the first 15 s. VRAM is board-wide; the baseline is the first sample, before the game allocates. The route teleports between stations every 0.12-2 s, which is far harsher on Lumen and shadow caches than walking. It is not continuous traversal.

Contended run (Evidence/House14P*, discarded). The VRAM baseline was already 11.2-11.5 GB before the game started, and it dropped by about 8.5 GB mid-run at 4K. Another GPU process held that memory, most likely the local Ollama models (Ollama showed no model loaded afterwards). These rows are kept only as evidence of the contention.

| Output | Avg FPS | Median / p95 / p99 / max ms | >50 ms | >100 ms | CPU % | GPU % | VRAM baseline / peak MiB | Peak RAM MiB |
|---|---:|---|---:|---:|---:|---:|---|---:|
|1080p|203|2.89 / 5.34 / 80.92 / 186|226|167|20.9|98|11469 / 15242|4423|
|1440p|136|2.80 / 7.55 / 189.96 / 277|388|302|14.2|98|11259 / 15310|4340|
|2160p|59|2.98 / 18.74 / 518.19 / 719|369|340|6.9|99|11191 / 15951|6812|

Idle GPU, uncapped (Evidence/House14Q*):

| Output | Avg FPS | Median / p95 / p99 / max ms | >50 ms | >100 ms | CPU % | GPU % | VRAM baseline / peak MiB | Peak RAM MiB |
|---|---:|---|---:|---:|---:|---:|---|---:|
|1080p|203|3.12 / 5.37 / 75.44 / 170|224|158|21.4|98|1452 / 5380|4179|
|1440p|133|3.29 / 7.88 / 176.78 / 260|387|273|15.9|98|1821 / 5948|3986|

The game itself uses about 4 GB of VRAM. The 4K row failed: HSII.House.Route reported "Torch on" and "Battery drains" failures. A stall longer than the test's 400 ms tap window turned the F tap into a hold, so the torch never switched on.

Cause of the stalls. In Insights, the long frames sit in Sync_RenderingThread, FScene_UpdateAllPrimitiveSceneInfos and GPU waits for occlusion queries (up to 0.38 s), not in game code or loading. Uncapped and without VSync, the CPU runs hundreds of frames ahead of a GPU at 98% and then blocks on the queue.

Check: the same 1080p route with `t.MaxFPS 120` (Evidence/House14Cap1080):

|1080p capped|65|15.44 / 16.03 / 16.39 / 18|0|0|8.0|34|1426 / 5020|1510|

No frame went over 50 ms. The worst frame was 18 ms and GPU load was 34%. The 120 cap delivered about 65 fps under -RenderOffscreen, so offscreen frame pacing differs from a real swap chain. Fix: packaged builds now default to VSync plus a 120 fps limit when no limit is saved (Shop.cpp BeginPlay). Profile uncapped capacity with `-Exec "t.MaxFPS 0"`.

Shipped default, 120 fps limit, native resolution (Evidence/House14F*):

| Output | Avg FPS | Median / p95 / p99 / max ms | >50 ms | >100 ms | CPU % | GPU % | VRAM baseline / peak MiB | Peak RAM MiB |
|---|---:|---|---:|---:|---:|---:|---|---:|
|1080p|120|8.33 / 8.69 / 8.89 / 12|0|0|13.7|58|1782 / 5161|1541|
|1440p|120|8.33 / 8.69 / 8.88 / 13|0|0|13.7|87|1788 / 5658|1636|
|2160p|69|8.34 / 49.93 / 154.53 / 219|333|218|8.4|99|1805 / 7569|2662|

1080p and 1440p hold the 120 fps limit with no frame over 13 ms. Native 4K stays GPU-bound. Packaged builds now render at 1440 lines above 1600 px of output (66.7% at 4K) and let TSR upscale, at game-setting priority. See the TSR row below for the measured result.

## 2026-12-14: lived-in house, upscalers

Before the second asset set (Evidence/House15*, idle GPU):

| Output | Avg FPS | Median / p95 / p99 / max ms | >50 ms | >100 ms | CPU % | GPU % | VRAM baseline / peak MiB | Peak RAM MiB |
|---|---:|---|---:|---:|---:|---:|---|---:|
|1080p|120|8.33 / 8.70 / 8.88 / 14|0|0|13.9|73|1830 / 5363|1540|
|2160p TSR 66.7%|94|10.27 / 12.03 / 26.43 / 117|57|14|10.2|99|1853 / 6391|2368|

Lived-in house with lamps and moonlight (Evidence/House17*). About 9 GB of VRAM was held by another process during these runs, so the 4K tails are pessimistic:

| Output | Avg FPS | Median / p95 / p99 / max ms | >50 ms | >100 ms | CPU % | GPU % | VRAM baseline / peak MiB | Peak RAM MiB |
|---|---:|---|---:|---:|---:|---:|---|---:|
|1080p (Auto: DLSS)|120|8.33 / 8.72 / 8.91 / 13|0|0|15.4|79|10929 / 14587|1639|
|2160p TSR|84|11.82 / 13.82 / 52.76 / 117|74|35|9.6|98|10952 / 15364|3245|
|2160p DLSS|79|12.07 / 14.10 / 85.79 / 177|91|49|9.4|99|10868 / 15333|3275|
|2160p FSR|86|11.50 / 13.32 / 38.62 / 128|66|21|9.5|99|10833 / 15245|3056|

1080p holds the 120 fps limit. The 4K average fell from 117 (House14) to about 85 as scanned props, lamps and shadowed moonlight were added; repeat on an idle GPU before tuning.
