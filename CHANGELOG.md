# Changelog

## 0.1.0-beta.3 — Smoother high-resolution rendering

- Spread wall and floor preparation across existing render workers during GPU rendering. The original DOS projection is unchanged.
- Reduce sprite transfers when opaque walls already hide objects and reuse the least recently used compatible sprite slots.
- Add `--benchmark-action-fixed` to repeat the same movement, combat and door sequence across renderers.

On a Ryzen 9 3900X and RTX 4080 at 3440×1440 with FOV 120, the 99th percentile frame time fell from 35.4 to 14.6 ms on Direct3D 12 and from 34.7 to 11.2 ms on Vulkan. Floor changes still cause brief spikes. See the [benchmark results](https://github.com/xXNukem/Terminator-Rampage-RE/blob/v0.1.0-beta.3/docs/frame-times.md) for the test conditions.

## 0.1.0-beta.2 — Windows performance and quality

- Only DOS mode clears the bottom scanline. Modern widescreen views now extend to the bottom of the window.
- Allow enemies to slide along walls and sidestep blocked routes. Fully absorbed shots no longer cancel movement in modern mode.
- Align modern targeting with the camera, check current visibility and prevent impact sparks from blocking follow-up rounds. The scanner uses the simulation target. Weapon damage ranges and armor values remain unchanged. Use --original for DOS behavior.
- Reuse sprite atlas slots across animation and lighting changes. Allow up to twelve CPU render workers. Use one pacing mechanism at a time, with VSync taking priority.
- Move the FOV control to Graphics. Choose 60–120° in 5° steps, with 90° as the original 4:3 reference. Auto and the new 32:9 preset retain vertical framing.
- Detect original files beside the Windows executable or macOS app and check the remembered installation. The folder picker explains missing files and supports retry and cancellation.
- Add native Windows, macOS and SDL window icons.
- Add 1% lows, peak frame times, atlas diagnostics and an action benchmark. High-resolution software rendering and floor loads can still cause frame-time spikes.

Requires a complete original DOS installation including GLOBAL.BSA, GAME.MIF, RAMPAGE.EXE and all 27 FLC movies. No original data is bundled. Existing saves and settings remain compatible.

## 0.1.0-beta.1

First public beta with the 32-floor campaign, cinematics gallery and configurable controls.
