// Desktop LVGL bring-up using the built-in SDL driver.
//
// Replacements for the ESP32's lvgl_init.cpp: no BSP, no esp_lvgl_port —
// just lv_init() + an SDL window + mouse + keyboard input devices.

#include "lvgl.h"
#include "drivers/sdl/lv_sdl_window.h"

#include <cstdio>

namespace lvgl_app {

void pc_init(void)
{
    lv_init();

    // Physical panel is 320x240; scale up the SDL window for readability.
    lv_display_t *disp = lv_sdl_window_create(320, 240);
    lv_sdl_window_set_zoom(disp, 2.0f);
    lv_sdl_window_set_title(disp, "ESP32-Pet (PC simulator)");

    lv_sdl_mouse_create();      // mouse click = touch
    lv_sdl_keyboard_create();   // keyboard = LVGL keyboard / textarea

    printf("[sdl] LVGL desktop init done\n");
}

} // namespace lvgl_app
