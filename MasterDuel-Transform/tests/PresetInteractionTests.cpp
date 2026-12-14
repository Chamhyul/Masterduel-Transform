// macOS SDK integration test: exercise the actual UI callbacks with host suites
// stubbed out. Compile as Objective-C++ with the same SDK include paths as build.sh.
#define AT_DISABLE_PRESET_DIAGNOSTICS
#include "../AutoTransform/AutoTransform.cpp"

#include <cassert>
#include <cstring>
#include <iostream>
#include <cstdlib>
#include <vector>
#include <limits>

void AT_StartUpdateCheck(int, int, int) {}
bool AT_IsUpdateAvailable() { return false; }
void AT_OpenLatestReleasePage() {}

static int uiUpdates = 0;
static void (*uiEcho)(PF_ProgPtr, PF_ParamIndex) = nullptr;
static PF_Err UpdateUI(PF_ProgPtr effect, PF_ParamIndex index, const PF_ParamDef*)
{
    ++uiUpdates;
    if (uiEcho) uiEcho(effect, index);
    return PF_Err_NONE;
}
static PF_Err Invalidate(const PF_ContextH, const PF_Rect*) { return PF_Err_NONE; }
static PF_ParamUtilsSuite3 paramSuite = {};
static PFAppSuite4 appSuite = {};
static SPErr Acquire(const char* name, int32, const void** suite)
{
    if (std::strcmp(name, kPFParamUtilsSuite) == 0) *suite = &paramSuite;
    else if (std::strcmp(name, kPFAppSuite) == 0) *suite = &appSuite;
    else { assert(false && "unexpected host suite"); return -1; }
    return 0;
}
static SPErr Release(const char*, int32) { return 0; }

static std::vector<PF_ParamDef> registeredParams;
static PF_Err AddParam(PF_ProgPtr, PF_ParamIndex index, PF_ParamDef* def)
{
    assert(index == -1);
    registeredParams.push_back(*def);
    return PF_Err_NONE;
}
static PF_Err RegisterUI(PF_ProgPtr, PF_CustomUIInfo*) { return PF_Err_NONE; }
static PF_Handle TestNewHandle(A_u_longlong size)
{
    PF_Handle handle = reinterpret_cast<PF_Handle>(std::malloc(sizeof(void*)));
    if (handle) *handle = static_cast<char*>(std::calloc(1, static_cast<size_t>(size)));
    return handle;
}
static void* TestLockHandle(PF_Handle handle) { return *handle; }
static void TestUnlockHandle(PF_Handle) {}
static void TestDisposeHandle(PF_Handle handle) { std::free(*handle); std::free(handle); }

struct Fixture
{
    PF_ParamDef values[AT_NUM_PARAMS] = {};
    PF_ParamDef* params[AT_NUM_PARAMS] = {};
    SPBasicSuite basic = {};
    PF_InData in = {};
    PF_OutData out = {};

    explicit Fixture(int width = 3840)
    {
        for (int i = 0; i < AT_NUM_PARAMS; ++i) params[i] = &values[i];
        basic.AcquireSuite = Acquire;
        basic.ReleaseSuite = Release;
        in.pica_basicP = &basic;
        in.effect_ref = reinterpret_cast<PF_ProgPtr>(this);
        in.width = values[AT_INPUT].u.ld.width = width;
        in.height = values[AT_INPUT].u.ld.height = width * 2160 / 3840;
        values[AT_START_POSITION].u.td.x_value = FLOAT2FIX(width / 2.0);
        values[AT_START_POSITION].u.td.y_value = FLOAT2FIX(in.height / 2.0);
        values[AT_END_POSITION].u.td = values[AT_START_POSITION].u.td;
        values[AT_START_SCALE].u.fs_d.value = 100;
        values[AT_END_SCALE].u.fs_d.value = 100;
        values[AT_MODIFIER_OFFSET_MULT].u.fs_d.value = 1.8;
        values[AT_START_MASK_MODE].u.sd.value = 3;
        values[AT_END_MASK_MODE].u.sd.value = 3;
        s_activeModifier = 0;
    }

    void Change(int index)
    {
        PF_UserChangedParamExtra extra = {};
        extra.param_index = index;
        assert(UserChangedParam(&in, &out, params, nullptr, &extra) == PF_Err_NONE);
    }

    void Code(int code)
    {
        values[AT_PRESET_CODE].u.sd.value = code;
        Change(AT_PRESET_CODE);
    }

    void Input(double mode, double preset)
    {
        values[AT_PRESET_INPUT].u.td.x_value = FLOAT2FIX(mode);
        values[AT_PRESET_INPUT].u.td.y_value = FLOAT2FIX(preset);
        Change(AT_PRESET_INPUT);
    }

