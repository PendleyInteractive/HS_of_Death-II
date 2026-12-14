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
