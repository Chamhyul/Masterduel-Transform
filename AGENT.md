# Premiere Pro Auto Transform 플러그인 UI 및 파라미터 사양

현재 구현과 유지보수 시 지켜야 할 UI 및 파라미터 연동 규칙입니다.

## 1. Effect Controls 패널 전체 UI 배치 구조 (순서 엄수)

**Transform 그룹을 일반 컨트롤 최상단에 배치한 현재 상태가 정상입니다.** Start/End Position 및 Start/End Scale을 그룹 밖 최하단에 고정하던 이전 규칙은 폐기합니다. 업데이트 알림은 새 버전이 있을 때만 Transform 위에 표시합니다.

```text
▾ MasterDuel Transform
업데이트 알림              (새 버전이 있을 때만 표시)
▸ Transform                (기본 접힘)
    Start Position         기본 50% (호스트가 클립 중심 픽셀 좌표로 변환)
    End Position           기본 50%
    Start Scale            100%
    End Scale              100%
▾ Timing & Easing
    Duration (frames)      10
    Easing Preset          Linear | Ease In | Ease Out | Ease In & Out | Custom
    Ease In (%)            0% (0~100%)
    Ease Out (%)           0% (0~100%)
▾ Motion Blur
    Shutter Angle          0° (0~720°, 0이면 Off)
    Samples                8 (2~32)
▸ Preset Settings          (기본 접힘)
    Editor Preset
    Editor Position
    Editor Scale
    Modifier Offset Mult
Buttons
Preset Code
Move Mode
```

### 플랫폼별 SDK 환경

- MacBook 개발 환경에는 **macOS용 Adobe SDK**가 있고, Windows 개발 환경에는 **Windows용 Adobe SDK**가 있습니다. 현재 운영체제용 SDK로 빌드하며, 다른 플랫폼 SDK가 없다는 이유로 환경이 불완전하다고 판단하지 마십시오.
- SDK는 Git에 포함하지 않고 `local_sdk/`에 둡니다.
- macOS: `AdobeAfterEffectsSDK_26.5_MacOS/Examples`, `Premiere Pro 26.0 C++ SDK/Examples`.
- Windows: `AfterEffectsSDK_26.5_win/Examples`, `Premiere Pro 26.0 C++ SDK/Examples`.
- 기존 macOS 배포본은 **Apple Silicon (arm64)** 전용입니다. Intel Mac용 `x86_64` 코드와 범용 패키지 빌드가 추가되었으며, Intel Mac Premiere 호스트 검증 전까지 정식 지원으로 표시하지 않습니다. Premiere 버전별 macOS/하드웨어 요구 사양은 별도로 확인합니다.

---

## 2. Parameter Disk ID 정책 (하위 호환성 유지)

기존 프로젝트 및 프리셋과의 호환을 위해 Disk ID 번호는 변경하지 않고 아래 순서대로 고정 부여합니다:

- `DURATION_DISK_ID = 1`
- `START_POSITION_DISK_ID = 2`
- `END_POSITION_DISK_ID = 3`
- `START_SCALE_DISK_ID = 4`
- `END_SCALE_DISK_ID = 5`
- `EASING_PRESET_DISK_ID = 6`
- `EASE_IN_DISK_ID = 7`
- `GROUP_TIMING_START_DISK_ID = 8`
- `EASE_OUT_DISK_ID = 9`
- `GROUP_TIMING_END_DISK_ID = 10`
- `GROUP_BLUR_START_DISK_ID = 11`
- `SHUTTER_ANGLE_DISK_ID = 12`
- `SAMPLES_DISK_ID = 13`
- `GROUP_BLUR_END_DISK_ID = 14`

추가된 숨김 렌더링 상태 파라미터는 기존 파라미터 뒤에만 붙입니다. `START_MASK_MODE_DISK_ID = 33`, `END_MASK_MODE_DISK_ID = 34`이며 값 `0/1/2`는 각각 전체/X1(`<`)/X2(`>`), `3`은 구버전 프로젝트에서 아직 동기화되지 않은 상태입니다. 기존 Disk ID와 UI 파라미터 인덱스를 재배열하지 마십시오.

---

## 3. 핵심 동작 및 상호작용 규칙 (검증 완료된 필수 사항)

