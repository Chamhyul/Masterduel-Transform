# MasterDuel Transform

Adobe Premiere Pro용 트랜스폼 플러그인입니다.
별도의 키프레임 생성 없이, 클립이나 조정 레이어의 시작점을 기준으로 지정한 프레임 동안 위치와 크기를 자동으로 변환합니다.


빌드·테스트 명령은 이 프로젝트 폴더(`MasterDuel-Transform/`)에서 실행합니다. SDK는 작업공간 루트의 `local_sdk/`를 공유하며, 설치 패키지는 `releases/`에 저장합니다. 라이선스는 [작업공간 LICENSE](../LICENSE)를 따릅니다.

## Windows 설치 파일 만들기

1. [GitHub Actions의 Windows installer](https://github.com/Chamhyul/Masterduel-Transform/actions/workflows/windows.yml)에서 **Run workflow**를 선택합니다.
2. `main` 브랜치로 실행합니다. 푸시나 PR로는 실행되지 않습니다.
3. 실행이 끝나면 **Artifacts**에서 설치 파일을 내려받습니다. 결과물은 7일간 보관하며 GitHub Releases에 자동으로 게시하지 않습니다.

표준 `windows-2022` 환경에서 CUDA 12.9.1의 컴파일 도구와 라이브러리만 설치합니다. CPU 테스트와 x64 플러그인 빌드 후 진입점과 설치 프로그램 버전을 검사합니다. Windows Premiere Pro의 GPU 렌더링은 별도로 확인해야 합니다.

### Adobe SDK 갱신

최초 등록 또는 SDK 교체 시에만 필요합니다. 저장소 루트의 `local_sdk/`에 `AfterEffectsSDK_26.5_win.zip`과 `Premiere Pro 26.0 C++ SDK Windows.zip`을 둡니다. Python 3.12 이상과 GitHub CLI를 사용합니다.

- `python3 AutoTransform/Win/adobe_sdk.py check`로 필요한 헤더와 빌드 파일의 압축 및 복원을 검증합니다.
- `windows-build` 환경의 허용 브랜치가 `main`으로 제한되어 있는지 확인한 뒤 `python3 AutoTransform/Win/adobe_sdk.py upload`로 해당 환경의 비밀값을 갱신합니다. 실행 중인 빌드가 없을 때 진행합니다.
- SDK 원본과 압축 데이터는 커밋하거나 빌드 결과물에 포함하지 않습니다.

## 개요

영상 편집 시 반복되는 위치 이동 및 크기 조절 작업을 간소화하기 위해 제작되었습니다. 클립의 인포인트(In-point)와 컷편집 지점을 자동으로 감지하여 시작 위치에서 목표 위치로의 움직임을 생성합니다.


## 호환성

* **지원 호스트 애플리케이션**:
  * **Adobe Premiere Pro**: Mercury Playback Engine 기반 GPU 가속 지원 (Windows: NVIDIA CUDA, DirectX 12, OpenCL / macOS: Metal, 일반 비디오 클립 및 조정 레이어 지원)
* **지원 운영체제**:
  * **Windows**: 지원 (Windows 10/11 64-bit, NVIDIA CUDA, DirectX 12, OpenCL 가속 지원으로 NVIDIA, AMD Radeon, Intel GPU 전 기종 완벽 호환)
  * **macOS**: Apple Silicon 지원. Intel Mac용 범용 플러그인 빌드를 추가했으며, Intel Mac의 Premiere Pro 실사용 검증은 아직 필요합니다. 사용하는 Premiere Pro 버전의 macOS·CPU·GPU 요구 사양을 확인하십시오.

macOS 개발 빌드는 `bash AutoTransform/Mac/build.sh`로 생성하며, `arm64`와 `x86_64`가 포함된 `AutoTransform.plugin`을 출력합니다. `bash AutoTransform/Mac/package.sh`는 두 아키텍처가 모두 포함된 빌드만 패키징합니다. Intel Mac 검증 시 Metal GPU 가속 및 소프트웨어 렌더 모드에서 일반 클립·조정 레이어·분할 지점·시작/끝 전환·모션 블러·16f/32f 프레임을 확인해야 합니다.


## 사용 방법

### 1. 기본 동작 원리

* **효과 적용**: Premiere Pro의 **효과(Effects)** 패널에서 `MasterDuel Transform`을 비디오 클립 또는 조정 레이어에 적용합니다.
* **키프레임 불필요**: 클립 또는 조정 레이어의 시작 지점(컷편집 분할 지점)에서 효과가 0프레임부터 자동으로 시작되며, 설정한 지속 시간 동안 화면 이동이 진행됩니다. 클립에 전환 효과를 적용한 경우, 전환 효과가 시작되는 시점이 0프레임으로 설정됩니다.

### 2. 파라미터 구성

<img src="docs/images/ui_parameters.png" width="320" alt="파라미터 컨트롤 패널">

현재 파라미터는 **Transform → Timing & Easing → Motion Blur → Preset Settings → Buttons → Fast Code (Mode, Preset) → Move Mode** 순서로 표시됩니다. **Buttons** 안에는 Duration Scale 배율 버튼이 먼저 나오고, 간격을 두고 좌표 그리드가 이어집니다. Transform과 Preset Settings 그룹은 기본적으로 접혀 있습니다. 업데이트 알림은 새 버전이 있을 때만 맨 위에 표시됩니다.

#### 위치·크기 및 모드 오프셋 (Transform)

* **Start Position / Start Scale**: 애니메이션 시작 시점의 위치와 크기를 지정합니다.
* **End Position / End Scale**: 애니메이션 종료 시점의 최종 도착 위치와 크기를 지정합니다.
* **Mode Offset**은 좌측·우측 모드를 적용할 때 프리셋과 수동 좌표의 가로 이동량을 조절합니다. 기본값은 `3.0`, 범위는 `0~10`이며, Transform 그룹의 마지막에 표시됩니다. 기존 `Modifier Offset`의 이름과 배치가 변경된 항목입니다.

#### 타이밍 & 이징 (Timing & Easing)

* **Duration (frames)**: 변환 지속시간의 기준 프레임 수입니다. (기본값: 10프레임)
* **Easing Preset**: 이동 가감속 곡선을 선택합니다 (`Linear`, `Ease In`, `Ease Out`, `Ease In & Out`).
* **Ease In / Ease Out (%)**: 가감속 비율을 수동으로 수치 변경할 수 있습니다.

#### 모션 블러 (Motion Blur)

* **Shutter Angle**: 모션 블러의 강도를 설정합니다. `0.0°`일 때는 블러가 비활성화되며, 수치를 높일수록 블러가 강해집니다.
* **Samples**: 모션 블러 연산 시 서브샘플링 횟수를 설정합니다. (기본값: 8)

#### 프리셋 편집 (Preset Settings)

* **Editor Preset**: 편집할 프리셋 번호를 선택합니다.
* **Editor Position / Editor Scale**: 선택한 프리셋의 위치와 배율을 수정합니다.
* 편집한 설정은 Premiere Pro의 **사전 설정 저장(Save Preset)** 기능으로 저장해 재사용할 수 있습니다.

### 3. 버튼 UI (Buttons & Fast Code)

<img src="docs/images/ui_buttons.png" width="320" alt="전용 프리셋 버튼 패널">

Buttons 영역 상단에서 지속시간 배율을 선택하고, 하단에서 좌표 그리드로 설정된 프리셋 값으로 클립의 위치와 크기를 지정합니다. Fast Code 입력란과 Move Mode 체크박스는 Buttons 아래에 표시됩니다.

#### 지속시간 배율 (Duration Scale)

* **배율 선택**: `x0.5 / x0.75 / x1.0 / x1.5 / x2.0` 중 하나만 활성화됩니다. 기본 선택은 `x1.0`이며, 활성 버튼을 다시 눌러도 선택이 해제되지 않습니다. 선택한 배율 버튼은 파란색으로 표시됩니다.
* **적용 범위**: Timing & Easing의 **Duration (frames)** 입력값은 유지하고, 해당 효과의 적용 프레임 수에만 배율을 곱합니다. 배율은 효과별로 저장되며, 다른 클립의 효과 설정에는 영향을 주지 않습니다.
* **반올림**: 곱셈 결과를 정수 프레임으로 반올림하고, 최소 1프레임을 적용합니다. 예를 들어 Duration이 `10`일 때 `x0.75`는 7.5를 반올림한 **8프레임**입니다.

#### 좌표 그리드

1~35번 좌표 프리셋과 `<`, `>` 모드 버튼으로 구성됩니다.

#### 버튼 조작 & 이동 모드 (Move Mode)

* **이동 모드 해제 시**: 좌표 버튼을 누르거나 Fast Code의 Y로 프리셋을 실행하면 해당 프리셋의 위치/크기가 **도착점(End)**으로만 설정됩니다.
* **이동 모드 활성화 시**: 기존 **도착점(End)**에 있던 좌표가 자동으로 **시작점(Start)**으로 이동하고, 선택한 프리셋의 위치와 크기가 새로운 **도착점(End)**으로 지정됩니다. 연속된 컷에서 다음 이동을 빠르게 구성할 때 사용합니다.

#### 좌측 모드 / 우측 모드 (`<`, `>`)

* `<` (좌측 모드) 또는 `>` (우측 모드) 버튼을 활성화한 상태에서 좌표 버튼을 누르면, 화면이 해당 방향으로 절반 잘려나가는 분할 마진이 적용됩니다.
* 프리셋 적용 전에 활성화된 `<` 또는 `>` 버튼을 다시 클릭하면 선택 대기가 해제됩니다.
* 적용된 Start/End의 분할 모드는 위치·배율과 별도로 저장됩니다. Position이나 Scale을 직접 수정해도 모드가 자동으로 켜지거나 꺼지지 않습니다.
* 좌표 버튼 또는 Fast Code의 X로 모드를 명시적으로 지정할 때 해당 End 모드가 변경됩니다. Move Mode가 켜져 있고 좌표 버튼 또는 Fast Code의 Y로 프리셋을 실행하면 기존 End의 분할 모드도 Start로 복사됩니다. X만 변경하면 Start는 유지됩니다.

#### 좌표 버튼 색상 표시 안내

* 🟡 **노란색**: 현재 설정된 시작점 위치
* 🟢 **초록색**: 현재 설정된 도착점 위치
* 🔵 **파란색**: 시작점과 도착점의 일부 좌표가 겹침
* 🔴 **빨간색**: 시작점과 도착점이 완전히 일치함

#### 빠른 입력란 — Fast Code (Mode, Preset)

키보드 매크로용 좌표형 입력란입니다. 왼쪽 값(X)은 모드, 오른쪽 값(Y)은 프리셋 번호입니다. Enter 키를 별도로 감지하지 않으며, Premiere가 X 또는 Y의 변경을 확정하면 실행합니다. X와 Y를 함께 변경한 경우에도 새 X 모드로 Y 프리셋을 적용합니다.

* **X — Mode**: `0`은 기본 전체 화면, `1`은 좌측(`<`), `2`는 우측(`>`). 선택값은 유지됩니다.
* **Y — Preset**: `1~35`번을 입력하면 X 모드로 해당 프리셋을 적용한 뒤 Y가 `0`으로 돌아갑니다. 같은 번호를 연속 입력할 수 있습니다. `0`은 실행 대기입니다.
* **X만 변경**하면 프리셋과 수동 좌표 모두 End Position이 가로로 이동합니다. 프리셋은 원본 좌표를 기준으로 계산합니다. 수동 좌표는 현재 End Scale과 Mode Offset으로 이전 모드와 새 모드의 이동량 차이만 적용합니다. 세로 위치와 배율은 유지됩니다.
  * 예를 들어 1920×1080에서 End Scale이 100%, Mode Offset이 3.0이면 전체 화면의 X 좌표가 800일 때 좌측은 650, 우측은 950입니다. 모드를 0으로 되돌리면 800으로 복귀합니다.
* **Move Mode**: Y로 프리셋을 실행할 때만 기존 End를 Start로 복사합니다. X만 변경할 때는 Start가 유지됩니다.
* **입력값 처리**: 좌표 입력란에는 소수를 입력할 수 있지만, 실행할 때는 가장 가까운 정수로 반올림합니다. 예를 들어 X=`1.99`는 `2`, Y=`23.5`는 `24`로 처리합니다. 정확히 `.5`인 값은 0에서 멀어지는 방향으로 반올림합니다.
* **입력 범위**: 반올림한 X는 `0/1/2`, Y는 `0~35`여야 합니다. 범위를 벗어나면 실행하지 않고 X를 현재 모드로, Y를 `0`으로 복원합니다. 유효한 입력 처리 후에도 X는 정수 모드로 정리되고 Y는 `0`으로 돌아갑니다.

같은 프리셋을 반복 실행하는 예:

| 입력 | 결과 | 처리 후 표시값 (X, Y) |
| --- | --- | --- |
| X=`0`, Y=`23` | 기본 모드로 23번 프리셋 적용 | `(0, 0)` |
| X=`1`만 변경 | 현재 23번 프리셋을 좌측 모드로 변경 | `(1, 0)` |
| Y=`23` 입력 | 좌측 모드로 23번 프리셋 다시 실행 | `(1, 0)` |
| Y=`23` 재입력 | 같은 프리셋 다시 실행. Move Mode가 켜져 있으면 기존 End를 Start로 복사 | `(1, 0)` |

기존 숫자형 `Preset Code`는 숨겨지고 Fast Code가 표시됩니다. 예전 코드의 `123`은 이제 X=`0`, Y=`23`, `23`은 X=`1`, Y=`23`, `223`은 X=`2`, Y=`23`으로 입력합니다. Y에는 `100` 또는 `200`을 더하지 않습니다. Move Mode 체크박스는 패널 맨 아래에 표시됩니다.

#### 업데이트 알림

* 효과 컨트롤을 열면 GitHub의 최신 정식 릴리스 버전을 확인합니다.
* 새 버전이 있을 때만 최상단에 GitHub 릴리스 페이지로 연결되는 버튼이 표시됩니다. 설치는 사용자가 직접 진행합니다.


## 설치 방법

### 1. 패키지 설치

* **Windows**: 우측 **Releases** 탭에서 최신 Windows용 설치 파일을 다운로드하여 실행하면 Adobe 공용 플러그인 폴더에 자동 설치됩니다.
* **macOS**: 최신 macOS용 설치 패키지(`.pkg`)를 다운로드하여 실행합니다. (*확인되지 않은 개발자* 경고창이 나타날 경우, 우클릭 > 열기 선택)

### 2. 수동 설치

빌드된 플러그인 파일을 운영체제별 공용 플러그인 폴더에 직접 복사하여 사용할 수 있습니다:
* **Windows (`AutoTransform.aex`)**:
  ```
  C:\Program Files\Adobe\Common\Plug-ins\7.0\MediaCore\
  ```
* **macOS (`AutoTransform.plugin`)**:
  ```
  /Library/Application Support/Adobe/Common/Plug-ins/7.0/MediaCore/
  ```


## 관련 링크

* **제작자**: 참혈
* **유튜브 채널**: https://www.youtube.com/@참혈
* **저장소**: https://github.com/Chamhyul/Masterduel-Transform


## 라이선스 및 사용 안내

* **라이선스**: MIT License
* 본 소프트웨어는 누구나 자유롭게 다운로드하여 개인 및 상업적 영상 편집/제작 목적으로 무료로 이용할 수 있습니다.
* 본 소프트웨어 자체의 무단 유료 재판매 및 저작권자 사칭을 금지합니다.
* 본 플러그인은 "있는 그대로(AS-IS)" 제공되며, 사용 중 발생하는 프로젝트 손상이나 데이터 손실에 대해 개발자는 법적 책임을 지지 않습니다. (안전한 작업을 위해 정기적인 백업 및 자동 저장 기능 활용을 권장합니다.)
