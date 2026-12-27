#include "octave_down.h"

#include <math.h>
#include <string.h>

namespace {
// Half of the sweep window in samples. Delay sweeps from 512 to 1024 samples
// (about 11.6 to 23.2 ms at 44.1 kHz).
constexpr uint16_t kHalfWindow = 512;
constexpr uint16_t kBufferSize = 2048;
constexpr uint16_t kBufferMask = kBufferSize - 1;
constexpr float kTwoPi = 6.283185307179586f;
// Delay increases by 0.5 samples per output sample for one-octave-down.
// Phase 0..1 spans 2*kHalfWindow output samples.
constexpr float kPhaseIncrement = 0.5f / static_cast<float>(kHalfWindow);
}  // namespace

AudioEffectOctaveDown::AudioEffectOctaveDown()
    : AudioStream(1, inputQueueArray), writeIndex(0), phase(0.0f) {
    memset(buffer, 0, sizeof(buffer));
}

float AudioEffectOctaveDown::readFractional(float pos) const {
    while (pos < 0.0f) pos += static_cast<float>(kBufferSize);
    while (pos >= static_cast<float>(kBufferSize)) pos -= static_cast<float>(kBufferSize);

    uint16_t i0 = static_cast<uint16_t>(pos);
    float frac = pos - static_cast<float>(i0);
    uint16_t i1 = (i0 + 1) & kBufferMask;

    float s0 = static_cast<float>(buffer[i0]);
    float s1 = static_cast<float>(buffer[i1]);
    return s0 + (s1 - s0) * frac;
}

void AudioEffectOctaveDown::update(void) {
    audio_block_t *block = receiveWritable(0);
    if (!block) return;

    for (int i = 0; i < AUDIO_BLOCK_SAMPLES; i++) {
        buffer[writeIndex] = block->data[i];

        float p1 = phase;
        float p2 = phase + 0.5f;
        if (p2 >= 1.0f) p2 -= 1.0f;

        float d1 = static_cast<float>(kHalfWindow) * (1.0f + p1);
        float d2 = static_cast<float>(kHalfWindow) * (1.0f + p2);

        float s1 = readFractional(static_cast<float>(writeIndex) - d1);
        float s2 = readFractional(static_cast<float>(writeIndex) - d2);

        float w1 = 0.5f - 0.5f * cosf(kTwoPi * p1);
        float w2 = 1.0f - w1;

        int32_t out = static_cast<int32_t>(s1 * w1 + s2 * w2);
        if (out > 32767) out = 32767;
        if (out < -32768) out = -32768;
        block->data[i] = static_cast<int16_t>(out);

        writeIndex = (writeIndex + 1) & kBufferMask;
        phase += kPhaseIncrement;
        if (phase >= 1.0f) phase -= 1.0f;
    }

    transmit(block);
    release(block);
}