### 1) Point 파라미터 기본값(Default) 등록 규칙 (오버플로우 방지)
- Premiere Pro에서 `PF_PointDef`의 실제 값(`x_value`, `y_value`)은 **절대 픽셀 좌표**입니다.
- 단, `ParamsSetup`에서 등록하는 초기 기본값(`x_dephault`, `y_dephault`)은 반드시 **퍼센트(`FLOAT2FIX(50)`)**로 전달해야 합니다.
- 만약 기본값 자리에 픽셀(예: 960, 1920)을 넣으면 너비의 960%로 인식되어 `32767.0`으로 오버플로우가 발생합니다. `50%`로 등록해야 Premiere Pro가 클립 해상도를 인식하여 4K는 `(1920, 1080)`, FHD는 `(960, 540)`으로 정확히 띄워줍니다.
- **다운샘플링 수동 보정 금지**: Premiere Pro는 프로그램 모니터가 1/4 해상도일 때 파라미터 좌표를 이미 1/4로 다운샘플링하여 넘겨주므로, 플러그인 코드에서 `downsample_x/y`를 곱하면 이중 축소(1/16)가 발생합니다. `x_value`를 그대로 읽어 사용하십시오.

### 2) Easing Preset ↔ 슬라이더 실시간 양방향 동기화 (`PF_Cmd_USER_CHANGED_PARAM`)
Premiere Pro에서 다른 파라미터의 UI 값을 실시간 갱신하기 위해서는 다음 3가지 플래그가 필수입니다:
1. `GlobalSetup`에 `PF_OutFlag_SEND_UPDATE_PARAMS_UI` 추가.
2. `UserChangedParam` 이벤트 발생 시 대상 파라미터의 내부 값 수정 후 **`params[target]->uu.change_flags = PF_ChangeFlag_CHANGED_VALUE;`** 지정.
3. 호스트에게 패널을 즉시 다시 그리도록 **`out_data->out_flags |= PF_OutFlag_REFRESH_UI | PF_OutFlag_FORCE_RERENDER;`** 설정.

- **드롭다운 선택 시 슬라이더 변경 수치**:
  - `Linear`: In 0%, Out 0%
  - `Ease In`: In 70%, Out 0%
  - `Ease Out`: In 0%, Out 70%
  - `Ease In & Out`: In 70%, Out 70%
- **슬라이더 조작 시**:
  - 사용자가 `Ease In` 또는 `Ease Out` 슬라이더를 마우스나 키보드로 변경하는 즉시 드롭다운이 **`Custom`**으로 자동 전환되어야 함.
- **렌더링 직결**:
  - 드롭다운이 `Linear`, `Ease In`, `Ease Out`, `Ease In & Out`일 때는 드롭다운 프리셋 값(0/0, 70/0, 0/70, 70/70)으로 즉시 렌더링하고, `Custom`일 때만 슬라이더 수치를 읽어 렌더링해야 프리셋 변경이 실시간으로 100% 반영됩니다.

### 3) 조정 레이어(Synthetic)와 일반 클립 시간 계산 분기
- Premiere Pro에서 일반 비디오 클립은 `in_data->current_time`이 원본 미디어 시작점 기준이므로, `PF_UtilitySuite`의 `GetClipStart`를 차감하여 컷편집 시작점부터 0프레임이 되도록 해야 합니다.
- **하지만 조정 레이어(Adjustment Layer)는 파일이 없는 Synthetic 아이템**이므로 처음부터 `current_time`이 레이어 시작점 기준 0입니다. 여기에 `GetClipStart`를 빼면 음수가 되어 0프레임에서 멈추는 버그가 발생합니다.
- 반드시 `utilSuite->IsTrackItemEffectAppliedToSynthetic(in_data->effect_ref, &isSynthetic)`을 호출하여, **`isSynthetic == false`인 일반 클립일 때만 `GetClipStart`를 차감**하십시오.

### 4) Motion Blur 제어 방식
- 별도의 On/Off 체크박스 없이 `Shutter Angle`이 `0.0°`이면 모션 블러를 끄고(단일 패스 렌더링), `0.0°` 초과 시 설정된 샘플 수(`Samples`)만큼 다중 샘플링 및 누적 합성을 수행합니다.

---

