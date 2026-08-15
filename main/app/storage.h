#pragma once

#include "esp_err.h"

namespace app {

// Mount point for the LittleFS storage partition.
extern const char *kStoragePath;

// Mount the "storage" partition as LittleFS. Safe to call multiple times
// (idempotent — subsequent calls are no-ops if already mounted).
esp_err_t storage_mount() noexcept;

// Unmount and release resources.
void storage_unmount() noexcept;

} // namespace app
