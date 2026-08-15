#include "app/util/HttpClient.h"
#include "plat/plat.h"

namespace pet {
namespace util {

static const char *TAG = "HttpClient";

HttpResponse HttpClient::fetch(const char *url,
                               const char *bearer,
                               char       *out,
                               size_t      cap) noexcept
{
    (void)bearer;
    if (out && cap > 0) out[0] = 0;
    plat::log_w(TAG, "fetch(%s): no HTTP on desktop build", url);
    return HttpResponse{ 0, ESP_FAIL, 0 };
}

} // namespace util
} // namespace pet
