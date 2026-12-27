#include "ui_bridge.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "ui.h"
#include "screens.h"
#include "actions.h"
#include "vars.h"

namespace {

constexpr int32_t kThresholdMinHz = 100;
constexpr int32_t kThresholdMaxHz = 2000;
constexpr int32_t kThresholdStepHz = 10;
constexpr float kWetDryStepPercent = 1.0f;
constexpr int32_t kCurveCount = 3;

constexpr float kDefaultInputVolume = 0.5f;
constexpr float kDefaultOutputVolume = 0.5f;
constexpr int32_t kDefaultThresholdHz = 500;
constexpr float kDefaultWetDryPercent = 50.0f;
constexpr int32_t kDefaultCurveIndex = 1;

float uiInputVolume = kDefaultInputVolume;
float uiOutputVolume = kDefaultOutputVolume;
int32_t uiTargetFrequency = kDefaultThresholdHz;
float uiWetDryPercentage = kDefaultWetDryPercent;
int32_t uiTransitionCurveIndex = kDefaultCurveIndex;

int currentScreenId = SCREEN_ID_MAIN;
int32_t resetSelection = 1;  // 0 = YES, 1 = No (safe default)

int32_t lastTargetFrequency = -1;
int32_t lastWetDryValue = -1;
int32_t lastCurveIndex = -1;

constexpr int kMeterScreenCount = 5;
constexpr int kMeterSegmentCount = 12;
constexpr lv_opa_t kMeterLitOpacity = LV_OPA_COVER;
constexpr lv_opa_t kMeterOffOpacity = 32;

// Segment order is bottom to top:
// 0-10, 10-20, ..., 90-95, max, peak.
lv_obj_t *inputMeterLights[kMeterScreenCount][kMeterSegmentCount] = {};
lv_obj_t *outputMeterLights[kMeterScreenCount][kMeterSegmentCount] = {};
uint16_t lastInputMeterMask[kMeterScreenCount];
uint16_t lastOutputMeterMask[kMeterScreenCount];

int32_t clampInt32(int32_t value, int32_t low, int32_t high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

float clampFloat(float value, float low, float high) {
    if (!(value >= low)) return low;
    if (value > high) return high;
    return value;
}

void setHidden(lv_obj_t *obj, bool hidden) {
    if (!obj) return;
    if (hidden) {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
}

void updateNearestNote(int32_t frequencyHz) {
    static const char *const kNoteNames[] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

    if (!objects.nearest_note_label || frequencyHz <= 0) return;

    float midiExact =
        69.0f + 12.0f * log2f(static_cast<float>(frequencyHz) / 440.0f);
    int midi = static_cast<int>(lroundf(midiExact));
    if (midi < 0) midi = 0;
    int note = midi % 12;
    int octave = (midi / 12) - 1;

    char buf[8];
    snprintf(buf, sizeof(buf), "%s%d", kNoteNames[note], octave);
    if (strcmp(lv_label_get_text(objects.nearest_note_label), buf) != 0) {
        lv_label_set_text(objects.nearest_note_label, buf);
    }
}

void syncTargetUi() {
    int32_t value = get_var_target_frequency();

    if (objects.frequency_slider &&
        lv_slider_get_value(objects.frequency_slider) != value) {
        lv_slider_set_value(objects.frequency_slider, value, LV_ANIM_OFF);
    }
    if (objects.frequency_label) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%ld", (long)value);
        if (strcmp(lv_label_get_text(objects.frequency_label), buf) != 0) {
            lv_label_set_text(objects.frequency_label, buf);
        }
    }

    updateNearestNote(value);
    lastTargetFrequency = value;
}

void syncWetDryUi() {
    int32_t value = static_cast<int32_t>(get_var_wet_dry_percentage());

    if (objects.frequency_slider_1 &&
        lv_slider_get_value(objects.frequency_slider_1) != value) {
        lv_slider_set_value(objects.frequency_slider_1, value, LV_ANIM_OFF);
    }
    if (objects.frequency_label_1) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%ld", (long)value);
        if (strcmp(lv_label_get_text(objects.frequency_label_1), buf) != 0) {
            lv_label_set_text(objects.frequency_label_1, buf);
        }
    }

    lastWetDryValue = value;
}

void showCurveGraphic(lv_obj_t *image, lv_obj_t *line, bool visible) {
    setHidden(image, !visible);
    setHidden(line, !visible);
}

void syncCurveUi() {
    int32_t index = get_var_transition_curve_index();

    if (objects.transition_curve_roller &&
        lv_roller_get_selected(objects.transition_curve_roller) != index) {
        lv_roller_set_selected(objects.transition_curve_roller,
                               static_cast<uint16_t>(index), LV_ANIM_OFF);
    }

    showCurveGraphic(objects.soft_transition_curve_graphic_1,
                     objects.soft_graphic, index == 0);
    showCurveGraphic(objects.medium_transition_curve_graphic,
                     objects.medium_graphic, index == 1);
    showCurveGraphic(objects.hard_transition_curve_graphic,
                     objects.hard_graphic, index == 2);

    lastCurveIndex = index;
}

void syncResetUi() {
    if (!objects.obj1) return;
    lv_obj_add_state(objects.obj1, LV_STATE_FOCUSED);
    lv_btnmatrix_set_selected_btn(objects.obj1,
                                  static_cast<uint16_t>(resetSelection));
}

void onCurveRollerChanged(lv_event_t *e) {
    lv_obj_t *roller = lv_event_get_target(e);
    set_var_transition_curve_index(
        static_cast<int32_t>(lv_roller_get_selected(roller)));
}

void onResetButtonMatrix(lv_event_t *e) {
    lv_obj_t *matrix = lv_event_get_target(e);
    uint16_t selected = lv_btnmatrix_get_selected_btn(matrix);
    if (selected == 0) {
        uiBridgeResetDefaults();
    } else if (selected == 1) {
        uiBridgeBack();
    }
}

void onBackClicked(lv_event_t *e) {
    (void)e;
    uiBridgeBack();
}

void attachBackClick(lv_obj_t *obj) {
    if (!obj) return;
    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(obj, onBackClicked, LV_EVENT_CLICKED, nullptr);
}

uint16_t meterLevelToMask(float level) {
    if (!(level > 0.0f)) return 0;
    if (level > 1.0f) level = 1.0f;
    int lit = static_cast<int>(level * kMeterSegmentCount) + 1;
    if (lit > kMeterSegmentCount) lit = kMeterSegmentCount;
    return static_cast<uint16_t>((1u << lit) - 1u);
}

void applyMeterMask(lv_obj_t *const lights[kMeterSegmentCount],
                    uint16_t mask) {
    for (int i = 0; i < kMeterSegmentCount; ++i) {
        if (!lights[i]) continue;
        lv_opa_t opa =
            (mask & (1u << i)) ? kMeterLitOpacity : kMeterOffOpacity;
        lv_obj_set_style_bg_opa(lights[i], opa,
                                LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

void initMeterWidgets() {
    for (int s = 0; s < kMeterScreenCount; ++s) {
        lastInputMeterMask[s] = 0xFFFF;
        lastOutputMeterMask[s] = 0xFFFF;
    }

    // Main screen (screen index 0)
    inputMeterLights[0][0] = objects.input_0_to_10_light;
    inputMeterLights[0][1] = objects.input_10_to_20_light;
    inputMeterLights[0][2] = objects.input_20_to_30_light;
    inputMeterLights[0][3] = objects.input_30_to_40_light;
    inputMeterLights[0][4] = objects.input_40_to_50_light;
    inputMeterLights[0][5] = objects.input_50_to_60_light;
    inputMeterLights[0][6] = objects.input_60_to_70_light;
    inputMeterLights[0][7] = objects.input_70_to_80_light;
    inputMeterLights[0][8] = objects.input_80_to_90_light;
    inputMeterLights[0][9] = objects.input_90_to_95_light;
    inputMeterLights[0][10] = objects.input_max_light;
    inputMeterLights[0][11] = objects.input_peak_light;

    outputMeterLights[0][0] = objects.output_0_to_10_light;
    outputMeterLights[0][1] = objects.output_10_to_20_light;
    outputMeterLights[0][2] = objects.output_20_to_30_light;
    outputMeterLights[0][3] = objects.output_30_to_40_light;
    outputMeterLights[0][4] = objects.output_40_to_50_light;
    outputMeterLights[0][5] = objects.output_50_to_60_light;
    outputMeterLights[0][6] = objects.output_60_to_70_light;
    outputMeterLights[0][7] = objects.output_70_to_80_light;
    outputMeterLights[0][8] = objects.output_80_to_90_light;
    outputMeterLights[0][9] = objects.output_90_to_95_light;
    outputMeterLights[0][10] = objects.output_max_light;
    outputMeterLights[0][11] = objects.output_peak_light;

    // Target frequency screen (screen index 1)
    inputMeterLights[1][0] = objects.input_0_to_11;
    inputMeterLights[1][1] = objects.input_10_to_21;
    inputMeterLights[1][2] = objects.input_20_to_31;
    inputMeterLights[1][3] = objects.input_30_to_41;
    inputMeterLights[1][4] = objects.input_40_to_51;
    inputMeterLights[1][5] = objects.input_50_to_61;
    inputMeterLights[1][6] = objects.input_60_to_71;
    inputMeterLights[1][7] = objects.input_70_to_81;
    inputMeterLights[1][8] = objects.input_80_to_91;
    inputMeterLights[1][9] = objects.input_90_to_96;
    inputMeterLights[1][10] = objects.input_max_light_1;
    inputMeterLights[1][11] = objects.input_peak_light_1;

    outputMeterLights[1][0] = objects.output_0_to_11;
    outputMeterLights[1][1] = objects.output_10_to_21;
    outputMeterLights[1][2] = objects.output_20_to_31;
    outputMeterLights[1][3] = objects.output_30_to_41;
    outputMeterLights[1][4] = objects.output_40_to_51;
    outputMeterLights[1][5] = objects.output_50_to_61;
    outputMeterLights[1][6] = objects.output_60_to_71;
    outputMeterLights[1][7] = objects.output_70_to_81;
    outputMeterLights[1][8] = objects.output_80_to_91;
    outputMeterLights[1][9] = objects.output_90_to_96;
    outputMeterLights[1][10] = objects.output_max_light_1;
    outputMeterLights[1][11] = objects.output_peak_light_1;

    // Wet/dry screen (screen index 2)
    inputMeterLights[2][0] = objects.input_0_to_12;
    inputMeterLights[2][1] = objects.input_10_to_22;
    inputMeterLights[2][2] = objects.input_20_to_32;
    inputMeterLights[2][3] = objects.input_30_to_42;
    inputMeterLights[2][4] = objects.input_40_to_52;
    inputMeterLights[2][5] = objects.input_50_to_62;
    inputMeterLights[2][6] = objects.input_60_to_72;
    inputMeterLights[2][7] = objects.input_70_to_82;
    inputMeterLights[2][8] = objects.input_80_to_92;
    inputMeterLights[2][9] = objects.input_90_to_97;
    inputMeterLights[2][10] = objects.input_max_light_2;
    inputMeterLights[2][11] = objects.input_peak_light_2;

    outputMeterLights[2][0] = objects.output_0_to_12;
    outputMeterLights[2][1] = objects.output_10_to_22;
    outputMeterLights[2][2] = objects.output_20_to_32;
    outputMeterLights[2][3] = objects.output_30_to_42;
    outputMeterLights[2][4] = objects.output_40_to_52;
    outputMeterLights[2][5] = objects.output_50_to_62;
    outputMeterLights[2][6] = objects.output_60_to_72;
    outputMeterLights[2][7] = objects.output_70_to_82;
    outputMeterLights[2][8] = objects.output_80_to_92;
    outputMeterLights[2][9] = objects.output_90_to_97;
    outputMeterLights[2][10] = objects.output_max_light_2;
    outputMeterLights[2][11] = objects.output_peak_light_2;

    // Transition curve screen (screen index 3)
    inputMeterLights[3][0] = objects.input_0_to_13;
    inputMeterLights[3][1] = objects.input_10_to_23;
    inputMeterLights[3][2] = objects.input_20_to_33;
    inputMeterLights[3][3] = objects.input_30_to_43;
    inputMeterLights[3][4] = objects.input_40_to_53;
    inputMeterLights[3][5] = objects.input_50_to_63;
    inputMeterLights[3][6] = objects.input_60_to_73;
    inputMeterLights[3][7] = objects.input_70_to_83;
    inputMeterLights[3][8] = objects.input_80_to_93;
    inputMeterLights[3][9] = objects.input_90_to_98;
    inputMeterLights[3][10] = objects.input_max_light_3;
    inputMeterLights[3][11] = objects.input_peak_light_3;

    outputMeterLights[3][0] = objects.output_0_to_13;
    outputMeterLights[3][1] = objects.output_10_to_23;
    outputMeterLights[3][2] = objects.output_20_to_33;
    outputMeterLights[3][3] = objects.output_30_to_43;
    outputMeterLights[3][4] = objects.output_40_to_53;
    outputMeterLights[3][5] = objects.output_50_to_63;
    outputMeterLights[3][6] = objects.output_60_to_73;
    outputMeterLights[3][7] = objects.output_70_to_83;
    outputMeterLights[3][8] = objects.output_80_to_93;
    outputMeterLights[3][9] = objects.output_90_to_98;
    outputMeterLights[3][10] = objects.output_max_light_3;
    outputMeterLights[3][11] = objects.output_peak_light_3;

    // Reset screen (screen index 4)
    inputMeterLights[4][0] = objects.input_0_to_14;
    inputMeterLights[4][1] = objects.input_10_to_24;
    inputMeterLights[4][2] = objects.input_20_to_34;
    inputMeterLights[4][3] = objects.input_30_to_44;
    inputMeterLights[4][4] = objects.input_40_to_54;
    inputMeterLights[4][5] = objects.input_50_to_64;
    inputMeterLights[4][6] = objects.input_60_to_74;
    inputMeterLights[4][7] = objects.input_70_to_84;
    inputMeterLights[4][8] = objects.input_80_to_94;
    inputMeterLights[4][9] = objects.input_90_to_99;
    inputMeterLights[4][10] = objects.input_max_light_4;
    inputMeterLights[4][11] = objects.input_peak_light_4;

    outputMeterLights[4][0] = objects.output_0_to_14;
    outputMeterLights[4][1] = objects.output_10_to_24;
    outputMeterLights[4][2] = objects.output_20_to_34;
    outputMeterLights[4][3] = objects.output_30_to_44;
    outputMeterLights[4][4] = objects.output_40_to_54;
    outputMeterLights[4][5] = objects.output_50_to_64;
    outputMeterLights[4][6] = objects.output_60_to_74;
    outputMeterLights[4][7] = objects.output_70_to_84;
    outputMeterLights[4][8] = objects.output_80_to_94;
    outputMeterLights[4][9] = objects.output_90_to_99;
    outputMeterLights[4][10] = objects.output_max_light_4;
    outputMeterLights[4][11] = objects.output_peak_light_4;
}

}  // namespace

extern "C" {

float get_var_input_volume() { return uiInputVolume; }
void set_var_input_volume(float value) {
    uiInputVolume = clampFloat(value, 0.0f, 1.0f);
}

float get_var_output_volume() { return uiOutputVolume; }
void set_var_output_volume(float value) {
    uiOutputVolume = clampFloat(value, 0.0f, 1.0f);
}

int32_t get_var_target_frequency() { return uiTargetFrequency; }
void set_var_target_frequency(int32_t value) {
    uiTargetFrequency = clampInt32(value, kThresholdMinHz, kThresholdMaxHz);
}

float get_var_wet_dry_percentage() { return uiWetDryPercentage; }
void set_var_wet_dry_percentage(float value) {
    uiWetDryPercentage = clampFloat(value, 0.0f, 100.0f);
}

int32_t get_var_transition_curve_index() { return uiTransitionCurveIndex; }
void set_var_transition_curve_index(int32_t value) {
    uiTransitionCurveIndex = clampInt32(value, 0, kCurveCount - 1);
}

void action_change_screen(lv_event_t *e) {
    if (lv_event_get_target(e) != objects.main_menu_roller) return;

    switch (lv_roller_get_selected(objects.main_menu_roller)) {
        case 0:
            uiBridgeGoToScreen(SCREEN_ID_TARGET_FREQUENCY_MENU);
            break;
        case 1:
            uiBridgeGoToScreen(SCREEN_ID_TRANSITION_CURVE_MENU);
            break;
        case 2:
            uiBridgeGoToScreen(SCREEN_ID_WET_DRY_MENU);
            break;
        case 4:
            uiBridgeGoToScreen(SCREEN_ID_RESET_MENU);
            break;
        default:
            // Tuner screen is not built yet.
            break;
    }
}

void action_show_graphic(lv_event_t *e) {
    (void)e;
    syncCurveUi();
}

}  // extern "C"

void uiBridgeInit() {
    // Target frequency slider: 100 Hz .. 2000 Hz, 10 Hz encoder steps.
    if (objects.frequency_slider) {
        lv_slider_set_range(objects.frequency_slider, kThresholdMinHz,
                            kThresholdMaxHz);
    }
    if (objects.base_frequency) {
        lv_label_set_text_static(objects.base_frequency, "100 Hz");
    }
    if (objects.peak_frequency_1) {
        lv_label_set_text_static(objects.peak_frequency_1, "2000 Hz");
    }

    // Wet/dry slider: 0 .. 100 %.
    if (objects.frequency_slider_1) {
        lv_slider_set_range(objects.frequency_slider_1, 0, 100);
    }
    // Leftover label from the EEZ design; the visible readout is the panel
    // using frequency_label_1.
    setHidden(objects.percentage_label, true);

    if (objects.transition_curve_roller) {
        lv_obj_add_event_cb(objects.transition_curve_roller,
                            onCurveRollerChanged, LV_EVENT_VALUE_CHANGED,
                            nullptr);
    }
    if (objects.obj1) {
        lv_obj_add_event_cb(objects.obj1, onResetButtonMatrix,
                            LV_EVENT_VALUE_CHANGED, nullptr);
    }

    // Tapping a sub-screen title returns to the main menu (future touch).
    attachBackClick(objects.target_frequency);
    attachBackClick(objects.menu_title_2);
    attachBackClick(objects.transition_curve_label);
    attachBackClick(objects.reset_menu_label);

    currentScreenId = SCREEN_ID_MAIN;
    resetSelection = 1;

    syncTargetUi();
    syncWetDryUi();
    syncCurveUi();
    syncResetUi();
    initMeterWidgets();
    uiBridgeSetMeterLevels(0.0f, 0.0f);
}

void uiBridgeUpdate() {
    int32_t target = get_var_target_frequency();
    if (target != lastTargetFrequency) syncTargetUi();

    int32_t wetDry = static_cast<int32_t>(get_var_wet_dry_percentage());
    if (wetDry != lastWetDryValue) syncWetDryUi();

    int32_t curve = get_var_transition_curve_index();
    if (curve != lastCurveIndex) syncCurveUi();
}

void uiBridgeSetMeterLevels(float inputLevel, float outputLevel) {
    int index = currentScreenId - 1;
    if (index < 0 || index >= kMeterScreenCount) return;

    uint16_t inputMask = meterLevelToMask(inputLevel);
    if (inputMask != lastInputMeterMask[index]) {
        applyMeterMask(inputMeterLights[index], inputMask);
        lastInputMeterMask[index] = inputMask;
    }

    uint16_t outputMask = meterLevelToMask(outputLevel);
    if (outputMask != lastOutputMeterMask[index]) {
        applyMeterMask(outputMeterLights[index], outputMask);
        lastOutputMeterMask[index] = outputMask;
    }
}

void uiBridgeRotate(int delta) {
    if (delta == 0) return;

    switch (currentScreenId) {
        case SCREEN_ID_MAIN: {
            if (!objects.main_menu_roller) return;
            int32_t count = static_cast<int32_t>(
                lv_roller_get_option_cnt(objects.main_menu_roller));
            if (count <= 0) return;
            int32_t selected = static_cast<int32_t>(
                lv_roller_get_selected(objects.main_menu_roller));
            selected = (selected + delta) % count;
            if (selected < 0) selected += count;
            lv_roller_set_selected(objects.main_menu_roller,
                                   static_cast<uint16_t>(selected),
                                   LV_ANIM_OFF);
            break;
        }
        case SCREEN_ID_TARGET_FREQUENCY_MENU:
            set_var_target_frequency(get_var_target_frequency() +
                                     delta * kThresholdStepHz);
            syncTargetUi();
            break;
        case SCREEN_ID_WET_DRY_MENU:
            set_var_wet_dry_percentage(get_var_wet_dry_percentage() +
                                       static_cast<float>(delta) *
                                           kWetDryStepPercent);
            syncWetDryUi();
            break;
        case SCREEN_ID_TRANSITION_CURVE_MENU: {
            int32_t index = get_var_transition_curve_index() + delta;
            index %= kCurveCount;
            if (index < 0) index += kCurveCount;
            set_var_transition_curve_index(index);
            syncCurveUi();
            break;
        }
        case SCREEN_ID_RESET_MENU:
            resetSelection = (resetSelection + delta) % 2;
            if (resetSelection < 0) resetSelection += 2;
            syncResetUi();
            break;
        default:
            break;
    }
}

void uiBridgeClick() {
    switch (currentScreenId) {
        case SCREEN_ID_MAIN: {
            if (!objects.main_menu_roller) return;
            uint16_t selected =
                lv_roller_get_selected(objects.main_menu_roller);
            switch (selected) {
                case 0:
                    uiBridgeGoToScreen(SCREEN_ID_TARGET_FREQUENCY_MENU);
                    break;
                case 1:
                    uiBridgeGoToScreen(SCREEN_ID_TRANSITION_CURVE_MENU);
                    break;
                case 2:
                    uiBridgeGoToScreen(SCREEN_ID_WET_DRY_MENU);
                    break;
                case 4:
                    uiBridgeGoToScreen(SCREEN_ID_RESET_MENU);
                    break;
                default:
                    // Tuner screen is not built yet.
                    break;
            }
            break;
        }
        case SCREEN_ID_RESET_MENU:
            if (resetSelection == 0) {
                uiBridgeResetDefaults();
            } else {
                uiBridgeBack();
            }
            break;
        default:
            uiBridgeBack();
            break;
    }
}

void uiBridgeLongPress() { uiBridgeBack(); }

void uiBridgeBack() {
    if (currentScreenId != SCREEN_ID_MAIN) {
        uiBridgeGoToScreen(SCREEN_ID_MAIN);
    }
}

lv_obj_t *screenObjectForId(int screenId) {
    switch (screenId) {
        case SCREEN_ID_MAIN:
            return objects.main;
        case SCREEN_ID_TARGET_FREQUENCY_MENU:
            return objects.target_frequency_menu;
        case SCREEN_ID_WET_DRY_MENU:
            return objects.wet_dry_menu;
        case SCREEN_ID_TRANSITION_CURVE_MENU:
            return objects.transition_curve_menu;
        case SCREEN_ID_RESET_MENU:
            return objects.reset_menu;
        default:
            return nullptr;
    }
}

void uiBridgeGoToScreen(int screenId) {
    if (screenId < _SCREEN_ID_FIRST || screenId > _SCREEN_ID_LAST) return;
    lv_obj_t *screen = screenObjectForId(screenId);
    if (!screen) return;

    if (screenId == SCREEN_ID_RESET_MENU) {
        resetSelection = 1;
        syncResetUi();
    }

    currentScreenId = screenId;
    // Load without the generated fade animation: fewer redraws means less
    // display traffic coupled into the audio path.
    lv_scr_load_anim(screen, LV_SCR_LOAD_ANIM_NONE, 0, 0, false);
}

void uiBridgeResetDefaults() {
    set_var_input_volume(kDefaultInputVolume);
    set_var_output_volume(kDefaultOutputVolume);
    set_var_target_frequency(kDefaultThresholdHz);
    set_var_wet_dry_percentage(kDefaultWetDryPercent);
    set_var_transition_curve_index(kDefaultCurveIndex);

    resetSelection = 1;
    syncTargetUi();
    syncWetDryUi();
    syncCurveUi();
    syncResetUi();

    if (objects.main_menu_roller) {
        lv_roller_set_selected(objects.main_menu_roller, 0, LV_ANIM_OFF);
    }
    uiBridgeGoToScreen(SCREEN_ID_MAIN);
}

int uiBridgeCurrentScreen() { return currentScreenId; }
