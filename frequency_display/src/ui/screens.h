#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl/lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// Screens

enum ScreensEnum {
    _SCREEN_ID_FIRST = 1,
    SCREEN_ID_MAIN = 1,
    _SCREEN_ID_LAST = 1
};

typedef struct _objects_t {
    lv_obj_t *main;
    lv_obj_t *master_container;
    lv_obj_t *freq_container;
    lv_obj_t *freq_title_label;
    lv_obj_t *freq_data_label;
    lv_obj_t *cpu_container;
    lv_obj_t *cpu_title_label;
    lv_obj_t *freq_data_label_1;
    lv_obj_t *memory_container;
    lv_obj_t *memory_title_label;
    lv_obj_t *memory_data_label;
} objects_t;

extern objects_t objects;

void create_screen_main();
void tick_screen_main();

void tick_screen_by_id(enum ScreensEnum screenId);
void tick_screen(int screen_index);

void create_screens();

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/