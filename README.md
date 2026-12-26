# SM64 N-Gage
**Experimental native ARMv4T / Symbian S60v1 porting project** for Super Mario 64, currently tested using [NX Gage](https://github.com/dimadibil1337-a11y/NX-Gage) on Nintendo Switch Lite.

This repository contains source changes and the build workflow, not a game download. It is an unofficial fan-maintained engineering project, not affiliated with Nintendo or Nokia.

## Current development build: 0.3.0
- Native E32 executable, no N64 emulator inside the N-Gage application.
- Software Fast3D rendering, RGB565 framebuffer and a Symbian window-server presentation backend (avoids the Direct Screen Access crash).
- Three 4:3 rendering modes: 128×96 default, 88×66 performance mode, and 176×132 full resolution.
- Depth rejection before texture processing and exact signed division fast paths.
- S60 keypad controls. Audio is intentionally not implemented in the current build.

**Status:** build 0.2 reached the interactive 3D title screen on NX Gage / Switch Lite. Build 0.3 passes synthetic shader/depth and resolution tests, but real gameplay FPS, complete playability and compatibility with original Nokia hardware are not yet established. Original device RAM and CPU limitations are significant.

## Build from your own cartridge dump

Linux x64 with Git, GCC/G++, Python 3, Make, CMake and Ninja. Use [N-Gage SDK v2.0.5](https://github.com/ngagesdk/ngage-toolchain/releases/tag/v2.0.5). The workflow uses a pinned [DrUm78/sm64-port](https://github.com/DrUm78/sm64-port) revision and SDL3 revision 3b9070fc1. Extract the SDK from its official release first.

```bash
bash build.sh /path/to/your-own-us.z64 /path/to/ngagesdk-linux-x64
```

The ROM must be the US big-endian z64 dump (SHA-1 `9bef1128717f958171a4afac3ed78ee2bb4e86ce`). The script extracts graphics assets locally and excludes music and sound assets. It builds `base/build/us_pc/sm64-ngage.exe` for personal use. No SDK, ROM or proprietary firmware is bundled. The separate `launcher/` sources are provided for S60 packaging; supply your own neutral MBM icon if building the launcher/AIF. The direct EXE path is the recommended experimental launch route in NX Gage 0.0.15.

The full recovery build script is provided as a reproducibility aid; clean end-to-end execution of the published script itself has not yet been verified.

## Controls

| S60 keypad | NX Gage / Switch | Function |
|---|---|---|
| Direction keys | Left stick / D-pad | Movement |
| 5 | A | Jump |
| 7 | B | Attack |
| 1 | X | Crouch (Z) |
| 9 | L3 | R / camera |
| 0 | R3 | Start / pause |
| 2 / 8 | ZL / ZR | Camera up / down |
| 4 / 6 | L / R | Camera left / right |
| 3 | Y | Cycle render resolution |
| Right softkey | Minus | Exit |

## Attribution and licensing

The graphics renderer derives from the SM64 PC-port work by Emill and MaikelChan (2020) and the [FunKey port](https://github.com/DrUm78/sm64-port). The renderer's source redistribution terms are included verbatim in [port/LICENSE-renderer.txt](port/LICENSE-renderer.txt); **binary redistribution is not permitted**. The SDL patch is subject to [SDL's zlib license](patches/LICENSE-SDL.txt). Other upstream components retain their applicable terms. This repository does not grant rights to the game, ROM, game-derived data, firmware or trademarks. No precompiled game executable, SIS, ROM, music, or game assets are published here.
