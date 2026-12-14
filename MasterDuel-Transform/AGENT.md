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
    Mode Offset            3.0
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
Buttons
    Duration Scale [x0.5] [x0.75] [x1.0] [x1.5] [x2.0]  ← 그리드 상단
Fast Code (Mode, Preset)
Move Mode
```

### 플랫폼별 SDK 환경

- MacBook 개발 환경에는 **macOS용 Adobe SDK**가 있고, Windows 개발 환경에는 **Windows용 Adobe SDK**가 있습니다. 현재 운영체제용 SDK로 빌드하며, 다른 플랫폼 SDK가 없다는 이유로 환경이 불완전하다고 판단하지 마십시오.
- SDK는 Git에 포함하지 않고 작업공간 루트의 `../local_sdk/`에 둡니다. 이 문서의 빌드·테스트 명령은 `MasterDuel-Transform/`에서 실행합니다.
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

추가된 파라미터는 기존 파라미터 뒤에만 붙입니다. `START_MASK_MODE_DISK_ID = 33`, `END_MASK_MODE_DISK_ID = 34`이며 값 `0/1/2`는 각각 전체/X1(`<`)/X2(`>`), `3`은 구버전 프로젝트에서 아직 동기화되지 않은 상태입니다. 기존 Disk ID는 재배열하지 마십시오. 내부 인덱스도 원칙적으로 유지하되, 2026-10-02 사용자가 명시적으로 요청한 Mode Offset의 Transform 그룹 이동은 예외입니다. 이 이동은 해당 중간 구간의 enum/등록 순서를 함께 변경하며, 기존 Disk ID와 Bottom Controls 인덱스 24~30은 유지합니다. `PRESET_INPUT_DISK_ID = 35`는 끝에 추가된 UI 전용 Point입니다. 기존 숫자형 Preset Code(Disk ID 28)는 숨김으로 유지하며 타입을 바꾸지 않습니다. 기존 Move Mode(Disk ID 18)는 숨김 저장값으로 유지하고, 끝에 추가된 UI 전용 체크박스(Disk ID 36)와 연결하여 Move Mode를 최하단에 표시합니다.

---

### Duration Scale 저장 및 UI 규칙
- `AT_DURATION_SCALE`은 기존 파라미터 뒤에 추가한 숨김 정수값이며 Disk ID는 `37`입니다. 값 `0/1/2/3/4`는 각각 `x1.0/x0.5/x2.0/x0.75/x1.5`입니다. 기존 저장값의 의미는 유지합니다. 구버전 누락값과 유효하지 않은 선택값은 `x1.0`으로 해석합니다.
- 그리드 커스텀 UI 상단에 `Duration Scale [x0.5] [x0.75] [x1.0] [x1.5] [x2.0]`를 그립니다. 배타 선택이며 다시 클릭해도 해제하지 않습니다. 배율 버튼을 그리드의 3~7열에 맞추고, 그리드와 10px 간격을 둡니다. 공간 확보를 위해 적용 프레임 숫자 표시는 제거합니다.
- 기준 Duration을 변경하지 않고 효과 인스턴스의 배율만 저장합니다. UI/CPU/Metal/Windows GPU는 `ATTiming::EffectiveFrames`로 같은 반올림·최소 1프레임 계산을 사용합니다. 기존 클립 시작점·전환 탐색 로직은 유지합니다.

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

### [2026-12-14] 수동 좌표의 분할 모드 이동
- Fast Code의 X만 변경하면 수동 End도 현재 End Scale, Mode Offset, 클립 너비에 따라 가로로 이동합니다. 기존 모드의 이동량을 빼고 새 모드의 이동량을 더합니다. 한쪽 이동량을 먼저 고정소수점으로 반올림해 좌우 전환 시 오차가 누적되지 않게 합니다. Start, End Y, 배율은 유지합니다.
- 기존 코드에서 수동 좌표 이동 테스트 실패를 확인했습니다. 수정 후 콜백·CPU 테스트, ASan/UBSan, macOS 범용 빌드와 서명 검증을 통과했습니다. Premiere 실사용은 미검증입니다.

### [2026-10-02] beta.5 Fast Code 반올림 및 UI 배치 변경
- 사용자 명시 승인에 따라 X/Y를 반올림한 뒤 X 0~2, Y 0~35 범위를 검사. 유효한 명령 실행 뒤 X는 정수 모드, Y는 0으로 정규화하며, 동일 모드의 대기 입력도 소수 표시를 정리. 범위 밖 입력은 실행하지 않음.
- 입력란 표시는 `Fast Code (Mode, Preset)`. `Modifier Offset Multiplier`를 `Mode Offset`으로 바꾸고 Transform 그룹 마지막으로 이동. 등록 순서와 enum을 함께 변경했으며 Disk ID 31과 나머지 기존 Disk ID는 보존. Bottom Controls 인덱스 24~30 및 Move Mode 최하단 유지. GPU는 공통 enum을 사용.
- 소수 반올림 경계, X=2 실측값 재생, 반복 Y 입력, 모드 변경, UI 등록명/순서/Disk ID 및 기존 CPU 렌더 회귀 테스트 통과. AddressSanitizer/UBSan 통과. 실제 Premiere에서 UI 배치 및 기존 프로젝트 불러오기는 재시험 필요.
- arm64/x86_64 범용 빌드 후 ad-hoc 서명하여 `macOS_MD_Transform.v0.1.4-beta.5.pkg` 생성. 패키지 버전·표시명·서명·원본/페이로드 해시 및 재설치 설정 검증 완료.
- macOS beta.5 버전/번들/PiPL/설치 안내 동기화. 진단 로그는 `/tmp/MDTransform-PresetInput-beta5.log`. 설치·커밋·푸시는 수행하지 않음.

### [2026-10-02] beta.4 실제 로그 기반 X=2 입력 거부 수정
- beta.3 실측 로그에서 Y 수정 시 X=1의 raw 값은 65280(0.99609375), X=2는 130560(1.9921875)로 전달됨. X=2는 정수와의 차이가 정확히 1/128이므로 기존 검사 `difference >= 1/128`에서 거부되었고 Y가 0으로 복원됨. 실제 `rejected-x` 기록으로 원인 확인.
- 허용 오차의 경계값을 포함(`difference > 1/128`일 때만 거부)하도록 수정. 허용 범위 자체는 확대하지 않음. 실제 raw X/Y와 inputW/inputH=0 조건, Move Mode On/Off 및 반복 Y 입력을 콜백 회귀 테스트에 재생. 경계값 바로 바깥의 입력은 계속 거부하는 검사 추가.
- beta.4 버전/번들/설치 안내/PiPL 동기화. 진단 로그는 `/tmp/MDTransform-PresetInput-beta4.log`. 실제 호스트에서 수정 버전의 결과 확인은 재시험 필요.
- 검증: 실측 raw 값과 해상도 조건을 재생한 콜백 회귀 및 기존 CPU 렌더 테스트, AddressSanitizer/UBSan 통과. arm64/x86_64 범용 빌드 후 ad-hoc 서명하여 `macOS_MD_Transform.v0.1.4-beta.4.pkg` 생성. 패키지 내 버전(0.1.4b4), 서명, 양쪽 아키텍처, 진단 코드 및 원본 파일 해시 일치 확인. 설치·커밋·푸시는 수행하지 않음.

### [2026-10-02] beta.3 입력 검증 보완 및 Move Mode 위치 수정
- beta.2 실제 호스트 사용자 보고: Move Mode는 맨 아래여야 하며, X가 0이 아닐 때 Y를 바꿔도 화면이 이동하지 않음. 추가 답변으로 이 경우에도 Y가 0으로 돌아감을 확인. 입력 취소인지 실제 적용/렌더 문제인지는 아직 로그로 확인되지 않음.
- 기존 Move Mode 인덱스/Disk ID를 보존하며 숨기고, 새 UI 전용 체크박스(Disk ID 36)를 마지막에 추가하여 저장값과 동기화. 표시 순서는 Buttons → Preset Input → Move Mode, 기존 행 수 유지.
- Point 명령값의 비트 단위 정수 일치 검사를, 정수에서 1/128 미만인 미세 차이를 허용하는 검사로 보완. 큰 소수값과 범위 밖 숫자는 계속 거부. X가 비영일 때 Y 변경을 정밀도 오차로 취소하는 경로를 회귀 테스트로 검증하며, 이 오차가 실제 호스트 증상의 원인인지는 미확정.
- beta.3 진단 로그를 `/tmp/MDTransform-PresetInput-beta3.log`에 기록(macOS). 입력 콜백의 실제 raw X/Y, 해석값, 적용/거부/내부 이벤트 결정, 모드·End 좌표·배율 기록. 렌더 프레임 로그 없음. SDK 모의 호스트 테스트는 로그 파일 기록을 비활성화.
- 검증: 마지막 표시 행의 Move Mode 등록/저장값 연결, 비영 X 선택 후 정밀도 오차를 포함한 Y 입력, 기존 회귀/CPU 렌더 테스트 및 AddressSanitizer/UBSan 통과. arm64/x86_64 beta.3 빌드 후 ad-hoc 서명하여 `macOS_MD_Transform.v0.1.4-beta.3.pkg` 생성. 패키지 내 버전(0.1.4b3), 진단 코드, 서명, 아키텍처 및 빌드 원본과 파일 일치 확인. 실제 사용자 호스트의 원인·해결 확인은 재시험 로그를 기다림.

### [2026-10-02] 좌표형 프리셋 입력 시험 구현
- 사용자가 파일 수정·시험 빌드 진행을 승인. 기존 숫자형 Preset Code는 숨김으로 보존하고, 마지막에 UI 전용 Point `Preset Input (X mode / Y preset)`을 추가. 기존 파라미터 인덱스/Disk ID 유지; 보이는 행 수 유지. 인덱스 보존 때문에 입력란은 Move Mode 아래에 배치.
- X=0/1/2는 End 모드, Y=1~35는 프리셋 실행 명령. 사용자 값 변경 콜백에서 실행한 뒤 Y=0으로 초기화. X 변경만으로는 Move Mode의 End→Start 복사를 하지 않음. Custom 위치는 모드 변경 시 좌표·배율 유지.
- Point는 `PF_PUI_STD_CONTROL_ONLY`이므로 값 변경 플래그 없이 `PF_UpdateParamUI`로 갱신. X의 영속 상태는 기존 End Mask Mode, 명시적 프리셋 식별은 기존 숨김 코드로 유지. UI 갱신은 실행 명령을 발생시키지 않으며 저장된 변환·모드를 수정하지 않음.
- `downsample_x/y`는 사용자 변경 콜백에서 유효하지 않으므로 입력 숫자에 배율 보정을 하지 않음. 실제 Premiere의 Point 값 전달 및 UI 초기화 동작은 별도 호스트 검증이 필요함. 렌더링·타이밍 파이프라인은 수정하지 않음.


- 검증: 실제 ParamsSetup/사용자 변경/UI 갱신 콜백을 호출하는 모의 호스트 테스트, 반복 Y 입력·모드 단독 변경·동시 입력·동기/지연 후속 이벤트·중복 좌표 프리셋·구버전 코드 UI 복원·인스턴스 분리 및 기존 CPU 렌더 테스트 통과. AddressSanitizer/UBSan 검사 통과. arm64/x86_64 시험 빌드 성공 (`build/preset-input-validation/AutoTransform.plugin`). 설치·패키징·커밋·푸시 및 Premiere/Windows 실제 호스트 검증은 수행하지 않음.

### [2026-10-02] macOS 0.1.4-beta.2 시험 패키지
- 사용자 요청으로 좌표형 입력 UI 시험 패키지 `macOS_MD_Transform.v0.1.4-beta.2.pkg` 생성. macOS About·설치 안내·패키지 파일명을 beta.2로 동기화. macOS Stage=BETA, Build=2, PiPL=41986, 번들 CFBundleVersion=0.1.4b2; Windows 버전은 기존 값 유지.
- `build/beta.2`에서 arm64/x86_64 범용 빌드 후 번들을 ad-hoc 서명. 기존 0.1.4 설치를 교체하도록 FORCE_REINSTALL=1로 패키징.
- 패키지 전체를 풀어 버전, 새 Point UI 문자열, 양쪽 아키텍처, 번들 서명, 빌드 원본과 패키지 내부 모든 파일 해시 일치, upgrade-bundle 및 비활성 버전 비교 설정을 확인. 설치 및 Premiere 실제 호스트 검증·커밋·푸시는 수행하지 않음.

### [2026-09-29] 좌우 분할 모드와 좌표 분리
- Start/End의 분할 모드는 숨김 `AT_START_MASK_MODE` / `AT_END_MASK_MODE`를 기준으로 유지. Position·Scale·오프셋 직접 편집 및 프리셋 테이블 편집으로 모드를 재판정하지 않음. 좌표 버튼 또는 유효한 Preset Code의 명시적 선택에서만 End 모드를 변경하며 Move Mode에서는 End 모드를 Start에 함께 복사.
- UI의 프리셋 번호 매칭은 저장된 모드 안에서만 수행. 오프셋 1.8에서 우측 13번과 좌측 12번의 좌표가 같아도 모드·버튼·코드가 바뀌지 않음. Custom 위치에서도 좌우 모드의 색상 표시를 유지.
- CPU, Metal, Windows GPU 모두 같은 저장 모드 해석을 사용. 구버전 미동기화 값 `3`은 End의 유효한 Preset Code로 복원하고, 명시적 기록이 없는 Start는 전체 화면으로 취급. 기존 좌표 비교 호환 경로는 제거하므로 해당 구버전 Start 분할은 사용자가 버튼으로 다시 지정해야 함. 이미 저장된 유효한 모드는 그대로 유지.
- `PF_Cmd_UPDATE_PARAMS_UI`에서는 Preset Code 값을 변경하지 않음. 직접 편집의 사용자 변경 이벤트에서 현재 모드에 맞는 코드만 동기화. 프로그램이 갱신한 코드의 후속 이벤트는 현재 End와 일치하면 중복 적용하지 않음.
- 회귀 테스트: `bash tests/run-preset-tests.sh` (macOS SDK 필요). 실제 버튼 클릭·파라미터 변경 콜백, 오프셋 충돌 및 0, 4K/FHD/1/4 해상도, 수동 위치·배율 편집, Custom 모드 표시, Move Mode 복사 및 코드 이벤트 재진입을 검증.
- 검증 결과: 콜백 회귀 테스트와 기존 CPU 렌더 테스트 통과, macOS arm64/x86_64 범용 빌드 성공. 타이밍·변환 계산은 이전 소스와 동일함을 확인. Premiere 실제 호스트 및 Windows 빌드는 별도 검증 필요.

### [2026-09-29] macOS 0.1.4 prelease02 패키지
- 사용자 지정 표기 `prelease02`를 파일명·설치 안내·About에 반영. macOS `BUILD_VERSION=2`, PiPL 버전 `40962`를 일치시킴. 번들 및 pkg 숫자 버전은 `0.1.4`.
- 좌우 모드 수정이 포함된 arm64/x86_64 범용 플러그인으로 `macOS_MD_Transform.v0.1.4-prelease02.pkg` 생성. 기존 0.1.4 설치를 교체하도록 `FORCE_REINSTALL=1`로 패키징.
- pkg 전체를 풀어 설치 안내의 버전, 두 아키텍처, 구성 파일과 실행 파일의 빌드 원본 일치, 버전 비교 목록이 비어 있고 upgrade 대상 번들이 포함된 설치 메타데이터를 확인. 패키지 생성만 수행하며 실제 설치 및 배포는 별도 작업.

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
   - *주의*: 저장소에는 라이선스 보호를 위해 SDK가 제외(`.gitignore`)되어 있으므로 작업공간 루트의 `local_sdk/` 폴더(이 프로젝트 기준 `../local_sdk/`) 안에 배치해야 함.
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

### [2026-10-08] Duration Scale 파일 수정
- 사용자 승인으로 그리드 상단에 배타 배율 버튼 3개 및 적용 프레임 숫자를 추가. 기준 Duration 입력값을 유지하며 숨김 Disk ID 37에 효과 인스턴스별 배율 저장.
- 공통 계산을 UI·CPU·Metal·Windows GPU에 연결. 그리드 UI 높이를 22px 늘리고 기존 그리드 그리기·클릭 좌표를 함께 이동. 기존 파라미터 인덱스/Disk ID 및 Arbitrary 데이터 형식 유지.
- 콜백 회귀 및 기존 CPU 렌더 테스트, AddressSanitizer/UBSan 통과. 배타 선택/동일 버튼 재클릭/인스턴스 분리/기준값 보존/그리드 클릭 이동/등록 및 반올림 경계를 확인. macOS arm64/x86_64 범용 컴파일·링크 통과 (`/private/tmp/md-duration-scale-validation/AutoTransform.plugin`). Metal 오프라인 컴파일러가 없어 기존 런타임 컴파일 경로로 빌드. 실제 Premiere 배치·저장/재열기·실행 취소 및 GPU 렌더와 Windows 빌드는 별도 확인 필요. 설치·커밋·푸시는 수행하지 않음.

### [2026-10-08] Duration Scale 5버튼 및 간격 변경
- 사용자 요청으로 x0.75/x1.5 추가, 기존 저장 배율 0/1/2 보존 및 3/4 확장. 240px 영역 내 5개 버튼을 배치하고 적용 프레임 숫자 표시 제거. 그리드와의 세로 간격을 2px에서 10px로 확대.
- 콜백 회귀·기존 CPU 렌더 테스트 및 macOS arm64/x86_64 컴파일·링크 통과. 서명 후 공용 MediaCore 폴더에 재설치하고 설치본 파일 일치·서명 검증 완료. 실제 Premiere의 배치 및 GPU 렌더는 재실행 후 확인 필요. 커밋·푸시 없음.

### [2026-10-08] macOS 0.1.4 정식 pkg 빌드
- 사용자 지정 정식 버전으로 macOS About/번들/PiPL/설치 안내·파일명을 0.1.4로 동기화. macOS Stage=RELEASE, Build=1, PiPL=42497, CFBundleVersion=0.1.4. Windows 버전은 유지.
- macOS 빌드는 임시 입력 진단 로그를 기본 비활성화하며 `AT_PRESET_DIAGNOSTICS=1`일 때만 포함. 공통 효과 계산·UI는 5버튼 검증본 유지.
- 콜백 회귀/CPU 렌더 테스트 통과. arm64/x86_64 범용 빌드 및 ad-hoc 서명 후 `FORCE_REINSTALL=1`로 `releases/macOS_MD_Transform.v0.1.4.pkg` 생성. 동일 버전 시험판 교체 설정 및 MediaCore 설치 위치 확인.
- 패키징 중 xattr 제거 권한 경고가 있었으나 pkg 전체 추출 후 빌드 원본과 모든 번들 파일 해시 일치, 서명·아키텍처·PiPL·번들 버전·설치 안내·라이선스·진단 로그 경로 제외 확인. pkg 자체는 Apple Installer 서명 없음. 크기 89179 bytes, SHA256 `f5328780757d1eed27b356a63d1bac2a71eefd4babf22694dbe7fe3ad4181529`.
- 사용자 확인: 새로 적용한 효과의 5개 배율 선택 및 적용 정상. 미배포 3버튼 시험 효과의 선택 문제는 별도 호환 보완하지 않기로 결정. 실제 Intel Mac 렌더·Windows 빌드·정식 pkg 설치는 이번 단계에서 미검증. 정식 설치·릴리스 업로드·커밋·푸시는 수행하지 않음.

### [2026-10-08] Duration Scale의 그리드 열 정렬
- 사용자 승인으로 배율 5개 버튼을 그리드 3~7열의 왼쪽/오른쪽 경계에 맞춤. 그리기와 클릭 판정이 기존 그리드 colW와 2px 열 간격을 사용하며, 세로 간격 10px 유지.
- 기존 콜백/CPU 렌더 회귀 및 macOS 범용 빌드 통과. 0.1.4 정식 pkg 재생성 후 전체 페이로드 파일 일치·플러그인 서명 검증 완료. 실제 Premiere 배치 확인 및 설치·업로드·커밋·푸시는 수행하지 않음. 최신 pkg SHA256 `efdea1fd56ef07636163efae14f398c82f502a0d343a4d360a009a75b0a42611`.

### [2026-10-08] 커밋 전 최종 정식 표기 검증
- About 설명 문자열의 잔여 beta.5 표기를 0.1.4로 수정. 정식 pkg 재빌드 후 바이너리의 beta.5 및 진단 로그 경로 제외, 전체 페이로드 파일 해시 일치·플러그인 서명·번들 버전 검증 완료. 최신 pkg SHA256 `07975dd8795e91d7f22bc13221c100f4aa1bf30c44a5f2b64f94fb491c909713`.