## 4. [반복 금지 원칙] Metal GPU 파이프라인 시행착오 및 금지 규칙 (Never Repeat)

> [!CAUTION]
> **에이전트 필독**: 아래 명시된 항목들은 이미 수차례 시도하여 실패했거나 사용자에게 심각한 시간 낭비를 초래한 잘못된 접근법입니다. **어떠한 경우에도 아래 방식을 다시 시도하거나 추측성 코드를 작성하지 마십시오.**

### ❌ 절대 반복 금지 목록 (Forbidden Approaches)

1. **실측(실제 로그) 없는 가설 기반 코딩 절대 금지**:
   - SDK 문서나 디스어셈블리에서 본 문자열이 Premiere Pro 런타임 노드에 당연히 존재할 것이라고 가정하고 코드를 작성하는 행위 절대 금지.
   - 반드시 **로그로 해당 노드에 해당 키와 유효한 값이 찍히는 것을 직접 확인한 뒤에만** 그 키를 사용하는 코드를 작성할 것.

2. **비공개 / 미존재 프로퍼티 키 사용 금지**:
   - 접두어 없는 `EffectiveTrackItemStartAsTicks`를 추측해 조회하지 말 것. `ClipNode::EffectiveTrackItemStartAsTicks`는 2026-09-25 V2 로그의 실제 Clip 노드에서 확인됨.
   - 과거 환경에서는 `EffectNode::RuntimeInstanceID` 조회에 실패했으나, 2026-09-25 V2 로그에서는 현재 효과와 트리 오퍼레이터 양쪽에 실재함을 확인. 확인된 환경의 소속 매칭에 사용하며, 부재/파싱 실패 시 다른 레이어를 임의 선택하지 말 것. 미실측 키를 추가로 추측하지 말 것.

3. **세그먼트 `outStartTime` 단순 차감 방식 금지**:
   - `inSequenceTime - outStartTime`을 바로 프레임으로 쓰는 방식 금지.
   - **이유**: 비디오 세그먼트는 타임라인 전체의 절단선이므로, 다른 비디오 트랙(V1 등)에 컷이 있으면 V2의 통 조정 레이어가 잘리지 않았음에도 세그먼트가 분할되어 효과가 중간에 강제 리셋되는 치명적 버그를 유발함.

4. **진단 로그에 불필요한 조건문(`ownerNodeID != 0`)을 걸어 출력을 차단하는 행위 금지**:
   - 조정 레이어에서는 `ownerNodeID`가 `0`이거나 노드 구조가 다름.
   - 로그 코드에 `ownerNodeID != 0`을 걸면 파일이 0바이트로 생성되어 닫히므로, 실측 기회를 스스로 날려버림. 로그는 항상 무조건 찍히도록 방어적으로 작성할 것.

---

## 5. [검증 완료 및 영구 보존] 클립 분할 시작점(0프레임) 통합 아키텍처

> [!IMPORTANT]
> **검증 완료 (2026-09-19)**: 일반 비디오 클립뿐만 아니라 조정 레이어에서도 칼날(Razor)로 분할했을 때 분할된 조각의 시작점에서 정확하게 0프레임부터 효과가 시작되도록 하는 **통합 InPoint 아키텍처**가 최종 검증되었습니다. 향후 어떠한 작업에서도 이 타이밍 파이프라인을 훼손하거나 임의 변경하지 마십시오.

### 1) 기술적 배경 및 규명된 사실
* **CPU 렌더링**: `in_data->effect_ref`를 통해 `PF_UtilitySuite::GetTrackItemStart` 한 줄로 호스트가 클립 시작점을 돌려줌.
* **Metal GPU 렌더링 (`PrGPUFilterBase`)**:
  * 호스트가 `effect_ref`를 제공하지 않고 `mNodeID`, `mTimelineID`, `inSequenceTime`, `inClipTime`만 전달함.
  * **일반 비디오 클립**: `AcquireOperatorOwnerNodeID(mNodeID, &ownerNodeID)`가 성공하며, `ownerNodeID`의 직속 자식에 `RenderableNodeMediaImpl`이 존재함.
  * **조정 레이어 (Adjustment Layer)**: `AcquireOperatorOwnerNodeID`가 항상 `0`을 반환함!

