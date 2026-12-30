# TR-FIX-001 · Native Windows measurements

Release candidate 6225e3c, compared with b87c0b9 plus timing counters. Windows x64, MSVC 19.52 Release, Ryzen 9 3900X (12 cores, 24 logical processors), RTX 4080, SDL 3.4.22 and 3440×1440 desktop at approximately 100 Hz. [Full measurements](testing/windows-beta2.csv).

## Findings

In a separate 600-frame D3D12 turn at native resolution, temporary CPU timers around Vortex regional row generation and the remaining scene submission showed 53 sprite atlas replacements. Submission averaged 13.99 ms on those frames and 5.04 ms on the remaining 547. Regional row generation averaged 3.82 and 3.45 ms respectively. The old adapter appended each new frame and light combination. A layout change led to a merged bank copy, sprite pass initialization and full atlas upload. The material atlas remained stable during the measured single-floor beta 2 runs.

Rampage now populates the initial catalog from both sides of the player. Scene::View::spriteSlot reuses equal-sized images that have no references in the current frame. Vortex Bank::editImage publishes the revision and the GPU backend updates the affected rectangle. A new size or greater simultaneous demand can still grow the atlas. During the 360-frame native turn, both GPU runs reported two sprite generations including warm-up. CPU uses the same bank and up to 12 workers instead of eight on this host. No internal resolution, coverage or sample quality changes.

The turn test uses 15 warm-up frames then 360 timed frames, FOV 120, Auto, windowed, uncapped, with visible presentation. Switch SDL_GPU_DRIVER between direct3d12 and vulkan and use --renderer gpu or cpu. Use these arguments.

```
--benchmark --windowed --width 3440 --height 1440 --aspect auto --renderer gpu --fov 120 --frames 360
```

The 1% low is 1000 divided by the mean duration in milliseconds of the slowest ceil(N/100) frames. Percentiles use floor((N-1)p). These are short wall-clock samples with live simulation, so angular coverage differs with throughput. CPU at 1080p had a worse maximum and 1% low despite improved p99. CPU at native resolution remains below 60 FPS.

In a 1080p FOV 90 pacing check with --benchmark-limited --fps 60, actual VSync disabled the manual delay. D3D12, Vulkan and CPU averaged 99.5, 100.0 and 94.8 FPS. With --no-vsync, SDL_DelayPrecise capped the same runs at 59.9, 60.0 and 60.0. Presentation uses SDL_RenderPresent. Synchronous readback is confined to offscreen diagnostics, captures and tests. The build generated 24 DXIL and 24 SPIR-V files. The timing data covers host-side work and driver waits, without independent GPU timestamps, allocation tracing, shader compiler traces or monitor scan-out measurements.

--benchmark-action drives forward and reverse movement, door use, turns and firing. It explicitly loads another floor after 540 ticks or an interruption. This stress test includes binding, lighting, texture and music changes. It is separate from campaign progression tests. At 3440×1440, 4000 frames per GPU included five floor loads each. The 1500-frame CPU run included three floor loads. Peak times were 168.2 ms for D3D12, 179.4 ms for Vulkan and 75.3 ms for CPU. Significant spikes remain in these runs.

All 28 Windows CTest cases passed, including three campaigns, saves, replay, visual and sampling checks, audio, films, gallery, controls and startup.

## Ownership and checks

Self-review under ARCH-013. No AGENTS.md was available. Remote Vortex main b700d5f6057e9f6d44f306c624266913fc1e2141 was already pinned. The older sibling ff82b85 was left untouched. CMake linked the verified archive with the existing packaging/vortex.patch and CPU, GPU, FM and SDL3 enabled. All 277 source entries matched the Windows manifest d4ae53eeeae6b6a986382ad3e1c156fe853724284cb053c23080f019875afbc3. Normalizing CRLF in 24 files yields the previous b7c9f59476efb45435276b96a2dae692c9b0abeed09412ca39eecc5c86de6ef3 fingerprint.

- COMPLIANT for the reviewed rendering changes. Rampage chooses frames, palette rows and worker count. Vortex projects with standardProjection, renders through RenderWorkers or SceneMaterials, uploads and owns device resources. The GPU fallback uses the same view. Scene storage is reset on rebinding and destroyed before Display. The horizontal 4:3 reference expands with width. HUD, weapon, menus and films retain the separate logical panel. The exact DOS focal length remains 160 at 320×200 and 90°. Native smoke tests covered 4:3, 16:9, 21:9 and 32:9 on all three backends.
- COMPLIANT for startup and pacing. Rampage selects paths, validates DOS assets and chooses the frame budget. SDL supplies the executable base, folder dialog, timer, window icon and presentation. Native selection and cancellation exited successfully. A Unicode path with spaces passed inspection. Tests cover saved paths, incomplete folders and retry. Startup reads the first frame of each movie. Full decoding is tested separately.
- INSUFFICIENT EVIDENCE for interactive macOS gameplay in this Windows session. The package workflow covers build, data-free tests, both architectures, dependency inspection, icon metadata, signing and launch with --help. No original data is sent to CI.
