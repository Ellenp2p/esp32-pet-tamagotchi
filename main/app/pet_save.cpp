#include "pet_save.h"
#include "pet_state.h"
#include "plat/plat.h"

#include <cstring>

namespace pet {

static const char *TAG = "pet_save";
static const char *kNamespace = "pet_save";
static const char *kKeyV1     = "state";
static const char *kKeyV2     = "state_v2";

#if defined(_MSC_VER)
#pragma pack(push, 1)
#endif
struct Snapshot {
    int32_t fullness;
    int32_t happiness;
    int32_t energy;
    int32_t health;
    int32_t coins;
    int32_t level;
    int32_t age_ticks;
    uint8_t sleeping;

    uint8_t  stage;
    uint8_t  _pad0;
    uint8_t  _pad1;
    uint8_t  _pad2;
    int32_t  stage_entered_tick;
    int32_t  last_open_day;
} 
#if !defined(_MSC_VER)
__attribute__((packed))
#endif
;
#if defined(_MSC_VER)
#pragma pack(pop)
#endif

static_assert(sizeof(Snapshot) == 41, "Snapshot size changed; update kKeyV2 consumers");

PetSave &PetSave::instance() noexcept
{
    static PetSave s;
    return s;
}

int PetSave::init() noexcept
{
    plat::log_i(TAG, "NVS namespace '%s' ready", kNamespace);
    return 0;
}

static void apply_v1(Pet &pet, const Snapshot &s)
{
    pet.apply_snapshot(
        s.fullness, s.happiness, s.energy, s.health,
        s.coins, s.level, s.age_ticks, s.sleeping != 0,
        0, s.age_ticks, 0);
}

int PetSave::load(Pet &pet) noexcept
{
    {
        Snapshot snap;
        size_t size = sizeof(snap);
        plat::KErr err = plat::kv_get_blob(kNamespace, kKeyV2, &snap, &size);
        if (err == plat::KErr::Ok) {
            if (size == sizeof(snap)) {
                pet.apply_snapshot(
                    snap.fullness, snap.happiness, snap.energy, snap.health,
                    snap.coins, snap.level, snap.age_ticks, snap.sleeping != 0,
                    snap.stage, snap.stage_entered_tick, snap.last_open_day);
                plat::log_i(TAG, "Loaded v2 snapshot: F=%d Ha=%d E=%d He=%d coins=%d Lv%d age=%ds sleep=%d stage=%d last_open=%d",
                            (int)snap.fullness, (int)snap.happiness, (int)snap.energy, (int)snap.health,
                            (int)snap.coins, (int)snap.level, (int)snap.age_ticks, (int)snap.sleeping,
                            (int)snap.stage, (int)snap.last_open_day);
                return 0;
            }
            plat::log_w(TAG, "v2 snapshot size mismatch (%u != %u); trying v1",
                        (unsigned)size, (unsigned)sizeof(snap));
        } else if (err != plat::KErr::NotFound) {
            plat::log_e(TAG, "kv_get_blob(v2) failed");
            return -1;
        }
    }

    {
        Snapshot snap{};
        size_t size = 29;
        plat::KErr err = plat::kv_get_blob(kNamespace, kKeyV1, &snap, &size);
        if (err == plat::KErr::NotFound) {
            plat::log_i(TAG, "No saved snapshot; using defaults");
            return 0;
        }
        if (err != plat::KErr::Ok) {
            plat::log_e(TAG, "kv_get_blob(v1) failed");
            return -1;
        }
        if (size != 29) {
            plat::log_w(TAG, "v1 snapshot size mismatch (%u != 29); ignoring", (unsigned)size);
            return 0;
        }
        apply_v1(pet, snap);
        plat::log_i(TAG, "Loaded v1 snapshot (v0.5.x); migrated: F=%d Ha=%d E=%d He=%d coins=%d Lv%d age=%ds sleep=%d",
                    (int)snap.fullness, (int)snap.happiness, (int)snap.energy, (int)snap.health,
                    (int)snap.coins, (int)snap.level, (int)snap.age_ticks, (int)snap.sleeping);
        return save_if_dirty(pet, true);
    }
}

int PetSave::save_if_dirty(Pet &pet, bool force) noexcept
{
    if (!force && !pet.is_dirty()) {
        return 0;
    }

    State s = pet.get_state();
    Snapshot snap = {
        .fullness         = s.fullness,
        .happiness        = s.happiness,
        .energy           = s.energy,
        .health           = s.health,
        .coins            = s.coins,
        .level            = s.level,
        .age_ticks        = s.age_ticks,
        .sleeping         = (uint8_t)(pet.is_sleeping() ? 1 : 0),
        .stage            = (uint8_t)s.stage,
        ._pad0 = 0, ._pad1 = 0, ._pad2 = 0,
        .stage_entered_tick = pet.stage_entered_tick(),
        .last_open_day    = pet.last_open_day(),
    };

    plat::KErr err = plat::kv_set_blob(kNamespace, kKeyV2, &snap, sizeof(snap));
    if (err != plat::KErr::Ok) {
        plat::log_e(TAG, "kv_set_blob(v2) failed");
        return -1;
    }
    err = plat::kv_commit(kNamespace);
    if (err != plat::KErr::Ok) {
        plat::log_e(TAG, "kv_commit failed");
        return -1;
    }
    pet.clear_dirty();
    plat::log_i(TAG, "Snapshot saved (v2)");
    return 0;
}

int PetSave::clear() noexcept
{
    plat::kv_erase(kNamespace, kKeyV1);
    plat::kv_erase(kNamespace, kKeyV2);
    return plat::kv_commit(kNamespace) == plat::KErr::Ok ? 0 : -1;
}

} // namespace pet
