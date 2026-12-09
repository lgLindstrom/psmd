#include "psmd_mode.h"

#include <esp_check.h>
#include <esp_log.h>
#include <esp_timer.h>

#include "psmd_led.h"
#include "psmd_output.h"

static const char *TAG = "psmd_mode";

#define STARTUP_BLINK_US (5 * 1000 * 1000)
#define OTA_FAILED_US    (10 * 1000 * 1000)

static psmd_mode_t s_mode = PSMD_MODE_LOCAL;
static psmd_mode_callbacks_t s_callbacks;
static bool s_initialized;
static bool s_startup = false;   /* Fast Blink for 5 s at Power-up. */
static bool s_ota_active;        /* Downloading or applying an OTA image. */
static bool s_ota_failed;        /* Failure pattern for 10 s. */
static esp_timer_handle_t s_startup_timer;
static esp_timer_handle_t s_ota_timer;

static const char *mode_name(psmd_mode_t mode)
{
    switch (mode) {
    case PSMD_MODE_PAIRING:
        return "PAIRING";
    case PSMD_MODE_OPERATIONAL:
        return "OPERATIONAL";
    case PSMD_MODE_LOCAL:
    default:
        return "LOCAL";
    }
}

/* OTA and the startup blink are not modes: they override the mode's pattern
 * (TBD-43 precedence). Only Operation Mode LED1 exists on the development
 * board (GAP-02), so the failure shows its half of Inverted Fast Blink. */
static void apply_pattern(void)
{
    if (s_ota_active || s_ota_failed) {
        psmd_led_set_pattern(PSMD_LED_PATTERN_FAST_BLINK);
        return;
    }
    if (s_startup) {
        psmd_led_set_pattern(PSMD_LED_PATTERN_FAST_BLINK);
        return;
    }
    switch (s_mode) {
    case PSMD_MODE_PAIRING:
        psmd_led_set_pattern(PSMD_LED_PATTERN_SLOW_BLINK);
        break;
    case PSMD_MODE_OPERATIONAL:
        psmd_led_set_pattern(PSMD_LED_PATTERN_ON);
        break;
    case PSMD_MODE_LOCAL:
    default:
        psmd_led_set_pattern(PSMD_LED_PATTERN_OFF);
        break;
    }
}

static void set_mode(psmd_mode_t mode)
{
    if (s_mode == mode) {
        return;
    }
    s_mode = mode;
    ESP_LOGI(TAG, "Operation Mode = %s", mode_name(mode));
    apply_pattern();
}

static void startup_done(void *arg)
{
    s_startup = false;
    apply_pattern();
}

static void ota_failed_done(void *arg)
{
    s_ota_failed = false;
    apply_pattern();
}

esp_err_t psmd_mode_init(bool commissioned, const psmd_mode_callbacks_t *callbacks)
{
    if (callbacks != NULL) {
        s_callbacks = *callbacks;
    }
    s_mode = commissioned ? PSMD_MODE_OPERATIONAL : PSMD_MODE_LOCAL;
    ESP_LOGI(TAG, "Operation Mode = %s at Power-up", mode_name(s_mode));

    const esp_timer_create_args_t timer_args = {
        .callback = startup_done,
        .name = "psmd_mode_startup",
    };
    ESP_RETURN_ON_ERROR(esp_timer_create(&timer_args, &s_startup_timer), TAG, "timer create failed");

    const esp_timer_create_args_t ota_timer_args = {
        .callback = ota_failed_done,
        .name = "psmd_mode_ota",
    };
    ESP_RETURN_ON_ERROR(esp_timer_create(&ota_timer_args, &s_ota_timer), TAG, "OTA timer create failed");

    s_startup = true;
    apply_pattern();
    s_initialized = true;
    return esp_timer_start_once(s_startup_timer, STARTUP_BLINK_US);
}

void psmd_mode_pairing(void)
{
    // A window opened before this module is initialized belongs to the boot
    // sequence that app_main closes again.
    if (!s_initialized) {
        return;
    }
    set_mode(PSMD_MODE_PAIRING);
}

psmd_mode_t psmd_mode_get(void)
{
    return s_mode;
}

void psmd_mode_button_event(psmd_button_event_t event)
{
    switch (event) {
    case PSMD_BUTTON_EVENT_SHORT_PRESS:
        if (s_mode == PSMD_MODE_PAIRING) {
            return; /* No effect in PAIRING. */
        }
        ESP_ERROR_CHECK_WITHOUT_ABORT(psmd_output_toggle());
        if (s_callbacks.on_output_changed != NULL) {
            s_callbacks.on_output_changed(psmd_output_get());
        }
        break;
    case PSMD_BUTTON_EVENT_LONG_PRESS:
        if (s_mode == PSMD_MODE_PAIRING) {
            // Leaving PAIRING with Long Press is a factory reset (TBD-C21).
            set_mode(PSMD_MODE_LOCAL);
            if (s_callbacks.on_commissioning_window != NULL) {
                s_callbacks.on_commissioning_window(false);
            }
            if (s_callbacks.on_factory_reset != NULL) {
                s_callbacks.on_factory_reset();
            }
        } else {
            set_mode(PSMD_MODE_PAIRING);
            if (s_callbacks.on_commissioning_window != NULL) {
                s_callbacks.on_commissioning_window(true);
            }
        }
        break;
    }
}

void psmd_mode_commissioned(void)
{
    set_mode(PSMD_MODE_OPERATIONAL);
}

void psmd_mode_window_closed(bool commissioned)
{
    if (s_mode == PSMD_MODE_PAIRING) {
        set_mode(commissioned ? PSMD_MODE_OPERATIONAL : PSMD_MODE_LOCAL);
    }
}

void psmd_mode_fabric_removed(void)
{
    set_mode(PSMD_MODE_LOCAL);
}

void psmd_mode_ota(bool active, bool failed)
{
    if (!s_initialized) {
        return;
    }
    s_ota_active = active;
    s_ota_failed = failed;
    (void)esp_timer_stop(s_ota_timer);
    if (failed) {
        (void)esp_timer_start_once(s_ota_timer, OTA_FAILED_US);
    }
    apply_pattern();
}