### 2) 통합 InPoint 아키텍처 구조 (ImpactFX 바이너리 100% 동일 구현)
Premiere Pro 내부에서 일반 비디오 클립과 조정 레이어는 모두 분할 지점의 인포인트를 **`MediaNode::InPointMediaTimeAsTicks`**라는 동일한 프로퍼티에 저장합니다:

```text
[일반 비디오 클립 (ownerNodeID != 0)]
ownerNodeID (RenderableNodeClipImpl)
└── 자식 노드 (RenderableNodeMediaImpl)
    └── MediaNode::InPointMediaTimeAsTicks

[조정 레이어 (ownerNodeID == 0)]
AcquireNodeForTime(inSequenceTime)
└── segNodeID (RenderableNodeCompositorImpl)
    └── Layer[0] (RenderableNode_AdjustmentImpl)
        ├── LayerSubIn[0] (RenderableNodeCompositorImpl)  ← 🚨 아래 깔린 V1 배경 영상 (탐색 제외 필수!)
        ├── LayerSubIn[1] (RenderableNodeClipImpl)
        └── LayerSubIn[2] (RenderableNodeMediaImpl)       ← 🎯 조정 레이어 자신의 미디어 노드!
            └── MediaNode::InPointMediaTimeAsTicks
```

### 3) 핵심 구현 규칙 (ImpactFX 역순 탐색 기법)
1. **조정 레이어 탐색 시 역순 순회 필수**:
   - `Layer[0]` (`RenderableNode_AdjustmentImpl`)의 서브 입력을 순회할 때, 반드시 **마지막 인덱스(`subCount - 1`)부터 0번으로 역순 순회**해야 함.
   - `0번` 서브 입력은 항상 아래 비디오 트랙(컴포지터)이므로, 순방향으로 탐색하면 배경 영상의 거대한 InPoint를 오탐하여 시간 계산이 음수로 실패함.
   - 역순으로 순회하면 맨 마지막에 위치한 조정 레이어 자체의 `RenderableNodeMediaImpl`을 오탐 없이 즉시 획득함.
2. **통합 시간 계산 공식**:
   $$\text{elapsedTicks} = \text{inClipTime} - \text{InPointMediaTimeAsTicks}$$
   $$\text{currentFrame} = \frac{\text{elapsedTicks}}{\text{ticksPerFrame}}$$
   - 분할 지점(In-point)에서는 $\text{inClipTime} = \text{InPointMediaTimeAsTicks}$ 이므로 **정확하게 0프레임** 도출.

---

## 6. [지속 수정 및 의사결정 기록 (Decision & Change Log)]

모든 에이전트는 타이밍 로직 및 파이프라인 수정 시 아래 로그에 작업 내역, 결과, 교훈을 반드시 기록해야 합니다.

### [2026-09-25] 현재 UI 및 CPU 픽셀 형식 정합성
- Transform 최상단 그룹 배치를 정상 사양으로 확정하고, 과거 최하단 고정 규칙을 폐기.
- MacBook에는 macOS용 SDK, Windows에는 Windows용 SDK를 두는 개발 환경을 명시. macOS 배포 대상은 Apple Silicon.
- Premiere CPU 렌더링은 등록 형식인 `BGRA_4444_32f` / `VUYA_4444_32f`를 입력·출력에서 확인하고, 채널당 float 및 픽셀당 16바이트로 처리. AE ARGB 픽셀 구조로 해석하거나 8비트로 반올림하지 않음.
- CPU float 보간·블러는 HDR/음수 채널과 알파를 보존하며, 이미지 밖 샘플은 GPU와 동일하게 투명 처리. 기존 시간 계산과 GPU 경로는 변경하지 않음.
- 당시 Windows GPU 및 Metal GPU 모두 좌우 분할 판정에 `GetDefaultPresets`를 사용했음. 위치·배율은 현재 파라미터를 읽으므로, 이를 모든 변환 값이 기본 프리셋으로 고정되는 문제와 혼동하지 말 것. 사용자는 Windows의 설정 프리셋 동작을 확인했지만 기본 테이블 참조가 남긴 잠재적인 불일치는 별도로 수정해야 했음.

