- Spread wall and floor preparation across existing render workers during GPU rendering. The original DOS projection is unchanged.
- Reduce sprite transfers when opaque walls already hide objects and reuse the least recently used compatible sprite slots.
- Add `--benchmark-action-fixed` to repeat the same movement, combat and door sequence across renderers.

On a Ryzen 9 3900X and RTX 4080 at 3440×1440 with FOV 120, the 99th percentile frame time fell from 35.4 to 14.6 ms on Direct3D 12 and from 34.7 to 11.2 ms on Vulkan. Floor changes still cause brief spikes. See the [benchmark results](https://github.com/xXNukem/Terminator-Rampage-RE/blob/v0.1.0-beta.3/docs/frame-times.md) for the test conditions.

Requires a complete original DOS installation including GLOBAL.BSA, GAME.MIF, RAMPAGE.EXE and all 27 FLC movies. No original data is bundled. Existing saves and settings remain compatible.

Extract the complete ZIP. Keep SDL3.dll next to the executable on Windows. The universal macOS app includes arm64 and x86_64. It is ad hoc signed and not notarized. The Windows executable is unsigned. Verify the downloads with SHA256SUMS.txt.
