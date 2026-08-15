#include "pet_meta.h"
#include "pet_state.h"
#include "plat/plat.h"

#include <ctime>

namespace pet {

static const char *TAG = "pet_meta";
static const char *kNamespace  = "pet_meta";
static const char *kKeyStreak      = "streak";
static const char *kKeyLastOpenDay = "last_day";

PetMeta &PetMeta::instance() noexcept
{
    static PetMeta s;
    return s;
}

int PetMeta::today_epoch_day() noexcept
{
    time_t now = 0;
    time(&now);
    if (now < 86400) {
        return 0;
    }
    return (int)(now / 86400);
}

int PetMeta::record_open_day_and_reward(int today_epoch_day) noexcept
{
    if (today_epoch_day <= 0) {
        plat::log_w(TAG, "Skipping streak check: time not set (NTP?)");
        return 0;
    }

    int32_t streak = 0;
    int32_t last_open = 0;
    if (plat::kv_get_i32(kNamespace, kKeyStreak, &streak) != plat::KErr::Ok) {
        streak = 0;
    }
    if (plat::kv_get_i32(kNamespace, kKeyLastOpenDay, &last_open) != plat::KErr::Ok) {
        last_open = 0;
    }

    int new_streak = 0;
    int reward = 0;
    if (last_open == 0) {
        new_streak = 1;
        reward = 10;
    } else if (today_epoch_day == last_open) {
        plat::log_i(TAG, "Streak unchanged (same day, streak=%d)", (int)streak);
        return streak;
    } else if (today_epoch_day == last_open + 1) {
        new_streak = streak + 1;
        reward = 10;
    } else {
        new_streak = 1;
        reward = 10;
    }

    Pet::instance().add_coins(reward);
    plat::kv_set_i32(kNamespace, kKeyStreak, new_streak);
    plat::kv_set_i32(kNamespace, kKeyLastOpenDay, today_epoch_day);
    plat::kv_commit(kNamespace);
    Pet::instance().record_open_day(today_epoch_day);
    plat::log_i(TAG, "Streak updated: streak %d -> %d, +%d coins",
                (int)streak, new_streak, reward);
    return new_streak;
}

void PetMeta::clear() noexcept
{
    plat::kv_erase(kNamespace, kKeyStreak);
    plat::kv_erase(kNamespace, kKeyLastOpenDay);
    plat::kv_commit(kNamespace);
}

} // namespace pet