### [2026-09-25] GPU 좌우 분할 모드 명시적 저장
- CPU UI에서 사용자 프리셋으로 Start/End 위치·배율을 판정하고, 결과를 숨김 정수 파라미터 `AT_START_MASK_MODE` / `AT_END_MASK_MODE`에 저장. GPU 렌더러는 이 값을 사용하므로 사용자 프리셋 좌표가 기본값과 달라도 모드가 유지됨.
- 새 파라미터가 아직 없는 구버전 저장 프로젝트에서는 End의 `Preset Code`로 모드를 우선 판정하고, 나머지는 기존 기본 프리셋 비교를 임시 호환 경로로 사용. 구버전에서 사용자 수정 프리셋으로 만든 Start 좌우 모드까지 완전히 복원하려면 GPU가 Arbitrary Data를 안전하게 읽는 방법을 실측 검증하거나 프로젝트를 사용자 변경 이벤트로 다시 저장해야 함. UI 업데이트 콜백에서는 Adobe SDK가 값 변경 플래그를 금지하므로 마이그레이션 값을 쓰지 않음.
- macOS arm64 빌드로 문법·링크 확인. Premiere 호스트 동작 및 Windows GPU 빌드는 해당 환경에서 별도 검증 필요.

### [2026-09-19 15:30]
- **작업 내용**: Film Impact 디스어셈블리 분석 후 `EffectNode::RuntimeInstanceID` 및 세그먼트 매칭 코드 구현 시도.
- **결과**: **실패**. 조정 레이어가 여전히 원본 시작점에서 시작함.
- **실패 원인 분석**:
  1. `mNodeID`에 `EffectNode::RuntimeInstanceID` 키가 없어 ID가 `0`으로 조회됨.
  2. 세그먼트 트리 매칭이 `0`과 비교하여 전부 실패하고 fallback으로 떨어짐.
  3. 로그 코드에 `ownerNodeID != 0` 검사가 있어 조정 레이어 렌더 시 로그가 0바이트로 닫힘.
- **교훈**: 가설 기반 코딩 금지. 실측 로그 우선 원칙 확립.

### [2026-09-19 15:40] (결정적 돌파구: 전수 실측 로그 확보)
- **실측 결과**:
  1. `AcquireOperatorOwnerNodeID result: ownerNodeID=0` 확인. 조정 레이어는 `ownerNodeID`가 없음을 규명.
  2. 세그먼트 노드 하위 `Layer[0]` (`RenderableNode_AdjustmentImpl`) -> `LayerSubIn[2]` (`RenderableNodeMediaImpl`)에 `MediaNode::InPointMediaTimeAsTicks`가 실제로 존재함을 100% 실측 확인.

### [2026-09-19 15:45]
- **작업 내용**: 재귀 탐색(`FindInPointTicksInHierarchy`)으로 `MediaNode::InPointMediaTimeAsTicks`를 조회하도록 구현.
- **결과**: 일반 비디오 정상, **조정 레이어 실패**.
- **원인**: DFS 깊이 우선 탐색이 `0번` 서브 입력인 `LayerSubIn[0]`(V1 배경 영상 컴포지터)으로 먼저 들어가 배경 영상의 수조 단위 InPoint를 가져와 음수 에러 발생.

### [2026-09-19 15:55 ~ 16:10] (최종 해결 및 사용자 검증 완료)
- **작업 내용**:
  - `FindAdjustmentLayerInPoint` 전용 헬퍼 구현: ImpactFX 바이너리(`RecursiveFindMediaNode`, `0x23128`)와 100% 동일하게 서브 입력을 **마지막 인덱스부터 역순(`subCount - 1` -> `0`)으로 탐색**하여 0번 배경 컴포지터를 원천 배제하고 직속 `MediaNode`(`LayerSubIn[2]`)를 정확히 타겟팅.
  - `inClipTime - InPointMediaTimeAsTicks` 공식을 일반 비디오와 조정 레이어 양쪽에 동일 적용.
- **검증 결과**:
  - **사용자 검증 완료**: 일반 비디오 클립 및 조정 레이어 모두 칼날로 분할된 지점에서 **정확히 0프레임부터 효과 시작 확인 ("문제 해결 됐어")**.
- **최종 상태**: **해결 완료 및 아키텍처 영구 보존**.

---

## 7. Windows 포팅 및 설치 파일 제작 가이드라인 (Windows 에이전트 필독)

