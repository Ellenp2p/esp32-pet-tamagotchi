#pragma once

#include "esp_err.h"

#include <cstddef>

namespace pet {
namespace util {

// Desktop stub of util::HttpClient — always returns an error so the AI
// Usage page shows "no wifi"/offline state.
struct HttpResponse {
    int      status = 0;
    int      err    = ESP_OK;
    int      bytes = 0;

    bool ok() const noexcept {
        return err == ESP_OK && status >= 200 && status < 300;
    }
};

class HttpClient {
public:
    HttpClient() noexcept = default;

    HttpResponse fetch(const char *url,
                       const char *bearer,
                       char       *out,
                       size_t      cap) noexcept;

private:
    static constexpr int kTimeoutMs = 8000;
};

} // namespace util
} // namespace pet
