#pragma once
#include <cmath>

namespace ATTiming {
// Zero is the default and the fallback for older projects or unavailable values.
inline int ResolveScale(int selection) { return selection >= 0 && selection <= 4 ? selection : 0; }
inline double EffectiveFrames(double duration, int selection) {
    if (!std::isfinite(duration) || duration <= 0.0) duration = 10.0;
    const int scale = ResolveScale(selection);
    const double multipliers[] = {1.0, 0.5, 2.0, 0.75, 1.5};
    const double frames = std::round(duration * multipliers[scale]);
    return frames < 1.0 ? 1.0 : frames;
}
}
