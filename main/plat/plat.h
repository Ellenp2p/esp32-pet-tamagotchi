#pragma once

#include <stddef.h>
#include <stdint.h>

// Platform abstraction layer — the ONLY bridge between shared business
// logic (main/app/*) and the underlying OS/hardware.
//
// Two implementations ship:
//   - main/plat_esp32.cpp  → ESP-IDF (FreeRTOS, NVS, esp_log, esp_random)
//   - pc/plat_pc.cpp       → native desktop (C++11 std, file-backed KV)
//
// Shared code must NOT include any ESP-IDF / FreeRTOS header directly;
// everything goes through this header.

namespace plat {

#if defined(__GNUC__) || defined(__clang__)
#define PLAT_PRINTF(a, b) __attribute__((format(printf, a, b)))
#else
#define PLAT_PRINTF(a, b)
#endif

// ---- logging -----------------------------------------------------------
void log_i(const char *tag, const char *fmt, ...) PLAT_PRINTF(2, 3);
void log_w(const char *tag, const char *fmt, ...) PLAT_PRINTF(2, 3);
void log_e(const char *tag, const char *fmt, ...) PLAT_PRINTF(2, 3);

// ---- random ------------------------------------------------------------
uint32_t random_u32(void);

// ---- time --------------------------------------------------------------
// Milliseconds since boot (monotonic).
uint64_t millis(void);
void sleep_ms(uint32_t ms);

// ---- tasks -------------------------------------------------------------
using task_fn_t = void (*)(void *);
// Spawns a background task/thread that runs fn(arg). Returns false on
// failure. Stack is advisory on desktop.
bool task_create(const char *name, uint32_t stack_bytes, task_fn_t fn, void *arg);

// ---- key-value storage (NVS-like) --------------------------------------
// Namespace-qualified persistent KV store. Semantics mirror NVS:
// values are stored per (namespace, key); blobs keep their byte length.
enum class KErr : int {
    Ok = 0,
    NotFound = 1,
    Fail = 2,
};

KErr kv_get_i32(const char *ns, const char *key, int32_t *out);
KErr kv_set_i32(const char *ns, const char *key, int32_t v);
KErr kv_get_str(const char *ns, const char *key, char *buf, size_t *sz);
KErr kv_set_str(const char *ns, const char *key, const char *v);
KErr kv_get_blob(const char *ns, const char *key, void *buf, size_t *sz);
KErr kv_set_blob(const char *ns, const char *key, const void *buf, size_t sz);
KErr kv_erase(const char *ns, const char *key);
KErr kv_commit(const char *ns);

} // namespace plat
