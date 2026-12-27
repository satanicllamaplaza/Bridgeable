#include <Arduino.h>
#include <Audio.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>

#include <lvgl.h>
#include <ILI9341_t3.h>

// --- EEZ Studio UI ---
#include "ui.h"
#include "screens.h"
#include "vars.h"

// --- Display Hardware Configuration ---
#define TFT_CS   10
#define TFT_DC    9
#define TFT_RST   8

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
AudioOutputI2S i2s2;
AudioConnection patchCord1(i2s1, 0, notefreq1, 0);
AudioConnection patchCord2(i2s1, 0, i2s2, 0);
AudioConnection patchCord3(i2s1, 0, i2s2, 1);
AudioControlSGTL5000 sgtl5000_1;

// --- LVGL Flush Callback ---
void lv_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_map) {
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);

    // ILI9341_t3's way of pushing a pixel rectangle
    tft.writeRect(area->x1, area->y1, w, h, (uint16_t *)color_map);

    lv_disp_flush_ready(drv);
}

// --- Global Variable Updates for UI ---
const char *get_var_frequency() {
    static char buf[16];
    if (notefreq1.available()) {
        float f = notefreq1.read();
        snprintf(buf, sizeof(buf), "%.1f Hz", f);
    } else {
        snprintf(buf, sizeof(buf), "-- Hz");
    }
    return buf;
}

const char *get_var_cpu_usage() {
    static char buf[16];
    snprintf(buf, sizeof(buf), "%d%%", (int)AudioProcessorUsage());
    return buf;
}

const char *get_var_memory_usage() {
    static char buf[16];
    snprintf(buf, sizeof(buf), "%d / %d", AudioMemoryUsage(), AUDIO_MEM_BLOCKS);
    return buf;
}

// Stub implementations for EEZ Studio setters (optional, but prevents linker errors if EEZ calls them)
void set_var_frequency(const char *value) { (void)value; }
void set_var_cpu_usage(const char *value) { (void)value; }
void set_var_memory_usage(const char *value) { (void)value; }

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("================================");
    Serial.println("Teensy Frequency Detector + UI");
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

    Serial.println();
    Serial.println("Audio input: LINE IN");
    Serial.println("Frequency detection: ON");
    Serial.println("Audio passthrough: ON");
    Serial.println("Display: ACTIVE");
    Serial.println("================================");
}

void loop() {
    // === Process LVGL ===
    lv_timer_handler();

    // === Audio Processing (serial output stays intact) ===
    if (notefreq1.available()) {
        float frequency = notefreq1.read();

        Serial.print("Frequency: ");
        Serial.print(frequency, 2);
        Serial.println(" Hz");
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
