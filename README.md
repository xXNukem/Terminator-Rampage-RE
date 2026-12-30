<div align="center">

<img src="docs/images/terminator-rampage-re.png" alt="The Terminator: Rampage RE" width="100%">

<a href="https://ko-fi.com/xxnukem"><img src="https://ko-fi.com/img/githubbutton_sm.svg" alt="Support xXNukem on Ko-fi" height="48"></a>

**[ko-fi.com/xxnukem](https://ko-fi.com/xxnukem)**

[![C++17](https://img.shields.io/badge/C%2B%2B-17-acc7e9?style=for-the-badge&labelColor=101a2b)](https://isocpp.org/)
[![SDL3](https://img.shields.io/badge/SDL-3-acc7e9?style=for-the-badge&labelColor=101a2b)](https://www.libsdl.org/)
[![Vortex Engine](https://img.shields.io/badge/Powered_by-Vortex_Engine-b8cee5?style=for-the-badge&labelColor=101a2b)](https://github.com/xXNukem/Vortex-Engine)
[![Public beta](https://img.shields.io/badge/Status-Public_Beta-dc3026?style=for-the-badge&labelColor=101a2b)](https://github.com/xXNukem/Terminator-Rampage-RE/releases)

**[Download the beta](https://github.com/xXNukem/Terminator-Rampage-RE/releases/tag/v0.1.0-beta.3)** · [Guía en español](docs/README-es.md) · [Report a bug](https://github.com/xXNukem/Terminator-Rampage-RE/issues)

</div>

---

## About The Terminator: Rampage RE

Fight your way through 32 floors of Cyberdyne, assemble the V-TEC and take on the Meta-Node. **The Terminator: Rampage RE** is an independent, unofficial native port of Bethesda Softworks' 1993 MS-DOS first-person shooter.

The port reads the levels, artwork, sounds, music and movies from your own DOS installation. It runs on macOS and Windows without a DOS emulator. You can play at the original 320 × 200 or use a widescreen display with mouse turning, configurable controls and GPU rendering.

## Download and play

**You need your own complete installation of the original DOS game.** Game files are not included.

| System | Public beta 0.1.0-beta.3 | Launch |
|---|---|---|
| macOS 13 or later, Apple Silicon and Intel | [Download universal ZIP](https://github.com/xXNukem/Terminator-Rampage-RE/releases/download/v0.1.0-beta.3/Terminator-Rampage-RE-0.1.0-beta.3-macOS-universal.zip) | Open `TerminatorRampageRE.app` |
| Windows x64 | [Download x64 ZIP](https://github.com/xXNukem/Terminator-Rampage-RE/releases/download/v0.1.0-beta.3/Terminator-Rampage-RE-0.1.0-beta.3-Windows-x64.zip) | Run `TerminatorRampageRE.exe` with `SDL3.dll` beside it |

1. Extract the entire ZIP. [SHA-256 checksums](https://github.com/xXNukem/Terminator-Rampage-RE/releases/download/v0.1.0-beta.3/SHA256SUMS.txt) are available for both downloads.
2. Keep `GLOBAL.BSA`, `GAME.MIF`, `RAMPAGE.EXE` and the original FLC movies together. Place them beside the EXE or beside the .app bundle. Otherwise the game checks your saved folder, then asks you to choose one. An explicit `--data-dir DIR` takes priority. To change it later, launch with `--browse`.
3. Start a new game, select a difficulty with the arrow keys and press Enter. Walk up to the first door and press **E**.

The macOS build uses an ad hoc signature and has not been notarized. The Windows build is unsigned. Your operating system may ask you to confirm the publisher.

## What's in this beta

- All 32 floors, three difficulty levels, eight save slots and the V-TEC assembly sequence.
- Original DOS menus and HUD, an integrated options screen and a gallery with all 27 original movies under **Extras → Cinematics**.
- Original music and sound effects, with FM synthesis through ymfm.
- CPU rendering, Metal on macOS and SDL GPU support for Direct3D 12 and Vulkan on Windows.
- Configurable aspect ratio, field of view, HUD size, frame limit and input bindings.

### Controls

| Action | Default |
|---|---|
| Move and strafe | W A S D |
| Turn | Mouse or left and right arrows |
| Run | Left Shift or left Ctrl |
| Open a door or use a lift | E or Space |
| Fire | Left mouse button or Enter |
| Select weapon | 1–8 or mouse wheel |
| Map | Tab |
| Pause, save or load | Esc |

**Graphics → FOV** adjusts the horizontal field of view at 4:3 in five-degree steps from 60 to 120. Choose 90 for the original angle. Auto expands the sides on wider screens while keeping the vertical view, weapon and HUD scale. VSync takes priority over the FPS limit. Disable VSync to use a software cap. [Changes](CHANGELOG.md)

Press **O** on the main menu to open **Options**. Under **Gameplay → Movement**, **Auto** gives you uniform speed in all directions during normal play. With `--original`, Auto restores the shorter DOS sidestep and additive diagonal movement. Select **DOS** or **Uniform** to keep your preference at any resolution. [Movement measurements](docs/fidelity/movement.md) · [Full controls in Spanish](docs/controls.md)

### Launch options

| Option | Effect |
|---|---|
| `--data-dir "path/to/RAMPAGE"` | Select the DOS installation directly |
| `--original` | Use the 320 × 200 view, 4:3 presentation and 90° field of view |
| `--renderer cpu` | Use the software renderer if GPU rendering causes problems |
| `--renderer gpu --aspect auto` | Request GPU rendering at the display aspect ratio |
| `--fps 0 --no-vsync` | Remove the application frame cap and disable VSync |
| `--skip-intro` | Go straight to the main menu |
| `--benchmark-action-fixed --frames 1800` | Repeat the [performance test](docs/frame-times.md) with a fixed simulation step |

## About Vortex Engine

[Vortex Engine](https://github.com/xXNukem/Vortex-Engine) provides software and GPU rendering, audio, input and presentation. Rampage implements its game rules, original file formats and DOS-specific sampling conventions. The build downloads [Vortex 2458902](https://github.com/xXNukem/Vortex-Engine/tree/245890276b11dd48d41ebc4d2e53c519c121b4e8) and applies the [renderer patch](packaging/vortex.patch) to the build copy. Parallel scene preparation, sprite caching and depth transfers now ship in Vortex. The local patch adds discrete sampling for historical rendering. See the [ownership and compatibility review](docs/integration/vortex.md).

## Build from source

Use Git, CMake 3.21 or newer, a C++17 compiler and SDL 3.4 or newer. The first build downloads Vortex and ymfm. Use a fresh build directory after updates to `packaging/vortex.patch` so CMake applies it to a clean engine copy. Run these commands from the repository root.

### macOS

```sh
brew install cmake sdl3
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel
open build/release/TerminatorRampageRE.app
```

For a standalone universal ZIP, run `bash packaging/macos.sh`. This builds SDL from its pinned source archive and links it statically.

### Windows x64

With Visual Studio 2022 Desktop development with C++, CMake, Git and PowerShell 7.3 or later installed, run the packaging script. It downloads and verifies the SDL3 development kit and DirectX Shader Compiler.

```powershell
pwsh -File packaging/windows.ps1
```

Both packaging scripts write to `build/distribution`. See [build instructions and diagnostics](docs/build.md) for additional options and private-data tests.

## Reverse engineering and AI assistance

I used AI tools to help reverse engineer the DOS executable, interpret file formats, implement the port, write tests and document the findings. The README banner was also generated with AI. The technical notes distinguish measurements from approximations and describe how the results were checked against the original game.

The test suite includes automated campaigns on Easy, Normal and Hard, save and restore checks and CPU/GPU image comparisons. Some comparisons require private DOS captures that are excluded from this repository. Small visual differences remain, particularly around wall edges and lighting. Please include the floor, renderer, resolution and steps to reproduce when [reporting an issue](https://github.com/xXNukem/Terminator-Rampage-RE/issues).

[Technical index in Spanish](docs/README-es.md) · [Known issues](docs/known-issues.md) · [Campaign validation](docs/testing/campaign.md) · [DOS comparisons](docs/fidelity/visual8.csv)

## License and credits

Original port code and documentation are released under the [Apache License, Version 2.0](LICENSE). See [NOTICE](NOTICE) and the [third-party licenses](packaging/licenses) for Vortex Engine, SDL and ymfm.

The original game, trademarks, game assets and promotional banner are outside the software license. This project is unofficial and has no affiliation with Bethesda Softworks or the rights holders of *The Terminator*.

**Reverse engineering, development and maintenance** by [xXNukem](https://github.com/xXNukem).
