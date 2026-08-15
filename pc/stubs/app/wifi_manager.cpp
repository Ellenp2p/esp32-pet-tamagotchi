#include "app/wifi_manager.h"
#include "plat/plat.h"

namespace app {

static const char *TAG = "wifi_manager";

WifiManager &WifiManager::instance() noexcept
{
    static WifiManager s;
    return s;
}

int WifiManager::init() noexcept
{
    plat::log_i(TAG, "WifiManager stub init (desktop build)");
    status_.state = wifi_conn_state::Idle;
    return ESP_OK;
}

void WifiManager::get_status(wifi_status &out) noexcept
{
    out = status_;
}

int WifiManager::scan_start() noexcept
{
    plat::log_w(TAG, "scan_start: no Wi-Fi on desktop");
    return ESP_OK;
}

bool WifiManager::is_scan_done() noexcept { return true; }
int  WifiManager::scan_count() noexcept { return 0; }
const wifi_ap_record_t *WifiManager::scan_results() noexcept { return scan_; }

int WifiManager::connect(const char *ssid, const char *password) noexcept
{
    (void)ssid; (void)password;
    plat::log_w(TAG, "connect: no Wi-Fi on desktop");
    return ESP_FAIL;
}

int WifiManager::disconnect() noexcept { return ESP_OK; }
int WifiManager::forget() noexcept { return ESP_OK; }

bool WifiManager::get_saved_credentials(char *out_ssid, size_t ssid_sz,
                                        char *out_pass, size_t pass_sz) noexcept
{
    (void)out_ssid; (void)ssid_sz; (void)out_pass; (void)pass_sz;
    return false;
}

} // namespace app
