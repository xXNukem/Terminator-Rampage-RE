# Windows frame times after beta 2

The fixed action benchmark advances the simulation by 1/60 second per rendered frame. It leaves presentation uncapped and measures elapsed wall time. This keeps the camera path, gunfire, moving doors and floor loads aligned across renderers. Use the regular `--benchmark-action` for real-time simulation.

```powershell
$env:SDL_GPU_DRIVER = 'direct3d12'
build/TerminatorRampageRE.exe --data-dir ../RAMPAGE --renderer gpu --fullscreen --width 3440 --height 1440 --aspect auto --fov 120 --benchmark-action-fixed --frames 1800
```

Repeat with `vulkan`. Verify the renderer, output size and world texture in the log. The runs below used Windows x64, Ryzen 9 3900X, RTX 4080, 12 render workers and VSync off. Each run included 15 warm-up frames followed by 1,800 measured frames, 1,638 simulation ticks, 458 moving-door frames and three floor loads.

## Results

The baseline used the beta 2 serial preparation path with the same fixed-step harness. The table includes floor loads. The 1% low is 1,000 divided by the mean duration in milliseconds of the 18 slowest frames. The last column counts frames taking longer than 1/60 second through presentation.

| Backend | Preparation | FPS | 1% low | p95 ms | p99 ms | Peak ms | Over 16.67 ms |
|---|---|---:|---:|---:|---:|---:|---:|
| D3D12 | Before | 64.9 | 21.1 | 23.6 | 35.4 | 90.5 | 509 |
| D3D12 | After | 147.1 | 36.8 | 11.7 | 14.6 | 81.5 | 8 |
| Vulkan | Before | 70.6 | 22.8 | 20.9 | 34.7 | 86.9 | 296 |
| Vulkan | After | 174.7 | 42.9 | 9.1 | 11.2 | 82.6 | 4 |

Temporary per-frame timing identified the three longest frames in each run as floor changes at frames 595, 1188 and 1781. Excluding just those frames, D3D12 exceeded 16.67 ms on 506 frames before and 5 after. Vulkan exceeded it on 293 before and 1 after. Floor changes still synchronously bind new level resources. These are measurements from one machine and route.

## Changes and checks

In a separate D3D12 profile, preparing walls on the calling thread took about 6 ms on average and 23.6 ms at p99. Projecting regional plane intervals averaged another 4 ms. Rampage now lends its existing render workers to the private Vortex build for these two CPU stages. GPU calls stay on the render thread. Discrete DOS projection retains its existing path.

Masked walls could require over 10 MB of sprite submission data in a single frame. Columns now omit the extra row table when the cutout is behind every sprite that passes opaque depth testing. Wall impacts retain full coverage. Rampage also reuses the least recently used compatible sprite slot, protecting every slot already referenced by the frame.

In separate D3D12 runs, all 49 sampled frame checksums matched the serial baseline, starting at frame 1 and sampling every 37 frames. Readback was excluded from performance measurements. No pixel dumps were retained.
