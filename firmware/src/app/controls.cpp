#include "controls.h"

#include <Arduino.h>

namespace {

// Clickable rotary encoder (quadrature A/B + push switch) on free Teensy 4.1
// pins. See docs/pinout.md.
constexpr uint8_t kEncoderPinA = 2;
constexpr uint8_t kEncoderPinB = 3;
constexpr uint8_t kEncoderButtonPin = 4;

// Flip to -1 if clockwise rotation moves the UI the wrong way.
constexpr int kEncoderDirection = 1;

constexpr unsigned long kDebounceMs = 30;
constexpr unsigned long kLongPressMs = 600;

volatile int32_t encoderTicks = 0;

void onEncoderA() {
    // Count one step per full quadrature cycle on the falling edge of A.
    if (digitalRead(kEncoderPinB) == HIGH) {
        encoderTicks += kEncoderDirection;
    } else {
        encoderTicks -= kEncoderDirection;
    }
}

}  // namespace

void controlsBegin() {
    pinMode(kEncoderPinA, INPUT_PULLUP);
    pinMode(kEncoderPinB, INPUT_PULLUP);
    pinMode(kEncoderButtonPin, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(kEncoderPinA), onEncoderA, FALLING);
}

ControlEvents controlsPoll() {
    ControlEvents events = {0, false, false};

    noInterrupts();
    int32_t ticks = encoderTicks;
    encoderTicks = 0;
    interrupts();
    events.rotation = static_cast<int>(ticks);

    static bool lastRawPressed = false;
    static bool stablePressed = false;
    static unsigned long lastRawChangeMs = 0;
    static unsigned long pressStartMs = 0;
    static bool longPressSent = false;

    unsigned long now = millis();
    bool rawPressed = (digitalRead(kEncoderButtonPin) == LOW);

    if (rawPressed != lastRawPressed) {
        lastRawPressed = rawPressed;
        lastRawChangeMs = now;
    }

    if ((now - lastRawChangeMs) >= kDebounceMs &&
        rawPressed != stablePressed) {
        stablePressed = rawPressed;
        if (stablePressed) {
            pressStartMs = now;
            longPressSent = false;
        } else if (!longPressSent && (now - pressStartMs) < kLongPressMs) {
            events.clicked = true;
        }
    }

    if (stablePressed && !longPressSent &&
        (now - pressStartMs) >= kLongPressMs) {
        longPressSent = true;
        events.longPressed = true;
    }

    return events;
}
