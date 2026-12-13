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
