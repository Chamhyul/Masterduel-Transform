#pragma once

#include <cmath>

enum class PresetModifier
{
    None = 0,
    X1 = 1,
    X2 = 2
};

struct MatchResult
{
    int presetId; // 1~35, or 0 for a custom transform
    PresetModifier modifier;
};

namespace ATPreset
{
constexpr int kPresetCount = 35;

inline int ModeDirection(PresetModifier mode)
{
    return mode == PresetModifier::X1 ? -1 : mode == PresetModifier::X2 ? 1 : 0;
}

// Fast Code uses integer commands; round native Point values before range checks.
inline bool DecodeCommandInteger(double value, int maximum, int& result)
{
    if (!std::isfinite(value)) return false;
    const double nearest = std::round(value);
    if (nearest < 0 || nearest > maximum)
        return false;
    result = static_cast<int>(nearest);
    return true;
}


inline MatchResult DecodeCode(int code)
{
    if (code >= 1 && code <= kPresetCount) return {code, PresetModifier::X1};
    if (code >= 101 && code <= 100 + kPresetCount) return {code - 100, PresetModifier::None};
    if (code >= 201 && code <= 200 + kPresetCount) return {code - 200, PresetModifier::X2};
    return {0, PresetModifier::None};
}

inline int EncodeCode(const MatchResult& match)
{
    if (match.presetId < 1 || match.presetId > kPresetCount) return 0;
    const int prefix = match.modifier == PresetModifier::X1 ? 0 :
                       match.modifier == PresetModifier::X2 ? 200 : 100;
    return prefix + match.presetId;
}

// Valid saved modes always win. Legacy End mode can be recovered from its
// explicit Preset Code; an unknown Start mode defaults to the full frame.
// Coordinates must never enable or disable a mask.
inline PresetModifier ResolveMaskMode(int savedMode, int legacyCode = 0)
{
    if (savedMode >= 0 && savedMode <= 2) return static_cast<PresetModifier>(savedMode);
    return DecodeCode(legacyCode).modifier;
}

// Coordinate matching identifies a button within the already selected mode.
// Even a custom transform retains that mode. Prefer the explicitly selected
// button when user-edited presets have identical transforms.
template <typename Entry>
MatchResult MatchPreset(const Entry* presets, int count,
    double x, double y, double scale, int width, int height, double offset,
    PresetModifier mode, int preferredId = 0)
{
    MatchResult result = {0, mode};
    if (!presets || width <= 0 || height <= 0) return result;
    if (offset < 0.0) offset = 0.0;
    const double sign = ModeDirection(mode);
    const auto matches = [&](int index) {
        const auto& preset = presets[index];
        const double expectedX = (preset.x + sign * preset.scale * offset) * width / 3840.0;
        const double expectedY = preset.y * height / 2160.0;
        return std::fabs(x - expectedX) < 2.0 &&
               std::fabs(y - expectedY) < 2.0 &&
               std::fabs(scale - preset.scale) < 0.1;
    };
    if (preferredId >= 1 && preferredId <= count && matches(preferredId - 1))
        return {preferredId, mode};
    for (int i = 0; i < count; ++i)
        if (matches(i)) return {i + 1, mode};
    return result;
}
}
