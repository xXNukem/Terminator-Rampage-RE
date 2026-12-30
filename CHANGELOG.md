# Changelog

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
