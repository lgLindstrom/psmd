#pragma once

#include <esp_err.h>

/* Only the two checks the button module uses; the tag and message are ignored
 * because the module only logs through ESP_LOG*. */
#define ESP_RETURN_ON_FALSE(a, err, tag, fmt, ...) \
    do {                                           \
        if (!(a)) {                                \
            return (err);                          \
        }                                          \
    } while (0)

#define ESP_RETURN_ON_ERROR(x, tag, fmt, ...) \
    do {                                      \
        esp_err_t err_ = (x);                 \
        if (err_ != ESP_OK) {                 \
            return err_;                      \
        }                                     \
    } while (0)
