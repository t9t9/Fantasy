# AURELIA · 노을 우편선 | Web

## 실행

`dist/Aurelia.html`을 Chrome 또는 Edge에서 엽니다. 별도 서버나 인터넷 연결이 필요 없습니다. 그래픽 가속과 WebGL 2, 부동소수점 HDR 렌더 타깃을 지원하는 데스크톱 환경을 권장합니다. 첫 실행 시 비행선과 지형을 만들고 구름과 그림자를 계산합니다. 소리는 출발하거나 음소거 버튼을 조작한 뒤 시작합니다.

| 키 | 동작 |
| --- | --- |
| Enter → W | 수동 배달을 선택한 뒤 출발 |
| F | 자동 항해로 출발 또는 비행 중 자동 조종 전환 |
| E | 첫 화면 또는 배달 완료 후 자유 비행 |
| W / S, A / D | 가속 · 제동, 좌우 선회. 방향키도 지원 |
| Space / Shift | 상승 · 하강. 비행 중 E / Q도 사용 가능 |
| B | 누르는 동안 고속 비행 |
| 드래그 / 마우스 휠 | 둘러보기 / 카메라 거리 |
| C / H / K | 시점 변경, 계기판 표시 전환, 계기판 없는 PNG 저장 |
| R | 직전 하늘문으로 복귀. 배달 중에는 3초 추가 |
| 1 / 2 / 3 | 성능 / 균형 / 울트라 |
| F3 / M | 프레임 표시 / 소리 전환 |
| P 또는 Esc | 일시정지 및 계속하기. 정지 중 Enter로 재시작, Q로 첫 화면 |

하늘문 중심에서 3.35m 안으로 통과하면 잠시 속도가 올라갑니다. 수동 최고 기록은 브라우저 저장소를 사용할 수 있을 때 이 기기에 저장합니다. 창에서 벗어나면 자동으로 일시정지합니다. 일부 브라우저는 전체 화면에서 Esc를 먼저 처리하므로 P로도 메뉴를 열 수 있습니다.

## Play

Open **dist/Aurelia.html** in a hardware-accelerated desktop browser with WebGL 2 and floating-point color buffers. Everything runs locally. The in-game interface is Korean. Press **F** for an automatic delivery, **Enter** then **W** to pilot the courier, or **E** to explore. Fly through all twelve gates to reach the clock tower. Passing near the center gives a short speed boost.

Use **W/S** to accelerate or brake, **A/D** to turn, **Space/Shift** to climb or descend and **B** to boost. Drag to look around and scroll to adjust distance. **C** changes the camera, **H** toggles instruments, **K** saves a clean PNG and **R** returns to the last gate with a three-second penalty during deliveries. **P** pauses or resumes. While paused, **Enter** restarts and **Q** returns to the title. **1–3** select quality, **M** toggles sound and **F3** shows the frame rate.

## Build and test

Run from the project root. The tested toolchain uses Node.js 24, Rust 1.88 with the wasm32-unknown-unknown target, and WASI SDK 27. The prebuilt HTML does not require these tools. With Rust installed through rustup and WASI SDK extracted locally, set the compiler paths for your machine in PowerShell.

```powershell
rustup target add wasm32-unknown-unknown --toolchain 1.88.0
$env:RUSTC = rustup which --toolchain 1.88.0 rustc
$env:WASI_CXX = "C:\wasi-sdk-27.0\bin\clang++.exe"
npm.cmd ci --prefix web
npm.cmd --prefix web run build
npm.cmd --prefix web test
```

If the compiler variables are unset, the build uses the local tools under `.tools/rust` and `.tools/wasi`. The build writes `build/game.wasm` and then bundles the module, Three.js, its license, GLSL, CSS and UI into `dist/Aurelia.html`. The test command checks the simulation and builds a separate replay harness. Open `build/check.html#94`, `#200`, `#357`, `#1644` and `#1974` for departure, cockpit, pause, harbour and delivery checks. The harness runs input and pixel checks and logs PASS in the browser console.

## Renderer

- `compile.mjs` shares the camera, visible draw batches and stereo synthesizer from the native source. `game.cpp` connects them to the Rust route simulation at 120 Hz. `engine.mjs` exposes typed views over WebAssembly memory.
- `shaders.mjs` converts the subset of HLSL used by this project at build time. The WebGL-specific code handles clip depth, texture coordinates, surface attributes and depth comparisons.
- `renderer.js` draws one shared indexed mesh in Three.js. It caches the cloud panorama and terrain shadows, then renders craft shadows, planar reflections, HDR surfaces, waterfall mist, bloom, ambient occlusion and tone mapping.
- Ultra targets up to 2× resolution per axis with an 8.5 megapixel budget. On touch or software-rendered devices the initial sky and shadow caches are smaller. Drivers and floating-point precision can affect fine detail. The renderer is intended for desktop GPUs. The scene uses about 245 MiB of WebAssembly memory plus GPU buffers and render targets.
