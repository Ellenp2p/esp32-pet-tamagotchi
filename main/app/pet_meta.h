#pragma once

namespace pet {

class PetMeta {
public:
    static PetMeta &instance() noexcept;

    int  today_epoch_day() noexcept;
    int  record_open_day_and_reward(int today_epoch_day) noexcept;
    void clear() noexcept;

private:
    PetMeta() = default;
};

} // namespace pet
