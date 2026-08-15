#pragma once

namespace pet {

// PetMainTask owns the 100 ms worker loop that drives pet decay, save
// throttling, shake / wake detection and BLE notifications. Extracted
// from pet_ui.cpp so the task's lifecycle and counters live as class
// members instead of file-scope statics.
class PetMainTask {
public:
    static PetMainTask &instance() noexcept;

    void start() noexcept;

private:
    PetMainTask() = default;

    static void task_trampoline(void *arg);
    void task_loop();

    bool started_ = false;
};

}  // namespace pet
