#include "octave_down.h"

#include <math.h>

namespace {
// DC blocker keeps zero-crossing detection centered on the waveform.
constexpr float kDcBlockerR = 0.999f;

// Gentle low-pass on the detector input reduces high harmonics/noise.
// alpha = 0.3 is roughly a 2.7 kHz one-pole cutoff at 44.1 kHz.
constexpr float kDetectorAlpha = 0.3f;

// Peak-ish envelope follower used for gating and output level.
constexpr float kAttackAlpha = 0.01f;
constexpr float kReleaseAlpha = 0.001f;
constexpr float kGateThreshold = 50.0f;
constexpr float kHysteresisScale = 0.15f;
constexpr float kHysteresisFloor = 16.0f;

// Accepted input periods (samples at 44.1 kHz): ~22 Hz to ~2.9 kHz.
constexpr uint32_t kMinPeriodSamples = 15;
constexpr uint32_t kMaxPeriodSamples = 2000;

constexpr float kOutputLevel = 0.8f;
constexpr float kToneGainAlpha = 0.002f;
constexpr float kOutputLpAlpha = 0.2f;  // ~1.7 kHz smoothing on triangle voice
}  // namespace

AudioEffectOctaveDown::AudioEffectOctaveDown()
    : AudioStream(1, inputQueueArray),
      dcPrevIn(0.0f),
      dcPrevOut(0.0f),
      detectorLp(0.0f),
      envelope(0.0f),
      phase(0.0f),
      phaseIncrement(0.0f),
      phaseToggle(1),
      armed(false),
      hasCrossing(false),
      toneActive(false),
      lastCrossingSample(0),
      sampleCount(0),
      detectedFrequency(0.0f),
      toneGain(0.0f),
      outputLp(0.0f) {}

void AudioEffectOctaveDown::update(void) {
    audio_block_t *block = receiveWritable(0);
    if (!block) return;

    for (int i = 0; i < AUDIO_BLOCK_SAMPLES; i++) {
        float x = static_cast<float>(block->data[i]);

        // Remove DC offset.
        float dc = x - dcPrevIn + kDcBlockerR * dcPrevOut;
        dcPrevIn = x;
        dcPrevOut = dc;

        // Low-pass the detector input.
        detectorLp += kDetectorAlpha * (dc - detectorLp);

        // Envelope follower.
        float absDc = fabsf(dc);
        float envAlpha = (absDc > envelope) ? kAttackAlpha : kReleaseAlpha;
        envelope += (absDc - envelope) * envAlpha;

        if (envelope <= kGateThreshold) {
            toneActive = false;
            hasCrossing = false;
            armed = false;
            phaseIncrement = 0.0f;
            phase = 0.0f;
            phaseToggle = 1;
            detectedFrequency = 0.0f;
        } else {
            // Hysteresis comparator: wait for a negative swing, then a positive
            // swing, giving one clean rising zero crossing per input period.
            float hyst = envelope * kHysteresisScale + kHysteresisFloor;
            if (!armed && detectorLp < -hyst) {
                armed = true;
            } else if (armed && detectorLp > hyst) {
                armed = false;
                if (!hasCrossing) {
                    hasCrossing = true;
                    lastCrossingSample = sampleCount;
                } else {
                    uint32_t interval = sampleCount - lastCrossingSample;
                    lastCrossingSample = sampleCount;
                    if (interval >= kMinPeriodSamples &&
                        interval <= kMaxPeriodSamples) {
                        // Output period is twice the input period. Advancing
                        // half a triangle cycle per input period gives f/2.
                        phaseIncrement = 0.5f / static_cast<float>(interval);
                        phaseToggle = !phaseToggle;
                        phase = phaseToggle ? 0.5f : 0.0f;
                        toneActive = true;
                        detectedFrequency =
                            static_cast<float>(AUDIO_SAMPLE_RATE_EXACT) /
                            static_cast<float>(interval);
                    }
                }
            }
        }

        if (toneActive) {
            phase += phaseIncrement;
            if (phase >= 1.0f) phase -= 1.0f;
        }

        // Triangle wave: 0 at phase 0/0.5/1, peaks at 0.25 and 0.75.
        float triangle;
        if (phase < 0.25f) {
            triangle = phase * 4.0f;
        } else if (phase < 0.75f) {
            triangle = 2.0f - phase * 4.0f;
        } else {
            triangle = phase * 4.0f - 4.0f;
        }

        // Smooth start/stop and output tone.
        float targetGain = toneActive ? 1.0f : 0.0f;
        toneGain += (targetGain - toneGain) * kToneGainAlpha;
        float raw = triangle * envelope * kOutputLevel * toneGain;
        outputLp += kOutputLpAlpha * (raw - outputLp);

        int32_t out = static_cast<int32_t>(outputLp);
        if (out > 32767) out = 32767;
        if (out < -32768) out = -32768;
        block->data[i] = static_cast<int16_t>(out);

        sampleCount++;
    }

    transmit(block);
    release(block);
}
