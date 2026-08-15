#include "ui_main_task.h"

#include "pet_state.h"
#include "pet_idle_events.h"
#include "pet_save.h"
#include "app/screen_power.h"
#include "app/ble_pet.h"
#include "bsp/bsp_qmi8658.h"
#include "plat/plat.h"

namespace pet {

static const char *TAG = "PetMainTask";

PetMainTask &PetMainTask::instance() noexcept
{
    static PetMainTask s;
    return s;
}

void PetMainTask::task_trampoline(void *arg)
{
    static_cast<PetMainTask *>(arg)->task_loop();
}

void PetMainTask::task_loop()
{
    bsp::QMI8658_Data imu_data;
    int notify_counter = 0;
    int save_counter = 0;
    PetIdleEvents::instance().init();

    while (true) {
        Pet::instance().update();
        PetIdleEvents::instance().tick(Pet::instance().get_state().age_ticks);

        if (Pet::instance().is_dirty()) {
            if (++save_counter >= 50) {
                PetSave::instance().save_if_dirty(Pet::instance(), false);
                save_counter = 0;
            }
        } else {
            save_counter = 0;
        }

        if (bsp::QMI8658::instance().read(&imu_data) == 0) {
            // A permissive wake-motion detector runs alongside the strict
            // play-shake detector. detect_wake_motion() is called on every
            // sample so the screen can wake up even when the user only
            // gives a small pickup jolt.
            bool woke = bsp::QMI8658::instance().detect_wake_motion(imu_data);
            if (woke) {
                pet::ScreenPower::instance().note_input();
            }
            if (bsp::QMI8658::instance().detect_shake(imu_data)) {
                plat::log_i(TAG, "Shake detected!");
                pet::ScreenPower::instance().note_input();
                if (!Pet::instance().is_sleeping()) {
                    Pet::instance().play();
                } else {
                    Pet::instance().wake_up();
                }
            }
        }

        if (++notify_counter >= 20) {
            pet_ble::BlePet::instance().notify_state();
            notify_counter = 0;
        }

        plat::sleep_ms(100);
    }
}

void PetMainTask::start() noexcept
{
    if (started_) return;
    if (!plat::task_create("pet_task", 4096, task_trampoline, this)) {
        plat::log_e(TAG, "failed to create pet_task");
    } else {
        started_ = true;
        plat::log_i(TAG, "pet_task started");
    }
}

}  // namespace pet
