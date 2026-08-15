// Desktop implementation of the platform abstraction layer.

#include "plat/plat.h"

#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <random>
#include <thread>

namespace plat {

namespace {

std::mt19937 &rng()
{
    static std::mt19937 g(std::random_device{}());
    return g;
}

std::filesystem::path kv_root()
{
    return std::filesystem::path("esp32_pet_data");
}

std::filesystem::path kv_path(const char *ns, const char *key)
{
    return kv_root() / ns / key;
}

// File layout: [uint32 LE length][payload bytes]. Length 0xFFFFFFFF =
// empty/missing marker (i32 only).
void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)((v >> 8) & 0xFF);
    p[2] = (uint8_t)((v >> 16) & 0xFF);
    p[3] = (uint8_t)((v >> 24) & 0xFF);
}

uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

} // namespace

// ---- logging -----------------------------------------------------------

static void log_at(const char *lv, const char *tag, const char *fmt, va_list ap)
{
    char buf[512];
    vsnprintf(buf, sizeof(buf), fmt, ap);
    printf("[%s] %s: %s\n", lv, tag, buf);
    fflush(stdout);
}

void log_i(const char *tag, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    log_at("I", tag, fmt, ap);
    va_end(ap);
}

void log_w(const char *tag, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    log_at("W", tag, fmt, ap);
    va_end(ap);
}

void log_e(const char *tag, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    log_at("E", tag, fmt, ap);
    va_end(ap);
}

// ---- random ------------------------------------------------------------

uint32_t random_u32(void)
{
    return rng()();
}

// ---- time --------------------------------------------------------------

uint64_t millis(void)
{
    static const auto start = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    return (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();
}

void sleep_ms(uint32_t ms)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// ---- tasks -------------------------------------------------------------

bool task_create(const char *name, uint32_t stack_bytes, task_fn_t fn, void *arg)
{
    (void)name;
    (void)stack_bytes;
    try {
        std::thread([fn, arg]() { fn(arg); }).detach();
        return true;
    } catch (...) {
        return false;
    }
}

// ---- key-value storage -------------------------------------------------

KErr kv_get_i32(const char *ns, const char *key, int32_t *out)
{
    std::error_code ec;
    std::ifstream f(kv_path(ns, key), std::ios::binary);
    if (!f) return KErr::NotFound;
    uint8_t hdr[4];
    f.read((char *)hdr, 4);
    if (f.gcount() != 4) return KErr::Fail;
    uint32_t len = get_u32(hdr);
    if (len != sizeof(int32_t)) return KErr::Fail;
    uint8_t payload[4];
    f.read((char *)payload, 4);
    if (f.gcount() != 4) return KErr::Fail;
    int32_t v;
    memcpy(&v, payload, 4);
    *out = v;
    return KErr::Ok;
}

KErr kv_set_i32(const char *ns, const char *key, int32_t v)
{
    uint8_t buf[8];
    put_u32(buf, sizeof(int32_t));
    memcpy(buf + 4, &v, sizeof(v));
    std::error_code ec;
    std::filesystem::create_directories(kv_root() / ns, ec);
    std::ofstream f(kv_path(ns, key), std::ios::binary | std::ios::trunc);
    if (!f) return KErr::Fail;
    f.write((const char *)buf, sizeof(buf));
    return f.good() ? KErr::Ok : KErr::Fail;
}

KErr kv_get_str(const char *ns, const char *key, char *buf, size_t *sz)
{
    std::ifstream f(kv_path(ns, key), std::ios::binary);
    if (!f) return KErr::NotFound;
    uint8_t hdr[4];
    f.read((char *)hdr, 4);
    if (f.gcount() != 4) return KErr::Fail;
    uint32_t len = get_u32(hdr);
    if (len > 4096) return KErr::Fail;
    std::string body((size_t)len, '\0');
    f.read(&body[0], len);
    if ((uint32_t)f.gcount() != len) return KErr::Fail;
    size_t need = len + 1;
    if (buf && *sz >= need) {
        memcpy(buf, body.data(), len);
        buf[len] = 0;
    }
    *sz = need;
    return KErr::Ok;
}

KErr kv_set_str(const char *ns, const char *key, const char *v)
{
    size_t len = strlen(v);
    if (len > 4096) return KErr::Fail;
    std::vector<uint8_t> buf;
    buf.resize(4 + len);
    put_u32(buf.data(), (uint32_t)len);
    memcpy(buf.data() + 4, v, len);
    std::error_code ec;
    std::filesystem::create_directories(kv_root() / ns, ec);
    std::ofstream f(kv_path(ns, key), std::ios::binary | std::ios::trunc);
    if (!f) return KErr::Fail;
    f.write((const char *)buf.data(), (std::streamsize)buf.size());
    return f.good() ? KErr::Ok : KErr::Fail;
}

KErr kv_get_blob(const char *ns, const char *key, void *buf, size_t *sz)
{
    std::ifstream f(kv_path(ns, key), std::ios::binary);
    if (!f) return KErr::NotFound;
    uint8_t hdr[4];
    f.read((char *)hdr, 4);
    if (f.gcount() != 4) return KErr::Fail;
    uint32_t len = get_u32(hdr);
    if (len > 1024 * 1024) return KErr::Fail;
    if (buf && *sz >= len) {
        f.read((char *)buf, len);
        if ((uint32_t)f.gcount() != len) return KErr::Fail;
    }
    *sz = len;
    return KErr::Ok;
}

KErr kv_set_blob(const char *ns, const char *key, const void *buf, size_t sz)
{
    if (sz > 1024 * 1024) return KErr::Fail;
    std::vector<uint8_t> hdr(4);
    put_u32(hdr.data(), (uint32_t)sz);
    std::error_code ec;
    std::filesystem::create_directories(kv_root() / ns, ec);
    std::ofstream f(kv_path(ns, key), std::ios::binary | std::ios::trunc);
    if (!f) return KErr::Fail;
    f.write((const char *)hdr.data(), 4);
    f.write((const char *)buf, (std::streamsize)sz);
    return f.good() ? KErr::Ok : KErr::Fail;
}

KErr kv_erase(const char *ns, const char *key)
{
    std::error_code ec;
    bool existed = std::filesystem::remove(kv_path(ns, key), ec);
    return existed ? KErr::Ok : KErr::NotFound;
}

KErr kv_commit(const char *ns)
{
    (void)ns;
    return KErr::Ok;
}

} // namespace plat
