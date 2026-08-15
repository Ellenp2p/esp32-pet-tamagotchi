#pragma once

#include <mutex>

// Desktop stand-in for esp_lvgl_port.h — only the lock/unlock pair is
// used by the shared UI code. Single-threaded LVGL access is guaranteed
// by the SDL main loop; the mutex is kept for safety with the pet task.
inline std::mutex &lvgl_lock_mutex()
{
    static std::mutex mtx;
    return mtx;
}

inline bool lvgl_port_lock(int timeout_ms)
{
    (void)timeout_ms;
    lvgl_lock_mutex().lock();
    return true;
}

inline void lvgl_port_unlock(void)
{
    lvgl_lock_mutex().unlock();
}