> [!IMPORTANT]
> **Windows 개발 환경 안내**: 본 프로젝트는 macOS(Apple Silicon / Metal)에서 완벽히 검증 및 첫 배포(v0.1.0)를 완료한 상태입니다. Windows 데스크톱에서 NVIDIA(CUDA) 및 AMD(OpenCL) GPU 가속을 완성하고 Windows 전용 설치 파일(`.exe`)을 제작하기 위한 지침입니다.

### 1) 필수 개발 환경 및 준비 사항
1. **Visual Studio 2022**:
   - 워크로드: **C++를 사용한 데스크톱 개발** 필수 설치.
2. **NVIDIA CUDA Toolkit (12.x)**:
   - 설치 시 Visual Studio와의 빌드 커스터마이징(Build Customizations)이 자동 연동됨.
3. **Windows용 Adobe SDK**:
   - `Premiere Pro 26.0 C++ SDK (Windows)`
   - `Adobe After Effects SDK 26.5 (Windows)`
   - *주의*: 저장소에는 라이선스 보호를 위해 SDK가 제외(`.gitignore`)되어 있으므로 프로젝트 루트의 `local_sdk/` 폴더 안에 배치해야 함.
4. **Inno Setup 6 (설치 프로그램 제작 도구)**:
   - 공식 사이트(jrsoftware.org)에서 무료 다운로드 설치.

---

### 2) Visual Studio 프로젝트 구성 팁 (Fast-Track)
* **빈 프로젝트를 처음부터 만들지 말 것**:
  - Windows SDK 내의 **`Premiere Pro 26.0 C++ SDK/Examples/Projects/GPUVideoFilter/Vignette/Win/Vignette.vcxproj`** (또는 `SDK_ProcAmp.vcxproj`)를 복사하여 프로젝트 템플릿으로 사용할 것.
  - 이 프로젝트 파일에는 이미 **CUDA 빌드 규칙(CUDA 12.x.props)**, Premiere Pro MPE 헤더 인클루드 경로, 라이브러리 링크 및 리소스 컴파일러(`.rc`) 설정이 완벽하게 갖추어져 있음.
* **출력 바이너리 파일명**:
  - Windows 환경의 Adobe 플러그인은 DLL 바이너리이며 확장자만 `.aex`임: **`AutoTransform.aex`**

---

### 3) GPU 파이프라인 포팅 핵심 규칙 (Never Repeat)

1. **타이밍 및 세그먼트 탐색 로직 100% 무결성 유지**:
   - `FindAdjustmentLayerInPoint`, `ExtractFromAdjustmentNode`, `FindInPointTicksInHierarchy` 등 `AGENT.md 5장`에 명시된 **통합 InPoint 탐색 아키텍처는 단 1글자도 변경하지 말고 공통으로 사용할 것**.
   - `currentFrame`, `duration`, 셔터각 서브샘플 적분(`subSamples`), 화면 분할 경계(`cropLeft`, `cropRight`) 계산은 모든 플랫폼이 동일하게 공유함.

2. **NVIDIA (CUDA) 파이프라인 사양**:
   - 프레임워크: `PrGPUDeviceFramework_CUDA`
   - 커널 파일: `AutoTransform.cu`
   - 정밀도: FP32(`float4`) 및 FP16(`half4`, `#include <cuda_fp16.h>`, `__half2float`, `__float2half_rn`) 지원.
   - **In-place 원본 버퍼 오염 방지**: Premiere Pro의 출력 버퍼는 단일 공간이므로, 원본 버퍼를 직접 읽으면서 쓰면 픽셀 왜곡 발생. 필터 인스턴스 멤버(`void* mCUDATempBuffer`)로 임시 디바이스 버퍼를 캐싱하고, `cudaMemcpyAsync`로 복사 후 커널 실행 필수! (매 프레임 `cudaMalloc` 금지, 해상도 변경 시에만 재할당)

