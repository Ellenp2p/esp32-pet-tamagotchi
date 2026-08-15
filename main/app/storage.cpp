#include "storage.h"

#include "esp_log.h"
#include "esp_littlefs.h"

namespace app {

static const char *TAG = "storage";
static bool s_mounted = false;

const char *kStoragePath = "/littlefs";

esp_err_t storage_mount() noexcept
{
    if (s_mounted) return ESP_OK;

    esp_vfs_littlefs_conf_t conf = {
        .base_path = kStoragePath,
        .partition_label = "storage",
        .format_if_mount_failed = true,
        .grow_on_mount = true,
    };

    esp_err_t err = esp_vfs_littlefs_register(&conf);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to mount LittleFS: %s", esp_err_to_name(err));
        return err;
    }

    size_t total = 0, used = 0;
    esp_littlefs_info(conf.partition_label, &total, &used);
    ESP_LOGI(TAG, "Mounted: %s, total=%uKB used=%uKB",
             kStoragePath, (unsigned)(total / 1024), (unsigned)(used / 1024));

    s_mounted = true;
    return ESP_OK;
}

void storage_unmount() noexcept
{
    if (!s_mounted) return;
    esp_vfs_littlefs_unregister("storage");
    s_mounted = false;
    ESP_LOGI(TAG, "Unmounted");
}

} // namespace app
