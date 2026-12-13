# AURELIA · Sky Post at Sunset

[한국어](README.md) · **English**

Pilot a brass airship through twelve sky gates to deliver a letter to Clocktower Harbor. This single-player 3D flight game takes you from the windmills of Windflower Garden, past floating cities and down through Mist Strait to a waterfront market.

**[Download for Windows x64](https://github.com/t9t9/Fantasy/releases/download/v1.0.0/Aurelia-Windows-x64.zip)** · [Watch the 67-second flight](https://github.com/t9t9/Fantasy/releases/download/v1.0.0/Aurelia-preview.mp4) · [Release and checksums](https://github.com/t9t9/Fantasy/releases/tag/v1.0.0)

**[Play in your browser](https://t9t9.github.io/Fantasy/)** · [Offline HTML](https://github.com/t9t9/Fantasy/releases/download/web-v1.0.0/Aurelia.html) · [Web game and source ZIP](https://github.com/t9t9/Fantasy/releases/download/web-v1.0.0/Aurelia-Web.zip) · [Web controls and build guide](web/README.md)

The web edition uses Three.js and GLSL for rendering, with the C++ world generator and Rust flight simulation running in WebAssembly. Open it in hardware-accelerated Chrome or Edge. Press **F** for autopilot or **Enter** then **W** to fly manually. Use **B** to boost and **K** to save a photo. The in-game interface is in Korean.

## Flight highlights

| 01 · Leaving Windflower Garden | 02 · Balloons and waterfalls |
| :---: | :---: |
| ![The first sky gate between floating islands](Media/Optimized/Aurelia-01.gif) | ![Climbing past a balloon and waterfalls](Media/Optimized/Aurelia-02.gif) |
| **03 · Above the floating city** | **04 · Descending into Mist Strait** |
| ![A view of the floating city from above](Media/Optimized/Aurelia-03.gif) | ![The airship descends toward the strait](Media/Optimized/Aurelia-04.gif) |
| **05 · Skimming the waterfront market** | **06 · Arriving at Clocktower Harbor** |
| ![Flying low past market stalls and sailboats](Media/Optimized/Aurelia-05.gif) | ![The last sky gate on the approach to the clocktower](Media/Optimized/Aurelia-06.gif) |

## Play

Extract the Windows download and run `dist/Aurelia.exe` inside the Aurelia folder. The release includes the game and source code. If you used GitHub’s **Code → Download ZIP**, follow the build instructions below first.

The game runs offline on Windows 10 or 11 x64 with Direct3D 11 feature level 11_0. The menus and flight instruments are in Korean. Install Korean font support if the text does not display correctly.

- Press **Enter** for a manual delivery, then **W** to take off. You can also click the large button on the title screen.
- Press **F** on the title screen for a guided flight lasting about 62 seconds. Press **F** again to take control.
- Press **E** on the title screen to explore without gates or a timer.
- If the frame rate drops, press **2** or **1** to lower the internal resolution.

## Controls

| Input | Action |
| --- | --- |
| W / S or ↑ / ↓ | Accelerate or brake. Release both keys to cruise after takeoff. |
| A / D or ← / → | Turn left or right. |
| Space / Shift | Climb or descend. E / Q also work in flight. |
| Ctrl | Hold for high speed. |
| Drag with either mouse button | Look around. Release to face forward again. |
| Mouse wheel | Adjust chase camera distance. |
| F | Toggle autopilot during a delivery. |
| R | Return to the previous gate, or to the starting point in free flight. |
| C / H | Switch between first-person and chase views, or toggle the instruments. |
| F12 | Save a PNG to the Photos folder beside the executable. |
| 1 / 2 / 3 | Select Performance, Balanced or Ultra graphics. |
| F3 / F11 / M | Toggle the frame counter, fullscreen or mute. |
| Esc or P | Pause and view controls. While paused, Enter restarts and Q returns to the title screen. |
| Esc at the title screen | Quit. |

## Deliveries and scoring

1. Fly through the brightest gate. The label above it shows the remaining distance. The right side of the display shows how far to climb or descend. An arrow points to gates outside your view.
2. Pass within 3.35 m of the center for a short speed boost. Brake with S before tight turns.
3. A collision with an island or building, or drifting over 210 m from the target, returns you to the previous gate and adds three seconds. Pressing R after takeoff carries the same penalty.
4. Earn two badges for five center passes, or three for at least nine with no recoveries. The game keeps the best fully manual time for the current session.
5. After delivery, press Enter to try again or E to keep exploring from the harbor.

## Screenshots and downloads

![Twelve in-game scenes from the floating islands to Clocktower Harbor](Media/Scenes.jpg)

| Download | Format |
| --- | --- |
| [12 screenshots](https://github.com/t9t9/Fantasy/releases/download/v1.0.0/Aurelia-PNG.zip) | 1920×1080 PNG |
| [6 gameplay clips](https://github.com/t9t9/Fantasy/releases/download/v1.0.0/Aurelia-MP4.zip) | 1024×768, 10 seconds each, 30 fps, stereo |
| [6 optimized GIFs](https://github.com/t9t9/Fantasy/releases/download/v1.0.0/Aurelia-GIF.zip) | 400×300, 10 seconds each, looping |
| [Complete media collection](https://github.com/t9t9/Fantasy/releases/download/v1.0.0/Aurelia-Media.zip) | All 24 files and the contact sheet |

## Engine

Aurelia uses a custom Win32 and Direct3D 11 renderer. Four reference images inspired the gardens, clouds, mechanical castles and markets. The game generates its models, terrain and sounds in code. The original reference images are excluded from the distribution.

- **C++20** manages cameras, meshes, visibility, reflection views, shadow maps, GPU resources, compositing, menus and 48 kHz stereo audio.
- **Rust** runs the flight simulation at 120 Hz, including steering, autopilot, recovery and gate scoring. It generates cliff noise and a 3D noise field for the GPU. A C ABI connects the compiled Rust object to C++.
- **HLSL** ray marches cloud density and light transmission into an environment map at startup. Each frame includes water reflections, material shading, waterfalls, steam, screen-space ambient occlusion, bloom and tone mapping.
- **Ultra** renders at 3200×1800 for 1920×1080 output. The supersampling factor varies from 1× to 2× with window height. Balanced uses native resolution. Performance renders at about 71% along each axis.

The sunset lighting is fixed. Terrain and buildings use approximate collision volumes. Gate rims and decorative balloons have no physical collision, and free flight can pass through distant scenery. Building interiors and on-foot exploration are outside the playable area.

### Source guide

| Component | Files |
| --- | --- |
| Game loop, input and presentation | [main.cpp](src/main.cpp), [hud.hpp](src/hud.hpp), [audio.hpp](src/audio.hpp) |
| Flight and route | [flight.rs](src/flight.rs), [core.hpp](src/core.hpp), [course tests](tests/course.cpp) |
| Procedural models | [world.hpp](src/world.hpp), [town.hpp](src/town.hpp), [harbour.hpp](src/harbour.hpp), [craft.hpp](src/craft.hpp) |
| Rendering and post-processing | [renderer.hpp](src/renderer.hpp), [atmosphere.hlsl](src/atmosphere.hlsl), [scene.hlsl](src/scene.hlsl), [finish.hlsl](src/finish.hlsl) |

## Build from source

Run these commands in PowerShell from the repository root on Windows x64. The first build downloads LLVM-MinGW 20250613 and the Rust 1.88.0 compiler and standard library. The script verifies SHA-256 hashes and extracts the tools under `.tools` without changing system environment variables.

```powershell
.\build.ps1 -Test
.\dist\Aurelia.exe
```

The build compiles shaders with Windows D3DCompiler and embeds them in the executable. Close the game before rebuilding.

## Tests and recording

The smoke test sends input to a hidden game window. The benchmark renders 240 frames of the opening route offscreen with vertical sync disabled. Performance varies with hardware, scene and resolution.

```powershell
.\dist\Aurelia.exe --smoke | Out-String
.\dist\Aurelia.exe --benchmark 1920 | Out-String
.\dist\Aurelia.exe --stills 1920 | Out-String
```

Run `--stills` from an empty output folder using the path to the executable. It writes 12 PNGs with fixed names in the current directory. To record the automated flight, install Python 3 and FFmpeg and run `python tools/film.py 1600` from the repository root after building. The script stops if its output video already exists. Only video capture requires Python and FFmpeg.
