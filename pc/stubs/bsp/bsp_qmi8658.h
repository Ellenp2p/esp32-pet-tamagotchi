#pragma once

#include "esp_err.h"

// Desktop stub of bsp::QMI8658 — read() never succeeds, so the shake /
// wake-motion paths are inert.
namespace bsp {

struct QMI8658_Data {
    float ax;
    float ay;
    float az;
};

class QMI8658 {
public:
    static QMI8658 &instance()
    {
        static QMI8658 s;
        return s;
    }

    esp_err_t read(QMI8658_Data *d) noexcept
    {
        (void)d;
        return ESP_FAIL;
    }

    bool detect_wake_motion(const QMI8658_Data &d) noexcept
    {
        (void)d;
        return false;
    }

    bool detect_shake(const QMI8658_Data &d) noexcept
    {
        (void)d;
        return false;
    }

private:
    QMI8658() = default;
};

} // namespace bsp
