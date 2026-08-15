// PC entry point for the ESP32-Pet shared code.
//
// Usage: build via `pc/CMakeLists.txt`, then run the produced
// `esp32_pet_pc.exe`. Persisted pet state lands in ./esp32_pet_data/.

#include "lvgl.h"
#include "drivers/sdl/lv_sdl_window.h"

#include "app/pet_ui.h"
#include "plat/plat.h"

#include <cstdio>

namespace lvgl_app {
void pc_init(void);
}

int main(void)
{
    lvgl_app::pc_init();

    int rc = pet::PetUi::start_ui();
    if (rc != 0) {
        fprintf(stderr, "PetUi::start_ui failed (%d)\n", rc);
        return 1;
    }

    printf("[pc] main loop running (close the window to exit)\n");
    while (true) {
        lv_timer_handler();
        plat::sleep_ms(5);
    }
}
