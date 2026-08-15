#pragma once

#include <stdio.h>
#include <stdlib.h>

typedef int esp_err_t;

#define ESP_OK 0
#define ESP_FAIL 1
#define ESP_ERR_NOT_FOUND 0x105
#define ESP_ERR_INVALID_STATE 0x103
#define ESP_ERR_NO_MEM 0x101
#define ESP_ERR_INVALID_ARG 0x102
#define ESP_ERR_INVALID_SIZE 0x106
#define ESP_ERR_INVALID_RESPONSE 0x107
#define ESP_ERR_INVALID_VERSION 0x108
#define ESP_ERR_INVALID_CRC 0x109

static inline const char *esp_err_to_name(int e)
{
    return e == ESP_OK ? "OK" : "ERR";
}

#define ESP_ERROR_CHECK(x)                                                     \
    do {                                                                       \
        int _ec = (x);                                                         \
        if (_ec != ESP_OK) {                                                   \
            fprintf(stderr, "ESP_ERROR_CHECK failed: %s:%d (%d)\n",            \
                    __FILE__, __LINE__, _ec);                                  \
            abort();                                                           \
        }                                                                      \
    } while (0)
