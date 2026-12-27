#ifndef APP_OCTAVE_DOWN_H
#define APP_OCTAVE_DOWN_H

#include <Arduino.h>
#include <AudioStream.h>
#include <stdint.h>

// Monophonic octave-down support voice.
// Tracks rising zero crossings of the input, measures the note period, and
// generates a phase-locked triangle wave at half the input frequency.
// This is a sub-octave divider rather than a delay-line pitch shifter, so it
// stays clean on single notes and has no comb-filter sidebands.
class AudioEffectOctaveDown : public AudioStream {
public:
    AudioEffectOctaveDown();

    virtual void update(void) override;

    // Most recent tracked input frequency in Hz, or 0 when no note is active.
    float noteFrequency() const { return detectedFrequency; }

private:
    audio_block_t *inputQueueArray[1];

    // Input conditioning / envelope
    float dcPrevIn;
    float dcPrevOut;
    float detectorLp;
    float envelope;

    // Octave divider / oscillator
    float phase;
    float phaseIncrement;
    int phaseToggle;
    bool armed;
    bool hasCrossing;
    bool toneActive;
    uint32_t lastCrossingSample;
    uint32_t sampleCount;
    volatile float detectedFrequency;

    // Output smoothing
    float toneGain;
    float outputLp;
};

#endif
