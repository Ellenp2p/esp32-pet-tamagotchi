#pragma once

#include <stdint.h>

// Desktop stub of app::WifiManager — reports Idle state with no scan
// results. Keeps the same public surface as the real ESP32 driver so
// shared UI code compiles unchanged.
namespace app {

enum class wifi_conn_state : int {
    Idle       = 0,
    Scanning   = 1,
    Connecting = 2,
    Connected  = 3,
    Failed     = 4,
    Disconnected = 5,
};

struct wifi_status {
    wifi_conn_state state;
    char     ssid[33];
    char     ip[16];
    int8_t   rssi;
    uint8_t  pad;
};

} // namespace app

// Mirror of esp_wifi.h wifi_ap_record_t (only the fields the UI uses).
typedef struct {
    uint8_t  bssid[6];
    int8_t   rssi;
    int      authmode;
    char     ssid[33];
} wifi_ap_record_t;

#define WIFI_AUTH_OPEN 0

#include "esp_err.h"
#include <stddef.h>

namespace app {

class WifiManager {
public:
    static WifiManager &instance() noexcept;

    int  init() noexcept;
    void get_status(wifi_status &out) noexcept;
    int  scan_start() noexcept;
    bool is_scan_done() noexcept;
    int  scan_count() noexcept;
    const wifi_ap_record_t *scan_results() noexcept;
    int  connect(const char *ssid, const char *password) noexcept;
    int  disconnect() noexcept;
    int  forget() noexcept;
    bool get_saved_credentials(char *out_ssid, size_t ssid_sz,
                               char *out_pass, size_t pass_sz) noexcept;

private:
    WifiManager() = default;

    wifi_status         status_ = {};
    wifi_ap_record_t    scan_[1]{};
    int                 scan_count_ = 0;
};

} // namespace app
