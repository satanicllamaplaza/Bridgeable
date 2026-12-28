#include <Arduino.h>
#include <Audio.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <lvgl.h>
#include <ILI9341_t3n.h>

// --- EEZ Studio UI ---
#include "ui.h"
#include "screens.h"
#include "vars.h"

// --- App modules ---
#include "app/octave_down.h"
#include "app/support_curve.h"
#include "app/ui_bridge.h"
#include "app/controls.h"

// --- Display Hardware Configuration ---
// Pin 9 is free on the Audio Shield. Pin 22 is also free.
// RST tied to 3.3V (255 = unused) because pin 8 is Audio Shield I2S RX.
// The display runs on SPI1 (MOSI 26, SCK 27, MISO 1) instead of the default
// SPI0 pins 11/12/13. This keeps display clock off pin 13, which on the
// Teensy 4.1 is also the onboard LED: driving SPI0 SCK there made the LED
// flicker and couple clicks into the headphone output. SPI0 (11/12/13) stays
// reserved for the Audio Shield SD/flash chips, which remain deselected via
// their pull-up CS pins 10/6.
#define TFT_CS    22
#define TFT_DC     9
#define TFT_RST   255
#define TFT_MOSI  26
#define TFT_SCLK  27
#define TFT_MISO   1

// Onboard LED is on pin 13. It is no longer the display SCK, so hold it
// constant. LOW = off (minimum noise). Set HIGH to keep it lit as a power
// indicator (also silent, since it no longer toggles).
#define TEENSY_LED_ON 0

ILI9341_t3n tft = ILI9341_t3n(TFT_CS, TFT_DC, TFT_RST, TFT_MOSI, TFT_SCLK,
                               TFT_MISO);

// --- LVGL Display Buffer ---
// Partial-size buffer (40 rows) instead of full frame.
// Full frame = 320*240*2 = 153KB; this one is ~25KB. LVGL redraws in chunks.
#define BUF_ROWS 40
static lv_color_t disp_buf[320 * BUF_ROWS];

#define AUDIO_MEM_BLOCKS 80

// --- Audio Objects ---
AudioInputI2S i2s1;
AudioAnalyzeNoteFrequency notefreq1;
AudioEffectOctaveDown octave1;
AudioMixer4 monitorMix;
AudioOutputI2S i2s2;
AudioAnalyzePeak inputPeak;
AudioAnalyzePeak outputPeak;

// Dry input goes straight to the monitor mix; octave-down copy is added on top.
AudioConnection patchCord1(i2s1, 0, notefreq1, 0);
AudioConnection patchCord2(i2s1, 0, monitorMix, 0);
AudioConnection patchCord3(i2s1, 0, octave1, 0);
AudioConnection patchCord4(octave1, 0, monitorMix, 1);
AudioConnection patchCord5(monitorMix, 0, i2s2, 0);
AudioConnection patchCord6(monitorMix, 0, i2s2, 1);
AudioConnection patchCord7(i2s1, 0, inputPeak, 0);
AudioConnection patchCord8(monitorMix, 0, outputPeak, 0);
AudioControlSGTL5000 sgtl5000_1;

// Monitor mix: dry (natural instrument) and wet (octave support) are a
// crossfade. 0% = dry only, 50% = equal amounts of both, 100% = wet only.
// Both sides share the same maximum gain so the total stays safe, and the
// octave side is still shaped by the threshold/transition curve.
constexpr float kMaxMonitorGain = 0.7f;
constexpr float kSupportSmoothingTau = 0.03f;
constexpr float kMixSmoothingTau = 0.02f;
constexpr float kMeterFloorDb = -48.0f;
constexpr float kMeterReleaseTau = 0.30f;

// --- LVGL Flush Callback ---
void lv_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_map) {
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);

    // ILI9341_t3n's way of pushing a pixel rectangle
    tft.writeRect(area->x1, area->y1, w, h, (uint16_t *)color_map);

    lv_disp_flush_ready(drv);
}

