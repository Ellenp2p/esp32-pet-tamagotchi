#include "app/screen_power.h"
#include "plat/plat.h"

namespace pet {

static const char *TAG = "screen_power";

ScreenPower &ScreenPower::instance()
{
    static ScreenPower s;
    return s;
}

void ScreenPower::init()
{
    plat::log_i(TAG, "ScreenPower stub init (desktop build)");
}

void ScreenPower::set_timeout(ScreenTimeout t)
{
    timeout_ = t;
    plat::log_i(TAG, "timeout set (stub)");
}

void ScreenPower::note_input() {}
void ScreenPower::lock_now() {}
void ScreenPower::wake_up() {}

} // namespace pet
