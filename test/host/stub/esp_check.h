#pragma once

#include <esp_err.h>

/* The checks the modules use. The tag is referenced, like IDF's macros do, so
 * a module's TAG counts as used on the host too. */
#define ESP_RETURN_ON_FALSE(a, err, tag, fmt, ...) \
    do {                                           \
        (void)(tag);                               \
        if (!(a)) {                                \
            return (err);                          \
        }                                          \
    } while (0)

#define ESP_RETURN_ON_ERROR(x, tag, fmt, ...) \
    do {                                      \
        esp_err_t err_ = (x);                 \
        (void)(tag);                          \
        if (err_ != ESP_OK) {                 \
            return err_;                      \
        }                                     \
    } while (0)

#define ESP_ERROR_CHECK_WITHOUT_ABORT(x) \
    do {                                 \
        (void)(x);                       \
    } while (0)
