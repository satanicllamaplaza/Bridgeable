#include "support_curve.h"

#include <math.h>

namespace {
// Half-width of the transition in octaves on each side of the threshold.
// Soft is gradual over two octaves total; hard snaps in over half an octave.
constexpr float kHalfWidthOctaves[] = {1.0f, 0.5f, 0.25f};
constexpr int32_t kCurveCount =
    static_cast<int32_t>(sizeof(kHalfWidthOctaves) / sizeof(kHalfWidthOctaves[0]));
}  // namespace

float supportCurveGain(float noteFrequencyHz, float thresholdHz,
                       int32_t curveIndex) {
    if (noteFrequencyHz <= 0.0f || thresholdHz <= 0.0f) return 0.0f;

    if (curveIndex < 0) curveIndex = 0;
    if (curveIndex >= kCurveCount) curveIndex = kCurveCount - 1;

    float octaves = log2f(noteFrequencyHz / thresholdHz);
    float halfWidth = kHalfWidthOctaves[curveIndex];
    float gain = (octaves + halfWidth) / (2.0f * halfWidth);

    if (gain < 0.0f) return 0.0f;
    if (gain > 1.0f) return 1.0f;
    return gain;
}
