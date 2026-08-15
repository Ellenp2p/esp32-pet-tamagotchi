#include "app/ble_pet.h"

namespace pet_ble {

BlePet &BlePet::instance() noexcept
{
    static BlePet s;
    return s;
}

void BlePet::notify_state() noexcept {}

} // namespace pet_ble
