// ESP-IDF implementation of the platform abstraction layer.

#include "plat/plat.h"

#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <cstdarg>
#include <cstdio>

namespace plat {

// ---- logging -----------------------------------------------------------

static void log_at(esp_log_level_t level, const char *tag, const char *fmt, va_list ap)
{
    char buf[256];
    vsnprintf(buf, sizeof(buf), fmt, ap);
    esp_log_write(level, tag, "%s", buf);
}

void log_i(const char *tag, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    log_at(ESP_LOG_INFO, tag, fmt, ap);
    va_end(ap);
}

void log_w(const char *tag, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    log_at(ESP_LOG_WARN, tag, fmt, ap);
    va_end(ap);
}

void log_e(const char *tag, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    log_at(ESP_LOG_ERROR, tag, fmt, ap);
    va_end(ap);
}

// ---- random ------------------------------------------------------------

uint32_t random_u32(void)
{
    return esp_random();
}

// ---- time --------------------------------------------------------------

uint64_t millis(void)
{
    return (uint64_t)(esp_timer_get_time() / 1000);
}

void sleep_ms(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

// ---- tasks -------------------------------------------------------------

namespace {

struct TaskCtx {
    task_fn_t fn;
    void *arg;
};

void task_trampoline(void *p)
{
    auto *ctx = static_cast<TaskCtx *>(p);
    ctx->fn(ctx->arg);
    // Task functions are expected to loop forever; if they return, exit.
    heap_caps_free(ctx);
    vTaskDelete(nullptr);
}

} // namespace

bool task_create(const char *name, uint32_t stack_bytes, task_fn_t fn, void *arg)
{
    auto *ctx = static_cast<TaskCtx *>(heap_caps_malloc(sizeof(TaskCtx), MALLOC_CAP_DEFAULT));
    if (!ctx) return false;
    ctx->fn = fn;
    ctx->arg = arg;

    TaskHandle_t h = nullptr;
    BaseType_t rc = xTaskCreate(task_trampoline, name, stack_bytes, ctx, 5, &h);
    return rc == pdPASS;
}

// ---- key-value storage -------------------------------------------------

static esp_err_t open_ns(const char *ns, nvs_handle_t *out)
{
    return nvs_open(ns, NVS_READWRITE, out);
}

KErr kv_get_i32(const char *ns, const char *key, int32_t *out)
{
    nvs_handle_t h;
    if (open_ns(ns, &h) != ESP_OK) return KErr::Fail;
    esp_err_t e = nvs_get_i32(h, key, out);
    nvs_close(h);
    if (e == ESP_ERR_NVS_NOT_FOUND) return KErr::NotFound;
    return (e == ESP_OK) ? KErr::Ok : KErr::Fail;
}

KErr kv_set_i32(const char *ns, const char *key, int32_t v)
{
    nvs_handle_t h;
    if (open_ns(ns, &h) != ESP_OK) return KErr::Fail;
    esp_err_t e = nvs_set_i32(h, key, v);
    if (e == ESP_OK) e = nvs_commit(h);
    nvs_close(h);
    return (e == ESP_OK) ? KErr::Ok : KErr::Fail;
}

KErr kv_get_str(const char *ns, const char *key, char *buf, size_t *sz)
{
    nvs_handle_t h;
    if (open_ns(ns, &h) != ESP_OK) return KErr::Fail;
    esp_err_t e = nvs_get_str(h, key, buf, sz);
    nvs_close(h);
    if (e == ESP_ERR_NVS_NOT_FOUND) return KErr::NotFound;
    return (e == ESP_OK) ? KErr::Ok : KErr::Fail;
}

KErr kv_set_str(const char *ns, const char *key, const char *v)
{
    nvs_handle_t h;
    if (open_ns(ns, &h) != ESP_OK) return KErr::Fail;
    esp_err_t e = nvs_set_str(h, key, v);
    if (e == ESP_OK) e = nvs_commit(h);
    nvs_close(h);
    return (e == ESP_OK) ? KErr::Ok : KErr::Fail;
}

KErr kv_get_blob(const char *ns, const char *key, void *buf, size_t *sz)
{
    nvs_handle_t h;
    if (open_ns(ns, &h) != ESP_OK) return KErr::Fail;
    esp_err_t e = nvs_get_blob(h, key, buf, sz);
    nvs_close(h);
    if (e == ESP_ERR_NVS_NOT_FOUND) return KErr::NotFound;
    return (e == ESP_OK) ? KErr::Ok : KErr::Fail;
}

KErr kv_set_blob(const char *ns, const char *key, const void *buf, size_t sz)
{
    nvs_handle_t h;
    if (open_ns(ns, &h) != ESP_OK) return KErr::Fail;
    esp_err_t e = nvs_set_blob(h, key, buf, sz);
    if (e == ESP_OK) e = nvs_commit(h);
    nvs_close(h);
    return (e == ESP_OK) ? KErr::Ok : KErr::Fail;
}

KErr kv_erase(const char *ns, const char *key)
{
    nvs_handle_t h;
    if (open_ns(ns, &h) != ESP_OK) return KErr::Fail;
    esp_err_t e = nvs_erase_key(h, key);
    if (e == ESP_OK) e = nvs_commit(h);
    nvs_close(h);
    if (e == ESP_ERR_NVS_NOT_FOUND) return KErr::NotFound;
    return (e == ESP_OK) ? KErr::Ok : KErr::Fail;
}

KErr kv_commit(const char *ns)
{
    nvs_handle_t h;
    if (open_ns(ns, &h) != ESP_OK) return KErr::Fail;
    esp_err_t e = nvs_commit(h);
    nvs_close(h);
    return (e == ESP_OK) ? KErr::Ok : KErr::Fail;
}

} // namespace plat
