#ifndef APP_UI_BRIDGE_H
#define APP_UI_BRIDGE_H

// Connects the EEZ-generated LVGL screens to the BridgeAble app state.
//
// The generated UI files in firmware/src/ui/ are treated as read-only. This
// module configures widget ranges/bindings at runtime and implements the EEZ
// actions (action_change_screen, action_show_graphic) plus the EEZ variable
// getters/setters.

void uiBridgeInit();
void uiBridgeUpdate();

// Drive the input/output level meters (normalized 0..1 levels) on the active
// screen. Called from the audio meter processing in main.cpp.
void uiBridgeSetMeterLevels(float inputLevel, float outputLevel);
// Turn every meter segment off on all screens.
void uiBridgeClearMeters();

// Input actions used by the physical encoder and the serial bring-up console.
void uiBridgeRotate(int delta);
void uiBridgeClick();
void uiBridgeLongPress();
void uiBridgeBack();
void uiBridgeGoToScreen(int screenId);
void uiBridgeResetDefaults();
int uiBridgeCurrentScreen();

#endif