3. **AMD / Intel (OpenCL) 파이프라인 사양**:
   - 프레임워크: `PrGPUDeviceFramework_OpenCL`
   - 런타임 JIT 컴파일: 외부 파일 로드 실패 방지를 위해 OpenCL 커널 소스를 C++ 원시 문자열 리터럴(`R"===( ... )==="`)로 임베딩하여 `clCreateProgramWithSource` + `clBuildProgram` + `clCreateKernel` 수행.
   - 최초 1회만 컴파일하도록 `cl_kernel sOpenCLKernelCache[kMaxDevices]` 캐시 유지.
   - 정밀도: OpenCL 1.1+ 표준 내장 함수인 `vload_half4`, `vstore_half4_rtz`를 사용하여 하드웨어 익스텐션 종속성 없이 안전하게 지원.
   - In-place 복사: `clEnqueueCopyBuffer`를 통한 임시 버퍼(`mCLTempBuffer`) 백업 후 실행.

---

### 4) Inno Setup을 이용한 Windows 설치 프로그램 제작 스크립트 규격

* Windows에서 빌드된 `AutoTransform.aex`를 일반 사용자에게 배포하기 위해 Inno Setup 스크립트(`installer_win.iss`)를 작성하여 컴파일합니다.
* **설치 대상 공식 경로**: `C:\Program Files\Adobe\Common\Plug-ins\7.0\MediaCore\`

```ini
[Setup]
AppName=MasterDuel Transform
AppVersion=0.1.0
AppPublisher=참혈
AppPublisherURL=https://www.youtube.com/@참혈
AppSupportURL=https://github.com/Chamhyul/Masterduel-Transform
DefaultDirName={commonpf}\Adobe\Common\Plug-ins\7.0\MediaCore
DisableDirPage=yes
OutputBaseFilename=MasterDuel Transform v0.1.0 (Windows)
OutputDir=.
Compression=lzma2/ultra64
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64

[Files]
Source: "AutoTransform.aex"; DestDir: "{app}"; Flags: ignoreversion

