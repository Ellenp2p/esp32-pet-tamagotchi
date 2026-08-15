#pragma once

#include <cstdint>

// Desktop stub of pet::ScreenPower — the screen never auto-off's.
namespace pet {

enum class ScreenTimeout : uint8_t {
    Off = 0,   // never auto-off
    Min2 = 1,
    Min5 = 2,
};

enum class PowerState : uint8_t {
    On = 0,
    Off = 1,
};

class ScreenPower {
public:
    static ScreenPower &instance();

    void init();
    void set_timeout(ScreenTimeout t);
    ScreenTimeout timeout() const { return timeout_; }
    PowerState    state()   const { return state_; }
    void note_input();
    void lock_now();
    void wake_up();

private:
    ScreenPower() = default;

    ScreenTimeout timeout_ = ScreenTimeout::Off;
    PowerState    state_   = PowerState::On;
};

} // namespace pet
