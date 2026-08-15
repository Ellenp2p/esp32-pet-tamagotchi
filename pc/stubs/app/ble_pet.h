#pragma once

#include "esp_err.h"

// Desktop stub of pet_ble::BlePet — nothing is advertised.
namespace pet_ble {

class BlePet {
public:
    static BlePet &instance() noexcept;

    void notify_state() noexcept;

private:
    BlePet() = default;
};

} // namespace pet_ble