[Messages]
WelcomeLabel1=MasterDuel Transform v0.1.0 설치를 시작합니다.
WelcomeLabel2=Adobe Premiere Pro용 키프레임 없는 자동 트랜스폼 플러그인입니다.%n%n설치를 진행하시면 Adobe 공용 플러그인 폴더에 자동으로 등록됩니다.
```

* 산출물: **`MasterDuel Transform v0.1.0 (Windows).exe`**

---

### 5) GitHub Releases 배포 동기화
* Windows 설치 프로그램 생성이 완료되면 GitHub CLI를 통해 기존 v0.1.0 릴리즈에 에셋을 추가 업로드합니다:
  ```bash
  gh release upload v0.1.0 "MasterDuel Transform v0.1.0 (Windows).exe"
  ```
* 릴리즈 제목 및 노트를 `MasterDuel Transform v0.1.0 (macOS 및 Windows)`로 갱신하여 멀티 플랫폼 배포를 완성합니다.







### [2026-09-25] 뒤쪽 전환에서 효과 재시작 — 진단 단계
- 사용자 요구: 비디오/조정 레이어 모두 클립 시작에서 효과 시작. 시작 전환이 있으면 전환 시작에서 효과 시작. 끝 전환은 기존 효과 시간에 영향을 주지 않아야 함.
- 사용자가 끝 전환에서 효과가 재시작하는 현상을 보고함. 원인은 아직 로그로 확정하지 않음.
- `AT_TIMING_DIAGNOSTICS=1 bash AutoTransform/Mac/build.sh`로 Metal 진단 빌드 생성. 기본 빌드는 로그 비활성화.
- 로그: `/tmp/masterduel-timing-<Premiere 프로세스 ID>.log`. 효과 ID, 입력/오퍼레이터 노드 구조, 선택 레이어, InPoint, 전환 보정, 캐시, 최종 프레임을 기록. ownerNodeID가 0이어도 기록함.
- 파일당 32 MiB에서 기록 중단. 프레임별 트리 탐색은 깊이 8 및 노드 128개로 제한. 진단 빌드에서는 성능 저하가 있을 수 있음.
- 이번 단계는 로깅만 추가하며 타이밍 선택/계산은 변경하지 않음. 재현 로그 확인 후 원인 수정 진행.

### [2026-09-25] 진단 V1 분석 및 V2 식별 정보 보강
- 실측 로그 `masterduel-timing-94859.log`: render 567까지 frame=106, 다음 시퀀스 프레임의 render 568/569에서 서로 다른 effect=7778/7781이 모두 transition input index=1을 선택하고 frame=0으로 계산됨. 이 구간의 head/cacheHead는 0.
- 노드 ID는 같은 구조를 재조회해도 달라짐. 현재 효과 ID와 트리의 오퍼레이터 ID가 같을 것이라 가정해 수정하지 말 것.
- V2는 GetNodeInfo의 해시 및 IterateNodeProperties가 실제 반환한 속성 목록을 기록. 시간/해시/인스턴스 관련 값만 제한적으로 출력하며 파일명, 클립명, opaque data 값은 기록하지 않음.
- V2 역시 진단 전용. 해시가 효과 소속을 유일하게 식별하는지 미확인이고, 타이밍 선택/계산은 변경하지 않음.

### [2026-09-25] 끝 전환 재시작 수정 — Mac 검증 빌드 V3
- V2 실측: 현재 효과 66660은 전환 입력 0, 효과 66668은 입력 1 소속. 기존 코드는 둘 다 입력 1을 선택. 노드 핸들은 재조회 시 바뀌지만 RuntimeInstanceID 및 효과 해시는 연결됨.
- 조정 레이어 직속 Clip의 오퍼레이터에서 현재 효과 RuntimeInstanceID를 확인한 경우에만 해당 레이어 선택. 배경 컴포지터 내부의 효과를 소속으로 오인하지 않도록 직속 Clip만 검사.
- 전환 입력 0은 해당 끝 전환으로부터 시작 보정을 유도하지 않음. 입력 1에만 기존 시작 전환 보정을 적용. 근거 없는 전환 길이 절반 보조 계산 제거.
- 시작 전환 역탐색에도 동일한 소속 조건 적용. 이전 캐시를 읽어 재사용하지 않고 현재 시작 전환을 재조회하여 변경/삭제 후 이전 값이 남지 않도록 함.
- 실제 C++ 선택 함수를 SDK 모의 호스트에서 V2 로그로 재생: 조정 레이어 374건의 InPoint 소속 선택, 미일치 식별값 거부, 노드 해제 균형 통과. 문제 render 39는 107프레임, render 40은 0프레임 확인. AddressSanitizer/UBSan 적용.
- Windows 코드는 아직 변경하지 않음. Mac 호스트에서 사용자 재현 검증 후 이식. V3도 진단 로그 유지; 실사용 해결 확정 전.

### [2026-09-25] v0.1.3 Mac 배포 빌드
- 사용자 실사용 확인: 시작 전환은 전환 시작에서 효과 시작, 끝 전환은 기존 진행을 유지.
- V3에서 효과 소속 판정과 시작 전환 역탐색을 보존하고 진단 로그/트리 전수 탐색 코드를 제거. 버전/패키지 메타데이터를 0.1.3으로 동기화.
- Windows 소스의 타이밍 수정 및 Windows용 설치 파일 빌드는 별도 Windows 환경에서 검증 필요. macOS에서는 MSVC/CUDA/Windows Adobe SDK 기반 `.aex`와 Inno Setup `.exe`를 생성할 수 없음.

### [2026-09-27] Intel Mac용 범용 빌드 및 Metal 렌더 준비
- 사용자 요청에 따라 PiPL에 `CodeMacIntel64`를 추가하고 macOS 빌드에서 arm64/x86_64 바이너리를 각각 링크한 뒤 `lipo`로 결합. 설치 패키지는 양쪽 아키텍처를 요구하며 Intel 설치 제한을 제거.
- Metal 렌더 스레드 그룹 높이를 장치별 `maxTotalThreadsPerThreadgroup`에 맞추고, 픽셀 형식·행 간격과 필수 GPU 리소스의 실패를 확인. 기존 InPoint, 효과 소속, 전환 시간 계산 및 파라미터 Disk ID는 변경하지 않음.
- 제공된 macOS SDK로 두 아키텍처 컴파일·링크, PiPL의 `ma64`/`mi64`, arm64 및 Rosetta x86_64 CPU 픽셀 테스트와 임시 패키지의 범용 바이너리 포함을 확인. 현재 개발 환경에는 Metal 오프라인 컴파일러와 Intel Mac Premiere 호스트가 없어 실제 Intel Metal/CPU 렌더 검증은 남아 있음. 배포 버전 갱신 및 정식 지원 표기는 호스트 검증 후 수행.
