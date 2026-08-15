/**
 * LVGL desktop configuration for the ESP32-Pet PC build.
 * Mirrors the ESP32 sdkconfig defaults (16bpp, RGB565A8) but uses the
 * SDL driver instead of an LCD panel.
 */
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_OS_DEFAULT_LINUX 0
#define LV_OS_DEFAULT_WINDOWS 0

#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 0
#define LV_COLOR_SCREEN_TRANSP 0

#define LV_DPI_DEF 130
#define LV_DRAW_SW_DRAW_UNIT_CNT 1
#define LV_DRAW_SW_SUPPORT_RGB565A8 1

#define LV_USE_SDL 1

/* ---- widgets used by the pet app ---- */
#define LV_USE_LABEL 1
#define LV_USE_BAR 1
#define LV_USE_BUTTON 1
#define LV_USE_LIST 1
#define LV_USE_IMAGE 1
#define LV_USE_TEXTAREA 1
#define LV_USE_KEYBOARD 1
#define LV_USE_ANIMIMG 0
#define LV_USE_CANVAS 0

#define LV_USE_ANIM 1
#define LV_USE_TIMER 1

/* ---- fonts used by the app ---- */
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

/* ---- logging ---- */
#define LV_USE_LOG 0
#define LV_LOG_LEVEL LV_LOG_LEVEL_WARN

/* ---- memory ---- */
#define LV_MEM_SIZE (128 * 1024)
#define LV_MEM_CUSTOM 0

#define LV_USE_STDLIB_MALLOC 1
#define LV_USE_STDLIB_STRING 1
#define LV_USE_STDLIB_SPRINTF 1

/* ---- misc ---- */
#define LV_USE_ASSERT_NULL 1
#define LV_USE_USER_DATA 1
#define LV_USE_OBJ_ASSERT 0
#define LV_USE_BUILTIN_SNAPSHOT 0

#define LV_USE_BIDI 0
#define LV_USE_ARABIC_PERSIAN_CHARS 0

#endif /* LV_CONF_H */