// --- Serial bring-up console ---
// Lets the UI/audio be tested before the physical encoder is wired.
namespace {

char serialLine[48];
uint8_t serialLineLength = 0;

// Runtime switch so meters can be tested without rebuilding. Off by default
// because constant meter redraws were the main source of headphone clicks.
bool metersEnabled = false;

float peakToMeterLevel(float peak) {
    if (!(peak > 0.0001f)) return 0.0f;
    float db = 20.0f * log10f(peak);
    float level = (db - kMeterFloorDb) / (0.0f - kMeterFloorDb);
    if (level < 0.0f) return 0.0f;
    if (level > 1.0f) return 1.0f;
    return level;
}

void printSerialHelp() {
    Serial.println("Commands:");
    Serial.println("  h / ?        help");
    Serial.println("  p            print current settings");
    Serial.println("  t <hz>       set threshold (100-2000)");
    Serial.println("  c <0|1|2>    curve: 0 soft, 1 medium, 2 hard");
    Serial.println("  w <pct>      wet/dry amount (0-100)");
    Serial.println("  s <1-5>      load screen");
    Serial.println("  m            main screen");
    Serial.println("  + / -        rotate UI selection/value");
    Serial.println("  x / click    click current UI item");
    Serial.println("  b / back     back to main screen");
    Serial.println("  r / reset    reset settings to defaults");
    Serial.println("  mute/unmute  mute or unmute headphone output");
    Serial.println("  meters on/off  enable or disable input/output meters");
}

void printSerialState() {
    Serial.print("Threshold: ");
    Serial.print((long)get_var_target_frequency());
    Serial.print(" Hz | Curve: ");
    Serial.print((long)get_var_transition_curve_index());
    Serial.print(" | Wet/Dry: ");
    Serial.print(get_var_wet_dry_percentage(), 0);
    Serial.print("% | Screen: ");
    Serial.print(uiBridgeCurrentScreen());
    Serial.print(" | Meters: ");
    Serial.println(metersEnabled ? "ON" : "OFF");
}

void handleSerialCommand(const char *line) {
    if (line[0] == '\0') return;

    if (strcmp(line, "h") == 0 || strcmp(line, "?") == 0) {
        printSerialHelp();
    } else if (strcmp(line, "p") == 0) {
        printSerialState();
    } else if (strcmp(line, "r") == 0 || strcmp(line, "reset") == 0) {
        uiBridgeResetDefaults();
        Serial.println("Settings reset");
    } else if (strcmp(line, "mute") == 0) {
        sgtl5000_1.muteHeadphone();
        Serial.println("Headphones muted");
    } else if (strcmp(line, "unmute") == 0) {
        sgtl5000_1.unmuteHeadphone();
        Serial.println("Headphones unmuted");
    } else if (strncmp(line, "meters", 6) == 0) {
        const char *arg = line + 6;
        while (*arg == ' ') arg++;
        if (strcmp(arg, "on") == 0 || strcmp(arg, "1") == 0) {
            metersEnabled = true;
        } else if (strcmp(arg, "off") == 0 || strcmp(arg, "0") == 0) {
            metersEnabled = false;
        } else {
            metersEnabled = !metersEnabled;
        }
        if (!metersEnabled) {
            uiBridgeClearMeters();
        }
        Serial.print("Meters: ");
        Serial.println(metersEnabled ? "ON" : "OFF");
    } else if (strcmp(line, "b") == 0 || strcmp(line, "back") == 0) {
        uiBridgeBack();
    } else if (strcmp(line, "x") == 0 || strcmp(line, "click") == 0) {
        uiBridgeClick();
    } else if (strcmp(line, "+") == 0) {
        uiBridgeRotate(1);
    } else if (strcmp(line, "-") == 0) {
        uiBridgeRotate(-1);
    } else if (strcmp(line, "m") == 0 || strcmp(line, "main") == 0) {
        uiBridgeGoToScreen(SCREEN_ID_MAIN);
    } else if (line[0] == 't') {
        set_var_target_frequency(atoi(line + 1));
        printSerialState();
    } else if (line[0] == 'c') {
        set_var_transition_curve_index(atoi(line + 1));
        printSerialState();
    } else if (line[0] == 'w') {
        set_var_wet_dry_percentage(static_cast<float>(atof(line + 1)));
        printSerialState();
    } else if (line[0] == 's') {
        uiBridgeGoToScreen(atoi(line + 1));
        printSerialState();
    } else {
        Serial.println("Unknown command. Type 'h' for help.");
    }
}

void pollSerialConsole() {
    while (Serial.available() > 0) {
        char c = static_cast<char>(Serial.read());
        if (c == '\r' || c == '\n') {
            if (serialLineLength > 0) {
                Serial.println();
                serialLine[serialLineLength] = '\0';
                handleSerialCommand(serialLine);
                serialLineLength = 0;
            }
        } else if (serialLineLength < sizeof(serialLine) - 1) {
            // Echo so commands are visible in monitors without local echo.
            if (c >= 32 && c <= 126) Serial.write(c);
            serialLine[serialLineLength++] = c;
        }
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("================================");
    Serial.println("BridgeAble bring-up firmware");
    Serial.println("================================");

    // === Initialize Display ===
    Serial.println("[1/3] Initializing display...");

    // Pin 13 is the Teensy 4.1 onboard LED; keep it constant (see defines).
    pinMode(13, OUTPUT);
    digitalWrite(13, TEENSY_LED_ON);

    tft.begin();
    tft.setRotation(1);  // 1 = landscape, 320 wide x 240 tall
    tft.fillScreen(ILI9341_BLACK);
    delay(100);

    // === Initialize LVGL ===
    Serial.println("[2/3] Initializing LVGL...");
    lv_init();

    // No tick timer needed — LV_TICK_CUSTOM uses millis() internally

    static lv_disp_draw_buf_t disp_draw_buf;
    lv_disp_draw_buf_init(&disp_draw_buf, disp_buf, NULL, 320 * BUF_ROWS);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf = &disp_draw_buf;
    disp_drv.flush_cb = lv_flush_cb;
    disp_drv.hor_res = 320;
    disp_drv.ver_res = 240;
    lv_disp_drv_register(&disp_drv);

    // === Load EEZ Studio UI ===
    Serial.println("[3/3] Loading EEZ Studio UI...");
    ui_init();
    uiBridgeInit();
    controlsBegin();

    // === Initialize Audio ===
    AudioMemory(AUDIO_MEM_BLOCKS);
    sgtl5000_1.enable();
    sgtl5000_1.inputSelect(AUDIO_INPUT_LINEIN);
    sgtl5000_1.volume(0.5);
    notefreq1.begin(0.15);

    float initialWetMix = get_var_wet_dry_percentage() / 100.0f;
    monitorMix.gain(0, kMaxMonitorGain * (1.0f - initialWetMix));
    monitorMix.gain(1, 0.0f);
    monitorMix.gain(2, 0.0f);
    monitorMix.gain(3, 0.0f);

    Serial.println();
    Serial.println("Audio input: LINE IN");
    Serial.println("Frequency detection: ON");
    Serial.println("Octave down: threshold/curve controlled");
    Serial.print("Threshold: ");
    Serial.print((long)get_var_target_frequency());
    Serial.println(" Hz");
    Serial.print("Curve index: ");
    Serial.println((long)get_var_transition_curve_index());
    Serial.print("Wet/Dry: ");
    Serial.print(get_var_wet_dry_percentage(), 0);
    Serial.println("%");
    Serial.println("Encoder: A=2 B=3 SW=4");
    Serial.println("Serial console: type 'h' for help");
    Serial.println("Display: ACTIVE");
    Serial.println("================================");
}

void loop() {
    // === Process LVGL ===
    lv_timer_handler();

    // === Controls / bring-up console ===
    ControlEvents controlEvents = controlsPoll();
    if (controlEvents.rotation != 0) uiBridgeRotate(controlEvents.rotation);
    if (controlEvents.clicked) uiBridgeClick();
    if (controlEvents.longPressed) uiBridgeLongPress();

    pollSerialConsole();

    ui_tick();
    uiBridgeUpdate();

    // === Threshold/curve support + dry/wet mix ===
    static float supportGain = 0.0f;
    static float currentDryGain = -1.0f;
    static float currentWetGain = -1.0f;
    static float lastAppliedDryGain = -1.0f;
    static float lastAppliedWetGain = -1.0f;
    static unsigned long lastSupportUpdate = 0;

    unsigned long now = millis();
    float dt = (lastSupportUpdate == 0) ? 0.0f : (now - lastSupportUpdate) / 1000.0f;
    if (dt > 0.1f) dt = 0.1f;
    lastSupportUpdate = now;

    float targetSupport = supportCurveGain(
        octave1.noteFrequency(),
        static_cast<float>(get_var_target_frequency()),
        get_var_transition_curve_index());
    float smoothAlpha = 1.0f - expf(-dt / kSupportSmoothingTau);
    supportGain += (targetSupport - supportGain) * smoothAlpha;

    float wetMix = get_var_wet_dry_percentage() / 100.0f;
    float targetDryGain = kMaxMonitorGain * (1.0f - wetMix);
    float targetWetGain = kMaxMonitorGain * wetMix * supportGain;

    if (currentDryGain < 0.0f) {
        currentDryGain = targetDryGain;
        currentWetGain = targetWetGain;
    } else {
        float mixAlpha = 1.0f - expf(-dt / kMixSmoothingTau);
        currentDryGain += (targetDryGain - currentDryGain) * mixAlpha;
        currentWetGain += (targetWetGain - currentWetGain) * mixAlpha;
    }

    if (fabsf(currentDryGain - lastAppliedDryGain) > 0.0005f) {
        monitorMix.gain(0, currentDryGain);
        lastAppliedDryGain = currentDryGain;
    }
    if (fabsf(currentWetGain - lastAppliedWetGain) > 0.0005f) {
        monitorMix.gain(1, currentWetGain);
        lastAppliedWetGain = currentWetGain;
    }

    // === Input/output meters ===
    if (metersEnabled) {
        static float displayedInputLevel = 0.0f;
        static float displayedOutputLevel = 0.0f;

        float inputLevel = displayedInputLevel * expf(-dt / kMeterReleaseTau);
        if (inputPeak.available()) {
            float level = peakToMeterLevel(inputPeak.read());
            if (level > inputLevel) inputLevel = level;
        }
        displayedInputLevel = inputLevel;

        float outputLevel = displayedOutputLevel * expf(-dt / kMeterReleaseTau);
        if (outputPeak.available()) {
            float level = peakToMeterLevel(outputPeak.read());
            if (level > outputLevel) outputLevel = level;
        }
        displayedOutputLevel = outputLevel;

        uiBridgeSetMeterLevels(displayedInputLevel, displayedOutputLevel);
    }

    // === Audio Processing (serial output stays intact) ===
    if (notefreq1.available()) {
        float frequency = notefreq1.read();

        Serial.print("Frequency: ");
        Serial.print(frequency, 2);
        Serial.print(" Hz | Support: ");
        Serial.print(supportGain * 100.0f, 0);
        Serial.println("%");
    }

    // === Periodic Serial Stats ===
    static unsigned long lastStats = 0;
    if (millis() - lastStats >= 2000) {
        lastStats = millis();
        Serial.print("CPU: ");
        Serial.print(AudioProcessorUsage());
        Serial.print("% | Mem: ");
        Serial.print(AudioMemoryUsage());
        Serial.print("/");
        Serial.println(AUDIO_MEM_BLOCKS);
    }

    delay(5);
}
