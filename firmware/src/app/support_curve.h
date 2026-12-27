#ifndef APP_SUPPORT_CURVE_H
#define APP_SUPPORT_CURVE_H

#include <stdint.h>

// Returns a 0..1 support level for the played note frequency.
//
// thresholdHz is the center of the transition (50% support). The transition is
// measured in octaves around that center so the same curve shape works across
// the instrument's range.
//
// curveIndex: 0 = soft, 1 = medium, 2 = hard.
float supportCurveGain(float noteFrequencyHz, float thresholdHz,
                       int32_t curveIndex);

#endif
