#include <Arduino.h>
#include <Audio.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>
#include <math.h>

#include <lvgl.h>
#include <ILI9341_t3.h>

// --- EEZ Studio UI ---
#include "ui.h"
#include "screens.h"
#include "actions.h"
#include "vars.h"

// --- App modules ---
#include "app/octave_down.h"
#include "app/support_curve.h"

// --- Display Hardware Configuration ---
// Pin 9 is free on the Audio Shield. Pin 22 is also free.
// RST tied to 3.3V (255 = unused) because pin 8 is Audio Shield I2S RX.
// MOSI/SCK/MISO stay on hardware SPI 11/13/12 (shared with the Audio Shield's
// SD/flash chips, which stay deselected via their own pull-up CS pins 10/6).
#define TFT_CS   22
#define TFT_DC    9
#define TFT_RST  255

ILI9341_t3 tft = ILI9341_t3(TFT_CS, TFT_DC, TFT_RST);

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

// Dry input goes straight to the monitor mix; octave-down copy is added on top.
AudioConnection patchCord1(i2s1, 0, notefreq1, 0);
AudioConnection patchCord2(i2s1, 0, monitorMix, 0);
AudioConnection patchCord3(i2s1, 0, octave1, 0);
AudioConnection patchCord4(octave1, 0, monitorMix, 1);
AudioConnection patchCord5(monitorMix, 0, i2s2, 0);
AudioConnection patchCord6(monitorMix, 0, i2s2, 1);
AudioControlSGTL5000 sgtl5000_1;

// Monitor mix: dry stays fixed; octave support level is shaped by the
// threshold/curve and smoothed before reaching the mixer.
constexpr float kDryGain = 0.7f;
constexpr float kMaxOctaveGain = 0.7f;
constexpr float kSupportSmoothingTau = 0.03f;

// --- LVGL Flush Callback ---
void lv_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_map) {
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);

    // ILI9341_t3's way of pushing a pixel rectangle
    tft.writeRect(area->x1, area->y1, w, h, (uint16_t *)color_map);

    lv_disp_flush_ready(drv);
}

// --- EEZ Studio UI variables ---
// Minimal backing state so the generated UI links. Real control/audio wiring
// comes in the product phase.
static float ui_input_volume = 0.5f;
static float ui_output_volume = 0.5f;
// 500 Hz test default so guitar notes cross the threshold while testing.
// The UI target-frequency slider range still needs to be updated in EEZ.
static int32_t ui_target_frequency = 500;
static float ui_wet_dry_percentage = 50.0f;
static int32_t ui_transition_curve_index = 1;

float get_var_input_volume() { return ui_input_volume; }
void set_var_input_volume(float value) { ui_input_volume = value; }

float get_var_output_volume() { return ui_output_volume; }
void set_var_output_volume(float value) { ui_output_volume = value; }

int32_t get_var_target_frequency() { return ui_target_frequency; }
void set_var_target_frequency(int32_t value) { ui_target_frequency = value; }

float get_var_wet_dry_percentage() { return ui_wet_dry_percentage; }
void set_var_wet_dry_percentage(float value) { ui_wet_dry_percentage = value; }

int32_t get_var_transition_curve_index() { return ui_transition_curve_index; }
void set_var_transition_curve_index(int32_t value) { ui_transition_curve_index = value; }

// EEZ Studio actions (navigation/touch wiring comes later)
void action_change_screen(lv_event_t *e) { (void)e; }
void action_show_graphic(lv_event_t *e) { (void)e; }

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("================================");
    Serial.println("BridgeAble bring-up firmware");
    Serial.println("================================");

    // === Initialize Display ===
    Serial.println("[1/3] Initializing display...");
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

    // === Initialize Audio ===
    AudioMemory(AUDIO_MEM_BLOCKS);
    sgtl5000_1.enable();
    sgtl5000_1.inputSelect(AUDIO_INPUT_LINEIN);
    sgtl5000_1.volume(0.5);
    notefreq1.begin(0.15);

    monitorMix.gain(0, kDryGain);
    monitorMix.gain(1, 0.0f);
    monitorMix.gain(2, 0.0f);
    monitorMix.gain(3, 0.0f);

    Serial.println();
    Serial.println("Audio input: LINE IN");
    Serial.println("Frequency detection: ON");
    Serial.println("Octave down: threshold/curve controlled");
    Serial.print("Threshold: ");
    Serial.print((long)ui_target_frequency);
    Serial.println(" Hz");
    Serial.print("Curve index: ");
    Serial.println((long)ui_transition_curve_index);
    Serial.println("Display: ACTIVE");
    Serial.println("================================");
}

void loop() {
    // === Process LVGL ===
    lv_timer_handler();

    // === Threshold/curve support control ===
    static float supportGain = 0.0f;
    static float lastWetGain = -1.0f;
    static unsigned long lastSupportUpdate = 0;

    unsigned long now = millis();
    float dt = (lastSupportUpdate == 0) ? 0.0f : (now - lastSupportUpdate) / 1000.0f;
    if (dt > 0.1f) dt = 0.1f;
    lastSupportUpdate = now;

    float targetSupport = supportCurveGain(
        octave1.noteFrequency(), static_cast<float>(ui_target_frequency),
        ui_transition_curve_index);
    float smoothAlpha = 1.0f - expf(-dt / kSupportSmoothingTau);
    supportGain += (targetSupport - supportGain) * smoothAlpha;

    float wetGain = kMaxOctaveGain * supportGain;
    if (fabsf(wetGain - lastWetGain) > 0.001f) {
        monitorMix.gain(1, wetGain);
        lastWetGain = wetGain;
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

    // === Update EEZ UI labels ===
    ui_tick();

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