    void Click(int row, int column)
    {
        PF_EventExtra extra = {};
        extra.effect_win.area = PF_EA_CONTROL;
        extra.effect_win.index = AT_GRID_UI;
        extra.effect_win.current_frame.right = 240;
        extra.effect_win.current_frame.bottom = UI_GRID_HEIGHT;
        const double cellWidth = (240.0 - 6.0 - 12.0) / 7.0;
        extra.u.do_click.screen_point.h = static_cast<A_short>(3 + column * (cellWidth + 2) + cellWidth / 2);
        extra.u.do_click.screen_point.v = static_cast<A_short>(3 + UI_DURATION_ROW_HEIGHT + row * 22 + 10);
        assert(DoClick(&in, &out, params, nullptr, &extra) == PF_Err_NONE);
    }

    UIStateInfo State() { return GetUIStateInfo(params, &in); }

    void ExpectEnd(int preset, PresetModifier mode)
    {
        const UIStateInfo state = State();
        assert(state.endPresetId == preset);
        assert(state.endMod == mode);
        assert(GetMaskMode(params, AT_END_MASK_MODE) == mode);
    }
};

int main()
{
    paramSuite.PF_UpdateParamUI = UpdateUI;
    appSuite.PF_InvalidateRect = Invalidate;

    // Fractional results are rounded once and use at least one frame.
    assert(ATTiming::EffectiveFrames(15, 1) == 8);
    assert(ATTiming::EffectiveFrames(1, 1) == 1);
    assert(ATTiming::EffectiveFrames(15, 0) == 15);
    assert(ATTiming::EffectiveFrames(15, 2) == 30);
    assert(ATTiming::EffectiveFrames(10, 3) == 8);
    assert(ATTiming::EffectiveFrames(15, 4) == 23);
    assert(ATTiming::EffectiveFrames(9999, 2) == 19998);
    assert(ATTiming::EffectiveFrames(15, -1) == 15);
    assert(ATTiming::EffectiveFrames(15, 99) == 15);
    assert(ATTiming::EffectiveFrames(std::numeric_limits<double>::quiet_NaN(), 0) == 10);
    {
        Fixture first, second;
        first.values[AT_DURATION].u.fs_d.value = 15;
        second.values[AT_DURATION].u.fs_d.value = 10;
        auto clickScale = [&](int column) {
            PF_EventExtra extra = {};
            extra.effect_win.area = PF_EA_CONTROL;
            extra.effect_win.index = AT_GRID_UI;
            extra.effect_win.current_frame.right = UI_GRID_WIDTH;
            extra.effect_win.current_frame.bottom = UI_GRID_HEIGHT;
            const auto rect = DurationButtonRect(3, 3, (UI_GRID_WIDTH - 6.0f - 12.0f) / 7.0f, column);
            extra.u.do_click.screen_point.h = static_cast<A_short>(rect.left + rect.width / 2);
            extra.u.do_click.screen_point.v = 13;
            first.values[AT_DURATION_SCALE].uu.change_flags = 0;
            first.out.out_flags = 0;
            assert(DoClick(&first.in, &first.out, first.params, nullptr, &extra) == PF_Err_NONE);
            assert(extra.evt_out_flags & PF_EO_HANDLED_EVENT);
        };
        clickScale(0);
        assert(first.values[AT_DURATION_SCALE].u.sd.value == 1);
        assert(first.values[AT_DURATION_SCALE].uu.change_flags & PF_ChangeFlag_CHANGED_VALUE);
        assert(first.out.out_flags & PF_OutFlag_FORCE_RERENDER);
        assert(first.values[AT_DURATION].u.fs_d.value == 15);
        assert(second.values[AT_DURATION_SCALE].u.sd.value == 0);
        assert(first.State().endPresetId == 18);
        clickScale(0); // Active selection cannot be cleared.
        assert(first.values[AT_DURATION_SCALE].u.sd.value == 1);
        assert(first.values[AT_DURATION_SCALE].uu.change_flags == 0);
        clickScale(1);
        assert(first.values[AT_DURATION_SCALE].u.sd.value == 3);
        clickScale(3);
        assert(first.values[AT_DURATION_SCALE].u.sd.value == 4);
        clickScale(4);
        assert(first.values[AT_DURATION_SCALE].u.sd.value == 2);
        clickScale(2);
        assert(first.values[AT_DURATION_SCALE].u.sd.value == 0);
        first.Change(AT_DURATION);
        assert(first.out.out_flags & PF_OutFlag_REFRESH_UI);
        assert(first.values[AT_DURATION].u.fs_d.value == 15);
        first.Click(2, 3); // Grid hit areas shifted by the new header.
        assert(first.State().endPresetId == 12);
        assert(first.values[AT_DURATION_SCALE].u.sd.value == 0);
    }

    // Exercise actual parameter registration: one visible row replaces the old
    // slider. Disk IDs and bottom-control indices remain stable.
    {
        Fixture f;
        PF_UtilCallbacks utilities = {};
        utilities.host_new_handle = TestNewHandle;
        utilities.host_lock_handle = TestLockHandle;
        utilities.host_unlock_handle = TestUnlockHandle;
        utilities.host_dispose_handle = TestDisposeHandle;
        f.in.utils = &utilities;
        f.in.inter.add_param = AddParam;
        f.in.inter.register_ui = RegisterUI;
        registeredParams.assign(1, {}); // Host-provided input layer, index 0
        assert(ParamsSetup(&f.in, &f.out, f.params, nullptr) == PF_Err_NONE);
        assert(registeredParams.size() == AT_NUM_PARAMS);
        assert(f.out.num_params == AT_NUM_PARAMS);
        const auto& old = registeredParams[AT_PRESET_CODE];
        const auto& input = registeredParams[AT_PRESET_INPUT];
        assert(old.param_type == PF_Param_SLIDER && old.uu.id == PRESET_CODE_DISK_ID);
        assert(old.ui_flags & PF_PUI_INVISIBLE);
        assert(input.param_type == PF_Param_POINT && input.uu.id == PRESET_INPUT_DISK_ID);
        assert(input.ui_flags & PF_PUI_STD_CONTROL_ONLY);
        assert(!(input.ui_flags & PF_PUI_INVISIBLE));
        assert(input.flags & PF_ParamFlag_SUPERVISE);
        assert(input.flags & PF_ParamFlag_CANNOT_TIME_VARY);
        const auto& moveUI = registeredParams[AT_MOVE_MODE_UI];
        assert(registeredParams[AT_MOVE_MODE].ui_flags & PF_PUI_INVISIBLE);
        assert(registeredParams[AT_MOVE_MODE].uu.id == MOVE_MODE_DISK_ID);
        assert(moveUI.param_type == PF_Param_CHECKBOX && moveUI.uu.id == MOVE_MODE_UI_DISK_ID);
        assert(moveUI.ui_flags & PF_PUI_STD_CONTROL_ONLY);
        assert(!(moveUI.ui_flags & PF_PUI_INVISIBLE));
        assert(AT_MOVE_MODE_UI == 30); // Last visible parameter; appended state is hidden
        const auto& scale = registeredParams[AT_DURATION_SCALE];
        assert(scale.param_type == PF_Param_SLIDER && scale.uu.id == 37);
        assert(scale.ui_flags & PF_PUI_INVISIBLE);
        assert(!(scale.ui_flags & PF_PUI_STD_CONTROL_ONLY));
        assert(scale.flags & PF_ParamFlag_CANNOT_TIME_VARY);
        assert(scale.u.sd.dephault == 0);
        assert(scale.u.sd.valid_max == 4);
        const auto lastButton = DurationButtonRect(3, 3, (UI_GRID_WIDTH - 6.0f - 12.0f) / 7.0f, 4);
        assert(std::abs(lastButton.left + lastButton.width - (UI_GRID_WIDTH - 3)) < 0.001f);
        assert(UI_DURATION_ROW_HEIGHT - lastButton.height == 10);
        assert(registeredParams[AT_DURATION].flags & PF_ParamFlag_SUPERVISE);
        assert(registeredParams[AT_GRID_UI].ui_height == UI_GRID_HEIGHT);

        assert(std::string(input.PF_DEF_NAME) == "Fast Code (Mode, Preset)");
        const auto& offset = registeredParams[AT_MODIFIER_OFFSET_MULT];
        assert(std::string(offset.PF_DEF_NAME) == "Mode Offset");
        assert(offset.param_type == PF_Param_FLOAT_SLIDER && offset.uu.id == MODIFIER_OFFSET_MULT_DISK_ID);
        assert(AT_MODIFIER_OFFSET_MULT == AT_END_SCALE + 1);
        assert(AT_GROUP_TRANSFORM_END == AT_MODIFIER_OFFSET_MULT + 1);
        assert(registeredParams[AT_GROUP_TRANSFORM_END].uu.id == GROUP_TRANSFORM_END_DISK_ID);
        assert(registeredParams[AT_DURATION].uu.id == DURATION_DISK_ID);
        assert(registeredParams[AT_EDITOR_SCALE].uu.id == EDITOR_SCALE_DISK_ID);

        assert(input.u.td.x_dephault == 0 && input.u.td.y_dephault == 0);
        TestDisposeHandle(registeredParams[AT_GRID_UI].u.arb_d.dephault);
        registeredParams.clear();
    }

    // The reported collision, additional collisions, zero offset, and preview
    // resolutions must preserve the actual button selection and Preset Code.
    for (int width : {3840, 1920, 960})
    {
        for (double offset : {0.0, 1.8, 3.0, 3.6})
        {
            Fixture f(width);
            f.values[AT_MODIFIER_OFFSET_MULT].u.fs_d.value = offset;
            f.Click(3, 5); // >
            f.Click(2, 4); // 13
            f.ExpectEnd(13, PresetModifier::X2);
            assert(f.values[AT_PRESET_CODE].u.sd.value == 213);
            const int before = uiUpdates;
            assert(UpdateParamsUI(&f.in, &f.out, f.params, nullptr) == PF_Err_NONE);
            assert(uiUpdates == before + 2); // Point and bottom checkbox are UI-only
            for (int i = 0; i < AT_NUM_PARAMS; ++i) f.values[i].uu.change_flags = 0;
            f.Change(AT_PRESET_INPUT); // Echo from UI refresh must do nothing
            for (int i = 0; i < AT_NUM_PARAMS; ++i) assert(f.values[i].uu.change_flags == 0);
            f.ExpectEnd(13, PresetModifier::X2);
            assert(f.values[AT_PRESET_CODE].u.sd.value == 213);
        }
    }

    // Exhaust every default button in each explicit mode across offset changes.
    for (double offset : {0.0, 1.8, 3.0, 3.6, 10.0})
    {
        for (int mode : {0, 1, 2})
        {
            for (int id = 1; id <= AT_NUM_PRESETS; ++id)
            {
                Fixture f;
                f.values[AT_MODIFIER_OFFSET_MULT].u.fs_d.value = offset;
                const int code = ATPreset::EncodeCode({id, static_cast<PresetModifier>(mode)});
                f.Code(code);
                f.ExpectEnd(id, static_cast<PresetModifier>(mode));
                assert(f.values[AT_PRESET_CODE].u.sd.value == code);
            }
        }
    }

    // Arriving at a half-mode coordinate manually must leave both ends full.
    {
        Fixture f;
        for (int position : {AT_START_POSITION, AT_END_POSITION})
        {
            f.values[position].u.td.x_value = FLOAT2FIX(1470);
            f.values[position].u.td.y_value = FLOAT2FIX(2060);
            const int scale = position == AT_START_POSITION ? AT_START_SCALE : AT_END_SCALE;
            f.values[scale].u.fs_d.value = 250;
            f.Change(position);
            f.Change(scale);
            assert(GetMaskMode(f.params, AT_START_MASK_MODE) == PresetModifier::None);
            assert(GetMaskMode(f.params, AT_END_MASK_MODE) == PresetModifier::None);
        }
        f.ExpectEnd(0, PresetModifier::None);
    }

    // Custom coordinates and scales retain each independently selected mode,
    // keep the modifier colored, and carry the mode through Move Mode.
    for (int mode : {1, 2})
    {
        Fixture f;
        f.Code(ATPreset::EncodeCode({13, static_cast<PresetModifier>(mode)}));
        f.values[AT_END_POSITION].u.td.x_value = FLOAT2FIX(1234);
        f.values[AT_END_POSITION].u.td.y_value = FLOAT2FIX(987);
        f.Change(AT_END_POSITION);
        f.values[AT_END_SCALE].u.fs_d.value = 173;
        f.Change(AT_END_SCALE);
        f.ExpectEnd(0, static_cast<PresetModifier>(mode));
        assert(f.values[AT_PRESET_CODE].u.sd.value == 0);
        assert(GetModifierButtonColorState(mode, f.State()) == ButtonColorState::EndGreen);
        f.values[AT_MODIFIER_OFFSET_MULT].u.fs_d.value = 3.6;
        f.Change(AT_MODIFIER_OFFSET_MULT);
        f.ExpectEnd(0, static_cast<PresetModifier>(mode));
        f.values[AT_MOVE_MODE].u.bd.value = 1;
        f.Code(118); // Explicit full-frame button, copying old End to Start
        assert(GetMaskMode(f.params, AT_START_MASK_MODE) == static_cast<PresetModifier>(mode));
        f.ExpectEnd(18, PresetModifier::None);
        const auto startX = f.values[AT_START_POSITION].u.td.x_value;
        f.Change(AT_PRESET_CODE); // Programmatic-code echo must not recopy End
        assert(f.values[AT_START_POSITION].u.td.x_value == startX);
        f.values[AT_START_POSITION].u.td.x_value = FLOAT2FIX(900);
        f.Change(AT_START_POSITION);
        f.values[AT_START_SCALE].u.fs_d.value = 111;
        f.Change(AT_START_SCALE);
        assert(f.State().startMod == static_cast<PresetModifier>(mode));
    }

    // Button-driven Move Mode also copies masks, independent of collisions.
    {
        Fixture f;
        f.Click(3, 5);
        f.Click(2, 4);
        f.values[AT_MOVE_MODE].u.bd.value = 1;
        f.Click(2, 3); // 12, full frame
        assert(f.State().startPresetId == 13);
        assert(f.State().startMod == PresetModifier::X2);
        f.ExpectEnd(12, PresetModifier::None);
    }

    // Equal custom coordinates with different masks are a partial overlap.
    {
        Fixture f;
        f.values[AT_START_MASK_MODE].u.sd.value = 1;
        f.values[AT_END_MASK_MODE].u.sd.value = 2;
        f.values[AT_START_POSITION].u.td.x_value = FLOAT2FIX(1234);
        f.values[AT_START_POSITION].u.td.y_value = FLOAT2FIX(987);
        f.values[AT_END_POSITION].u.td = f.values[AT_START_POSITION].u.td;
        assert(GetCustomButtonColorState(f.State()) == ButtonColorState::CustomBlue);
    }

    // Stored modes override codes; only unresolved legacy End uses its code.
    assert(ATPreset::ResolveMaskMode(0, 213) == PresetModifier::None);
    assert(ATPreset::ResolveMaskMode(1, 213) == PresetModifier::X1);
    assert(ATPreset::ResolveMaskMode(2, 12) == PresetModifier::X2);
    assert(ATPreset::ResolveMaskMode(3) == PresetModifier::None);
    assert(ATPreset::ResolveMaskMode(3, 213) == PresetModifier::X2);
    {
        Fixture f;
        f.values[AT_PRESET_CODE].u.sd.value = 213;
        f.Change(AT_END_POSITION); // Legacy code survives normalization before becoming Custom
        f.ExpectEnd(0, PresetModifier::X2);
        assert(f.values[AT_END_MASK_MODE].u.sd.value == 2);
        assert(f.values[AT_PRESET_CODE].u.sd.value == 0);
    }
    static_assert(AT_PRESET_CODE == 25 && AT_MOVE_MODE == 26 && AT_END_MASK_MODE == 28,
        "Existing GPU parameter indices must not change");
    static_assert(PRESET_CODE_DISK_ID == 28 && PRESET_INPUT_DISK_ID == 35,
        "Point control needs a new disk ID, not a change to the old slider type");

    // Every command can be repeated, and mode-only changes never advance Start.
    // Non-unity downsample values must not be used to rescale UI command numbers.
    for (int width : {3840, 1920, 960})
    for (int divisor : {1, 2, 4})
    for (double offset : {0.0, 1.8, 3.0})
    for (int id = 1; id <= AT_NUM_PRESETS; ++id)
    {
        Fixture f(width);
        f.in.downsample_x.num = f.in.downsample_y.num = 1;
        f.in.downsample_x.den = f.in.downsample_y.den = divisor;
        f.values[AT_MODIFIER_OFFSET_MULT].u.fs_d.value = offset;
        f.values[AT_MOVE_MODE].u.bd.value = 1;
        for (int mode : {0, 1, 2})
        {
            f.Input(mode, id);
            f.ExpectEnd(id, static_cast<PresetModifier>(mode));
            assert(f.values[AT_PRESET_INPUT].u.td.x_value == FLOAT2FIX(mode));
            assert(f.values[AT_PRESET_INPUT].u.td.y_value == 0);
            const auto end = f.values[AT_END_POSITION].u.td;
            const auto endScale = f.values[AT_END_SCALE].u.fs_d.value;
            // Repeat must actually execute Move Mode, even for identical End.
            f.values[AT_START_POSITION].u.td.x_value = FLOAT2FIX(-123);
            f.Input(mode, id);
            assert(f.values[AT_START_POSITION].u.td.x_value == end.x_value);
            assert(f.values[AT_START_POSITION].u.td.y_value == end.y_value);
            assert(f.values[AT_START_SCALE].u.fs_d.value == endScale);
            assert(GetMaskMode(f.params, AT_START_MASK_MODE) == static_cast<PresetModifier>(mode));
            const auto start = f.values[AT_START_POSITION].u.td;
            for (int next : {2, 1, 0, 2, 0, mode})
            {
                f.Input(next, 0);
                f.ExpectEnd(id, static_cast<PresetModifier>(next));
                assert(f.values[AT_START_POSITION].u.td.x_value == start.x_value);
                assert(f.values[AT_START_POSITION].u.td.y_value == start.y_value);
            }
            // Simulate delayed callbacks from point reset and legacy code sync.
            f.values[AT_START_POSITION].u.td.x_value = FLOAT2FIX(-456);
            f.Change(AT_PRESET_INPUT);
            f.Change(AT_PRESET_CODE);
            assert(f.values[AT_START_POSITION].u.td.x_value == FLOAT2FIX(-456));
        }
    }

    // Legacy saved code restores UI mode without mutating saved parameters.
    for (int code : {23, 123, 223, 0})
    {
        Fixture f;
        f.values[AT_PRESET_CODE].u.sd.value = code;
        const PF_Fixed oldPosition = f.values[AT_END_POSITION].u.td.x_value;
        assert(UpdateParamsUI(&f.in, &f.out, f.params, nullptr) == PF_Err_NONE);
        assert(f.values[AT_PRESET_INPUT].u.td.x_value == FLOAT2FIX(static_cast<int>(ATPreset::DecodeCode(code).modifier)));
        assert(f.values[AT_PRESET_INPUT].u.td.y_value == 0);
        assert(f.values[AT_END_MASK_MODE].u.sd.value == 3);
        assert(f.values[AT_PRESET_CODE].u.sd.value == code);
        assert(f.values[AT_END_POSITION].u.td.x_value == oldPosition);
        for (int i = 0; i < AT_NUM_PARAMS; ++i) assert(f.values[i].uu.change_flags == 0);
    }

    // Quantization through percentage-style Point representations must not
    // reject nonzero modes or preset numbers. This models representational
    // error, not an observation of a real Premiere callback.
    for (int width : {1920, 3840, 7680, 16384})
    for (int mode : {1, 2})
    for (int id = 1; id <= AT_NUM_PRESETS; ++id)
    {
        Fixture f(width);
        f.Input(mode, 0); // User selects nonzero X, then edits only Y.
        const double x = FIX_2_FLOAT(FLOAT2FIX(100.0 * mode / width)) * width / 100.0;
        const double y = FIX_2_FLOAT(FLOAT2FIX(100.0 * id / f.in.height)) * f.in.height / 100.0;
        f.Input(x, y);
        f.ExpectEnd(id, static_cast<PresetModifier>(mode));
        assert(f.values[AT_PRESET_INPUT].u.td.x_value == FLOAT2FIX(mode));
        assert(f.values[AT_PRESET_INPUT].u.td.y_value == 0);
    }
    {
        int decoded = -1;
        assert(ATPreset::DecodeCommandInteger(1.0001, 2, decoded) && decoded == 1);
        assert(ATPreset::DecodeCommandInteger(1.9999, 2, decoded) && decoded == 2);
        assert(ATPreset::DecodeCommandInteger(1.5, 2, decoded) && decoded == 2);
        assert(ATPreset::DecodeCommandInteger(1.01, 2, decoded) && decoded == 1);
        assert(!ATPreset::DecodeCommandInteger(3, 2, decoded));
        assert(!ATPreset::DecodeCommandInteger(36, 35, decoded));
        assert(!ATPreset::DecodeCommandInteger(std::numeric_limits<double>::quiet_NaN(), 2, decoded));
    }

    // Replay beta.3 native-host values: X=1 returns as 65280/65536;
    // X=2 returns as 130560/65536, exactly at the former rejection boundary.
    for (int mode : {1, 2})
    for (int id : {11, 23, 27, 29, 30})
    for (bool move : {false, true})
    {
        Fixture f(3840);
        f.values[AT_INPUT].u.ld.width = f.values[AT_INPUT].u.ld.height = 0;
        // Native logs have inputW=inputH=0; use the callback's 3840x2160 size.
        f.values[AT_MOVE_MODE].u.bd.value = move;
        f.Input(mode, 30);
        const auto previousEnd = f.values[AT_END_POSITION].u.td;
        const auto previousStart = f.values[AT_START_POSITION].u.td;
        f.values[AT_PRESET_INPUT].u.td.x_value = mode == 1 ? 65280 : 130560;
        f.values[AT_PRESET_INPUT].u.td.y_value = FLOAT2FIX(id);
        f.Change(AT_PRESET_INPUT);
        f.ExpectEnd(id, static_cast<PresetModifier>(mode));
        assert(f.values[AT_PRESET_INPUT].u.td.x_value == FLOAT2FIX(mode));
        assert(f.values[AT_PRESET_INPUT].u.td.y_value == 0);
        assert(f.values[AT_START_POSITION].u.td.x_value ==
            (move ? previousEnd.x_value : previousStart.x_value));
        const auto end = f.values[AT_END_POSITION].u.td;
        f.values[AT_START_POSITION].u.td.x_value = FLOAT2FIX(-123);
        f.values[AT_PRESET_INPUT].u.td.x_value = mode == 1 ? 65280 : 130560;
        f.values[AT_PRESET_INPUT].u.td.y_value = FLOAT2FIX(id);
        f.Change(AT_PRESET_INPUT);
        f.ExpectEnd(id, static_cast<PresetModifier>(mode));
        assert(f.values[AT_START_POSITION].u.td.x_value == (move ? end.x_value : FLOAT2FIX(-123)));
    }
    {
        int decoded = -1;
        assert(ATPreset::DecodeCommandInteger(130560.0 / 65536.0, 2, decoded) && decoded == 2);
        assert(ATPreset::DecodeCommandInteger(131584.0 / 65536.0, 2, decoded) && decoded == 2);
        assert(ATPreset::DecodeCommandInteger(130559.0 / 65536.0, 2, decoded) && decoded == 2);
        assert(ATPreset::DecodeCommandInteger(131585.0 / 65536.0, 2, decoded) && decoded == 2);
        assert(ATPreset::DecodeCommandInteger(1.99, 2, decoded) && decoded == 2);
    }

    // Fractional commands round once; normalization preserves mode and resets Y.
    for (auto command : {std::pair<double,double>{0.49,23.49}, {0.5,23.5}, {1.49,34.5}, {1.5,34.49}, {2.49,35.49}})
    {
        Fixture f;
        const int mode = static_cast<int>(std::round(command.first));
        const int id = static_cast<int>(std::round(command.second));
        f.Input(command.first, command.second);
        f.ExpectEnd(id, static_cast<PresetModifier>(mode));
        assert(f.values[AT_PRESET_INPUT].u.td.x_value == FLOAT2FIX(mode));
        assert(f.values[AT_PRESET_INPUT].u.td.y_value == 0);
    }
    {
        int decoded = -1;
        assert(ATPreset::DecodeCommandInteger(-0.49, 2, decoded) && decoded == 0);
        assert(!ATPreset::DecodeCommandInteger(-0.5, 2, decoded));
        assert(!ATPreset::DecodeCommandInteger(2.5, 2, decoded));
        assert(!ATPreset::DecodeCommandInteger(35.5, 35, decoded));
        assert(!ATPreset::DecodeCommandInteger(std::numeric_limits<double>::infinity(), 2, decoded));
    }

    // An idle command in the same rounded mode also normalizes the UI.
    {
        Fixture f;
        f.Input(2, 23);
        const auto end = f.values[AT_END_POSITION].u.td;
        f.Input(1.99, 0.49);
        assert(f.values[AT_PRESET_INPUT].u.td.x_value == FLOAT2FIX(2));
        assert(f.values[AT_PRESET_INPUT].u.td.y_value == 0);
        assert(f.values[AT_END_POSITION].u.td.x_value == end.x_value);
    }

    // Bottom checkbox proxies the original saved value without applying a preset.
    {
        Fixture f;
        f.Input(2, 23);
        const auto start = f.values[AT_START_POSITION].u.td;
        const auto end = f.values[AT_END_POSITION].u.td;
        f.values[AT_MOVE_MODE_UI].u.bd.value = 1;
        f.Change(AT_MOVE_MODE_UI);
        assert(f.values[AT_MOVE_MODE].u.bd.value == 1);
        assert(f.values[AT_MOVE_MODE].uu.change_flags & PF_ChangeFlag_CHANGED_VALUE);
        assert(f.values[AT_MOVE_MODE_UI].uu.change_flags == 0);
        assert(f.values[AT_START_POSITION].u.td.x_value == start.x_value);
        assert(f.values[AT_END_POSITION].u.td.x_value == end.x_value);
        f.Input(2, 12);
        assert(f.values[AT_START_POSITION].u.td.x_value == end.x_value);
        // Saved old-project state repopulates the bottom checkbox on UI refresh.
        f.values[AT_MOVE_MODE].u.bd.value = 0;
        UpdateParamsUI(&f.in, &f.out, f.params, nullptr);
        assert(f.values[AT_MOVE_MODE_UI].u.bd.value == 0);
        f.Change(AT_MOVE_MODE_UI); // Reset echo does not toggle persistent state.
        assert(f.values[AT_MOVE_MODE].u.bd.value == 0);
        f.values[AT_MOVE_MODE_UI].u.bd.value = 1;
        uiEcho = [](PF_ProgPtr effect, PF_ParamIndex index) {
            reinterpret_cast<Fixture*>(effect)->Change(index);
        };
        f.Change(AT_MOVE_MODE_UI);
        assert(f.values[AT_MOVE_MODE].u.bd.value == 1);
        uiEcho = nullptr;
    }

    // Custom End uses the same width-scaled offset as a preset. Repeated mode
    // changes must return to the exact original fixed-point coordinate.
    for (int width : {3840, 1920, 960})
    for (double offset : {0.0, 1.8, 3.0, 10.0})
    {
        Fixture f(width);
        f.values[AT_MOVE_MODE].u.bd.value = 1;
        f.values[AT_MODIFIER_OFFSET_MULT].u.fs_d.value = offset;
        auto& end = f.values[AT_END_POSITION];
        end.u.td.x_value = FLOAT2FIX(122.125);
        end.u.td.y_value = FLOAT2FIX(987.25);
        f.Change(AT_END_POSITION);
        f.values[AT_END_SCALE].u.fs_d.value = 173;
        f.Change(AT_END_SCALE);
        const auto origin = end.u.td;
        const auto start = f.values[AT_START_POSITION].u.td;
        const PF_Fixed shift = FLOAT2FIX(173.0 * offset * width / 3840.0);
        for (int mode : {1, 1, 2, 0, 2, 1, 0})
        {
            const auto previousX = end.u.td.x_value;
            end.uu.change_flags = 0;
            f.Input(mode, 0);
            f.ExpectEnd(0, static_cast<PresetModifier>(mode));
            const auto expectedX = origin.x_value + (mode == 1 ? -shift : mode == 2 ? shift : 0);
            assert(end.u.td.x_value == expectedX);
            assert(bool(end.uu.change_flags & PF_ChangeFlag_CHANGED_VALUE) == (expectedX != previousX));
            assert(end.u.td.y_value == origin.y_value);
            assert(f.values[AT_END_SCALE].u.fs_d.value == 173);
            assert(f.values[AT_START_POSITION].u.td.x_value == start.x_value);
            assert(f.values[AT_START_POSITION].u.td.y_value == start.y_value);
            assert(f.values[AT_START_SCALE].u.fs_d.value == 100);
            assert(GetMaskMode(f.params, AT_START_MASK_MODE) == PresetModifier::None);
        }
    }

    // Large shifts must not wrap the signed 16.16 coordinate to the opposite side.
    for (int mode : {1, 2})
    {
        Fixture f(7680);
        f.values[AT_MODIFIER_OFFSET_MULT].u.fs_d.value = 10;
        f.values[AT_END_SCALE].u.fs_d.value = 1000;
        f.values[AT_END_POSITION].u.td.x_value = FLOAT2FIX(mode == 1 ? -20000.0 : 20000.0);
        f.Change(AT_END_POSITION);
        f.Input(mode, 0);
        const auto limit = mode == 1 ? std::numeric_limits<PF_Fixed>::min() : std::numeric_limits<PF_Fixed>::max();
        assert(f.values[AT_END_POSITION].u.td.x_value == limit);
    }

    // A manual edit in right mode is already in screen coordinates.
    {
        Fixture f;
        f.Input(2, 23);
        f.values[AT_END_POSITION].u.td.x_value = FLOAT2FIX(1234);
        f.Change(AT_END_POSITION);
        f.values[AT_END_SCALE].u.fs_d.value = 173;
        f.Change(AT_END_SCALE);
        f.Input(1, 0);
        f.ExpectEnd(0, PresetModifier::X1);
        const auto leftX = FLOAT2FIX(1234) - 2 * FLOAT2FIX(173.0 * 1.8);
        assert(f.values[AT_END_POSITION].u.td.x_value == leftX);
        assert(f.values[AT_END_SCALE].u.fs_d.value == 173);
        for (auto bad : {std::pair<double,double>{3,23}, {-1,23}, {2.5,23}, {1,36}, {1,-1}, {1,35.5}})
        {
            f.Input(bad.first, bad.second);
            f.ExpectEnd(0, PresetModifier::X1);
            assert(f.values[AT_PRESET_INPUT].u.td.x_value == FLOAT2FIX(1));
            assert(f.values[AT_PRESET_INPUT].u.td.y_value == 0);
            assert(f.values[AT_END_POSITION].u.td.x_value == leftX);
        }
        // A new preset command replaces the custom transform in the chosen mode.
        f.Input(1, 23);
        f.ExpectEnd(23, PresetModifier::X1);
    }

    // Synchronous host echoes must not re-enter execution or copy End twice.
    {
        Fixture f;
        f.Input(0, 18);
        f.values[AT_MOVE_MODE].u.bd.value = 1;
        const auto before = f.values[AT_END_POSITION].u.td;
        uiEcho = [](PF_ProgPtr effect, PF_ParamIndex index) {
            reinterpret_cast<Fixture*>(effect)->Change(index);
        };
        f.Input(2, 23);
        assert(f.values[AT_START_POSITION].u.td.x_value == before.x_value);
        assert(f.values[AT_START_POSITION].u.td.y_value == before.y_value);
        f.ExpectEnd(23, PresetModifier::X2);
        uiEcho = nullptr;
    }

    // Explicit identity survives duplicate transforms in an edited preset table.
    {
        PresetDataBlock* table = GetDefaultPresetDataBlock();
        const PresetDataBlock saved = *table;
        table->presets[22] = table->presets[11];
        Fixture f;
        f.Input(0, 23);
        f.ExpectEnd(23, PresetModifier::None);
        f.Input(2, 0);
        f.ExpectEnd(23, PresetModifier::X2);
        *table = saved;
    }

    // Each effect reads its own saved mode; opening another control cannot leak X.
    {
        Fixture first, second;
        first.Input(1, 23);
        second.Input(2, 12);
        UpdateParamsUI(&first.in, &first.out, first.params, nullptr);
        assert(first.values[AT_PRESET_INPUT].u.td.x_value == FLOAT2FIX(1));
        assert(second.values[AT_PRESET_INPUT].u.td.x_value == FLOAT2FIX(2));
        first.Input(1, 23);
        first.ExpectEnd(23, PresetModifier::X1);
        second.ExpectEnd(12, PresetModifier::X2);
    }

    std::cout << "Preset interaction regression tests passed\n";
}
