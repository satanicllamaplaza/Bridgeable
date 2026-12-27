#ifndef LV_CONF_H
#define LV_CONF_H

/* ===== Color ===== */
#define LV_COLOR_DEPTH 16

/* ===== Memory ===== */
/* Put large constant LVGL data (fonts, images) in Teensy 4 flash, not RAM1. */
#define LV_ATTRIBUTE_LARGE_CONST __attribute__((section(".flashmem")))
#define LV_MEM_CUSTOM 0
#define LV_MEM_SIZE (64U * 1024U)  /* 64 KB — more room with 19 fonts loaded */
#define LV_MEM_ADR 0

/* ===== Tick ===== */
#define LV_TICK_CUSTOM 1
#define LV_TICK_CUSTOM_INCLUDE <Arduino.h>
#define LV_TICK_CUSTOM_SYS_TIME_EXPR (millis())

/* ===== Fonts — All sizes EEZ Studio References ===== */
#define LV_FONT_MONTSERRAT_8  1
#define LV_FONT_MONTSERRAT_10 1
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_18 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_22 1
#define LV_FONT_MONTSERRAT_24 1
#define LV_FONT_MONTSERRAT_26 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_MONTSERRAT_30 1
#define LV_FONT_MONTSERRAT_32 1
#define LV_FONT_MONTSERRAT_34 1
#define LV_FONT_MONTSERRAT_36 1
#define LV_FONT_MONTSERRAT_38 1
#define LV_FONT_MONTSERRAT_40 1
#define LV_FONT_MONTSERRAT_42 1
#define LV_FONT_MONTSERRAT_44 1
#define LV_FONT_MONTSERRAT_46 1
#define LV_FONT_MONTSERRAT_48 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

/* ===== Features ===== */
#define LV_USE_EXT_CLICK_AREA 0
#define LV_USE_FLEX 1
#define LV_USE_GRID 0
#define LV_USE_LOG 0
#define LV_USE_PERF_MONITOR 0

/* ===== Display Buffer ===== */
#define LV_DISP_DEF_REFR_PERIOD 30
#define LV_DRAW_BUF_STRIDE_ALIGN 1
#define LV_DRAW_BUF_ALIGN 4

#endif
