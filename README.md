# AURELIA · 노을 우편선

**한국어** · [English](README.en.md)

황동 비행선을 타고 열두 개의 하늘문을 지나 시계탑 항구에 한 통의 편지를 전하는 1인용 3D 비행 게임입니다. 바람꽃 정원의 풍차와 공중 도시에서 출발해 물안개 해협을 지나 수상 시장으로 내려갑니다.

**[Windows x64 게임 받기](https://github.com/t9t9/Fantasy/releases/download/v1.0.0/Aurelia-Windows-x64.zip)** · [67초 플레이 영상](https://github.com/t9t9/Fantasy/releases/download/v1.0.0/Aurelia-preview.mp4) · [릴리스와 체크섬](https://github.com/t9t9/Fantasy/releases/tag/v1.0.0)

**[브라우저에서 바로 플레이](https://t9t9.github.io/Fantasy/)** · [오프라인 HTML](https://github.com/t9t9/Fantasy/releases/download/web-v1.0.0/Aurelia.html) · [웹 게임과 소스 ZIP](https://github.com/t9t9/Fantasy/releases/download/web-v1.0.0/Aurelia-Web.zip) · [웹 조작법과 빌드](web/README.md)

웹판은 Three.js와 GLSL로 장면을 그리고 WebAssembly로 C++ 모델 생성과 Rust 비행 시뮬레이션을 실행합니다. 그래픽 가속이 켜진 Chrome 또는 Edge에서 **F**로 자동 항해를 시작하세요. 직접 조종하려면 **Enter**를 누른 뒤 **W**로 출발합니다. 웹판의 고속 비행은 **B**, 사진 저장은 **K**입니다.

## 비행 장면

| 01 · 바람꽃 정원에서 출발 | 02 · 열기구와 폭포 사이로 |
| :---: | :---: |
| ![공중섬 사이의 첫 하늘문](Media/Optimized/Aurelia-01.gif) | ![열기구 옆을 지나 폭포 위로 상승하는 비행선](Media/Optimized/Aurelia-02.gif) |
| **03 · 공중 도시 상공** | **04 · 물안개 해협으로 하강** |
| ![높은 곳에서 내려다본 공중 도시](Media/Optimized/Aurelia-03.gif) | ![해협을 향해 고도를 낮추는 비행선](Media/Optimized/Aurelia-04.gif) |
| **05 · 수상 시장 저공 비행** | **06 · 시계탑 항구 도착** |
| ![시장과 돛단배 사이를 지나는 비행선](Media/Optimized/Aurelia-05.gif) | ![시계탑을 향해 마지막 하늘문을 통과하는 비행선](Media/Optimized/Aurelia-06.gif) |

## 실행

위의 Windows 패키지에는 실행 파일과 소스가 함께 들어 있습니다. GitHub의 **Code → Download ZIP**을 사용했다면 아래 빌드 과정을 먼저 진행하세요.

Windows 10/11 x64에서 압축을 풀고 `dist/Aurelia.exe`를 실행합니다. Direct3D 11 기능 수준 11_0을 지원하는 그래픽 장치와 한글 글꼴이 필요합니다. 게임 실행에는 컴파일러와 인터넷 연결이 필요 없습니다. 비행선, 지형, 마을, 음악과 효과음을 코드에서 생성합니다.

- **Enter**로 수동 배달을 선택하고 **W**를 누르면 출발합니다. 시작 화면의 출발 버튼도 클릭할 수 있습니다.
- **F**로 자동 항해를 시작하면 약 62초 만에 항구에 도착합니다. 도중에 F를 다시 누르면 수동 조종으로 전환합니다.
- **E**로 자유 비행을 선택하면 하늘문과 시간 제한 없이 주변을 둘러볼 수 있습니다.
- 실행 중 화면이 끊기면 **2** 또는 **1**을 눌러 내부 해상도를 낮춥니다.

## 조종

| 입력 | 동작 |
| --- | --- |
| W / S 또는 ↑ / ↓ | 가속 / 제동. 출발 후 키를 놓으면 순항합니다. |
| A / D 또는 ← / → | 왼쪽 / 오른쪽으로 선회합니다. |
| Space / Shift | 상승 / 하강합니다. 비행 중에는 E / Q도 같은 역할을 합니다. |
| Ctrl | 누르는 동안 고속으로 비행합니다. |
| 마우스 좌우 버튼 중 하나를 누른 채 끌기 | 주변을 둘러봅니다. 놓으면 전방으로 돌아옵니다. |
| 마우스 휠 | 추적 카메라의 거리를 조절합니다. |
| F | 배달 중 자동 항해를 켜거나 끕니다. |
| R | 직전 하늘문으로 복귀합니다. 자유 비행에서는 출발점으로 돌아갑니다. |
| C / H | 1인칭과 3인칭 전환 / 계기판 숨기기 |
| F12 | 실행 파일 옆 Photos 폴더에 현재 화면을 PNG로 저장합니다. |
| 1 / 2 / 3 | 성능 / 균형 / 울트라 화질을 선택합니다. |
| F3 / F11 / M | 초당 프레임 표시 / 전체 화면 전환 / 음소거 |
| Esc 또는 P | 비행을 일시정지하고 조작법을 봅니다. 일시정지 중 Enter는 재시작, Q는 첫 화면입니다. |
| Esc | 첫 화면에서 게임을 종료합니다. |

## 배달과 기록

1. 가장 밝게 빛나는 하늘문을 차례대로 통과하세요. 문 위에는 남은 거리가, 계기판 오른쪽에는 목표 고도에 도달하기 위해 올라가거나 내려갈 거리가 표시됩니다. 화면 밖에 있는 하늘문은 화살표로 안내합니다.
2. 중심에서 3.35m 안쪽을 통과하면 잠깐 속도가 오릅니다. 선회가 어렵다면 S로 감속하고 방향부터 맞추세요.
3. 섬과 건물의 충돌 영역에 들어가거나 목표에서 210m 넘게 벗어나면 직전 문으로 돌아가며 3초가 더해집니다. 출발 후 R을 눌러 수동으로 복귀할 때도 같은 규칙이 적용됩니다.
4. 중심 통과가 5회 이상이면 휘장 두 개를 받습니다. 복귀 없이 9회 이상 성공하면 세 개를 받습니다. 최고 기록은 자동 항해를 사용하지 않은 배달에 한해 실행 중에만 유지합니다.
5. 배달 후 Enter로 다시 도전하거나 E로 도착 지점에서 자유 비행을 이어갈 수 있습니다.

## 게임 화면

![공중섬부터 시계탑 항구까지 게임에서 촬영한 열두 장면](Media/Scenes.jpg)

| 자료 | 사양 |
| --- | --- |
| [스크린샷 12장](https://github.com/t9t9/Fantasy/releases/download/v1.0.0/Aurelia-PNG.zip) | 1920×1080 PNG |
| [플레이 영상 6편](https://github.com/t9t9/Fantasy/releases/download/v1.0.0/Aurelia-MP4.zip) | 1024×768, 각 10초, 30fps, 스테레오 |
| [최적화 GIF 6개](https://github.com/t9t9/Fantasy/releases/download/v1.0.0/Aurelia-GIF.zip) | 400×300, 각 10초, 무한 반복 |
| [위 자료 한 번에 받기](https://github.com/t9t9/Fantasy/releases/download/v1.0.0/Aurelia-Media.zip) | 원본 24개와 장면 모음 이미지 |

## 구현

기존 상용 게임 엔진을 쓰지 않고 Win32와 Direct3D 11 위에 전용 렌더러를 작성했습니다. 네 장의 참고 이미지에서 공중 정원, 황금빛 구름, 기계식 성과 수상 시장의 색과 형태를 가져왔습니다. 원본 사진은 실행 파일과 소스 패키지에 포함하지 않았습니다.

- **C++20**에서 카메라, 메시 생성, 가시성 검사, 반사 시점, 섀도 맵, GPU 자원과 화면 합성, 한국어 메뉴, 48kHz 스테레오 음향을 처리합니다.
- **Rust**에서 120Hz 고정 간격으로 비행을 시뮬레이션합니다. 가속, 선회, 고도, 자동 항해, 충돌 복귀와 중심 통과를 판정합니다. 절벽을 만드는 다중 주파수 노이즈와 GPU용 3D 노이즈 데이터도 생성합니다. C ABI로 C++에 연결한 단일 오브젝트로 빌드됩니다.
- **HLSL**에서 하늘의 구름 밀도와 광 투과를 레이 마칭으로 계산해 시작 시 환경 맵에 저장합니다. 매 프레임 수면 반사, 광택과 거칠기, 금속과 천의 반사 특성, 폭포와 수증기, 화면 공간 앰비언트 오클루전, 블룸, 빛 번짐과 톤 매핑을 계산합니다.
- **울트라**는 1920×1080에서 3200×1800 내부 해상도를 사용합니다. 창 높이에 따라 초과 표본화 비율은 1~2배로 조정합니다. 균형 모드는 출력 해상도 그대로, 성능 모드는 각 축을 약 71%로 줄여 그립니다.
- 실시간 3D 비행에 맞춘 소규모 게임입니다. 조명은 고정된 노을 환경이며 지형과 건물 충돌은 근사 영역을 사용합니다. 고리와 장식용 기구에는 물리적인 충돌 판정이 없습니다. 자유 비행에서는 멀리 보이는 배경 지형을 통과할 수 있습니다. 건물 내부나 인물 플레이는 지원하지 않습니다.

### 코드 안내

| 구성 요소 | 주요 파일 |
| --- | --- |
| 게임 루프와 입력 | [main.cpp](src/main.cpp), [hud.hpp](src/hud.hpp), [audio.hpp](src/audio.hpp) |
| 비행 시뮬레이션과 항로 | [flight.rs](src/flight.rs), [core.hpp](src/core.hpp), [코스 테스트](tests/course.cpp) |
| 절차적 모델링 | [world.hpp](src/world.hpp), [town.hpp](src/town.hpp), [harbour.hpp](src/harbour.hpp), [craft.hpp](src/craft.hpp) |
| 렌더링과 후처리 | [renderer.hpp](src/renderer.hpp), [atmosphere.hlsl](src/atmosphere.hlsl), [scene.hlsl](src/scene.hlsl), [finish.hlsl](src/finish.hlsl) |

## 소스에서 빌드

Windows x64의 PowerShell에서 이 문서가 있는 폴더로 이동한 후 실행합니다. 최초 빌드만 인터넷 연결이 필요합니다. 스크립트는 LLVM-MinGW 20250613과 Rust 1.88.0 컴파일러 및 표준 라이브러리를 배포처에서 받아 SHA-256을 검사한 뒤 프로젝트의 `.tools` 아래에 풉니다. 시스템 환경 변수를 변경하지 않습니다.

```powershell
.\build.ps1 -Test
.\dist\Aurelia.exe
```

셰이더는 빌드 중 Windows의 D3DCompiler로 컴파일한 뒤 실행 파일에 포함합니다. 실행 파일을 열어 둔 상태에서는 같은 파일을 다시 빌드할 수 없습니다.

## 검증과 녹화

아래 테스트는 일반 플레이와 동일한 실행 파일을 사용합니다. 창 테스트는 숨긴 창 안에서만 키 입력을 전달합니다. 벤치마크는 출발 구간 240프레임을 화면 출력과 수직동기화 없이 그립니다. 실제 플레이 성능은 해상도와 장면, 그래픽 장치에 따라 달라집니다.

```powershell
.\dist\Aurelia.exe --smoke | Out-String
.\dist\Aurelia.exe --benchmark 1920 | Out-String
.\dist\Aurelia.exe --stills 1920 | Out-String
```

`--stills`는 현재 폴더에 고정된 이름으로 PNG 12장을 저장하므로 빈 출력 폴더를 사용하세요. 게임과 같은 자동 비행을 영상으로 저장하려면 빌드 후 Python 3과 FFmpeg가 있는 환경에서 `python tools/film.py 1600`을 실행합니다. 같은 이름의 영상이 이미 있으면 중단합니다. Python과 FFmpeg는 영상 제작에만 사용됩니다.
