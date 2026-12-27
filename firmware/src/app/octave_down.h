#ifndef APP_OCTAVE_DOWN_H
#define APP_OCTAVE_DOWN_H

#include <Arduino.h>
#include <AudioStream.h>
#include <stdint.h>

// Simple mono octave-down pitch shifter.
// Uses two overlapping delay taps swept at half speed with a raised-cosine
// crossfade. Reads the input at 0.5x speed, lowering pitch by one octave.
class AudioEffectOctaveDown : public AudioStream {
public:
    AudioEffectOctaveDown();

    virtual void update(void) override;

private:
    audio_block_t *inputQueueArray[1];
    int16_t buffer[2048];
    uint16_t writeIndex;
    float phase;

    float readFractional(float pos) const;
};

#endif
