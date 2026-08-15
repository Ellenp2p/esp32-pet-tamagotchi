#pragma once

namespace pet {

class Pet;

class PetSave {
public:
    static PetSave &instance() noexcept;

    int  init() noexcept;
    int  load(Pet &pet) noexcept;
    int  save_if_dirty(Pet &pet, bool force = false) noexcept;
    int  clear() noexcept;

private:
    PetSave() = default;
};

} // namespace pet
