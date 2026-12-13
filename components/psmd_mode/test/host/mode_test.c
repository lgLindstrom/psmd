/* Host test for the Operation Mode state machine: the transitions, the
 * pattern each mode asks the LED for, the startup blink and OTA overrides, the
 * button policy (Short Press in PAIRING has no effect) and the callbacks to
 * the Matter side. Covers REQ-F-001, REQ-F-002 and the policy half of
 * REQ-F-005; the LED timing is in psmd_led's test and Output State's pin in
 * psmd_output's. */

#include <setjmp.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <esp_timer.h>
#include <unity.h>

#include "psmd_button.h"
#include "psmd_led.h"
#include "psmd_mode.h"
#include "psmd_output.h"

/* ---- the fake world: timers, LED, Output State and callbacks ---- */

struct esp_timer {
    esp_timer_cb_t cb;
    const char *name;
    bool armed;
    uint64_t us;
};

#define TIMERS 64
static struct esp_timer s_timers[TIMERS];
static int s_timer_count;

static psmd_led_pattern_t s_pattern;
static int s_pattern_calls;
static bool s_output;
static int s_toggles;
static int s_output_calls;
static bool s_output_last;
static int s_window_calls;
static bool s_window_last;
static int s_factory_calls;
static char s_log[32][64];
static int s_logs;

static void on_output_changed(bool on)
{
    s_output_calls++;
    s_output_last = on;
}

static void on_commissioning_window(bool open)
{
    s_window_calls++;
    s_window_last = open;
}

static void on_factory_reset(void)
{
    s_factory_calls++;
}

static const psmd_mode_callbacks_t s_callbacks = {
    .on_output_changed = on_output_changed,
    .on_commissioning_window = on_commissioning_window,
    .on_factory_reset = on_factory_reset,
};

esp_err_t esp_timer_create(const esp_timer_create_args_t *args, esp_timer_handle_t *out)
{
    if (s_timer_count >= TIMERS) {
        return ESP_ERR_NO_MEM;
    }
    struct esp_timer *timer = &s_timers[s_timer_count++];

    timer->cb = args->callback;
    timer->name = args->name;
    timer->armed = false;
    timer->us = 0;
    *out = timer;
    return ESP_OK;
}

esp_err_t esp_timer_start_once(esp_timer_handle_t timer, uint64_t us)
{
    timer->armed = true;
    timer->us = us;
    return ESP_OK;
}

esp_err_t esp_timer_stop(esp_timer_handle_t timer)
{
    timer->armed = false;
    return ESP_OK;
}

esp_err_t psmd_led_set_pattern(psmd_led_pattern_t pattern)
{
    s_pattern = pattern;
    s_pattern_calls++;
    return ESP_OK;
}

esp_err_t psmd_output_toggle(void)
{
    s_output = !s_output;
    s_toggles++;
    return ESP_OK;
}

bool psmd_output_get(void)
{
    return s_output;
}

void test_log_line(const char *tag, const char *fmt, ...)
{
    (void)tag;
    if (s_logs < (int)(sizeof s_log / sizeof s_log[0])) {
        va_list ap;

        va_start(ap, fmt);
        vsnprintf(s_log[s_logs], sizeof s_log[0], fmt, ap);
        va_end(ap);
    }
    s_logs++;
}

/* ---- driving it ---- */

static struct esp_timer *timer_named(const char *name)
{
    for (int i = 0; i < s_timer_count; i++) {
        if (s_timers[i].name != NULL && strcmp(s_timers[i].name, name) == 0) {
            return &s_timers[i];
        }
    }
    return NULL;
}

static void fire(const char *name)
{
    struct esp_timer *timer = NULL;

    for (int i = 0; i < s_timer_count; i++) {
        if (s_timers[i].name != NULL && strcmp(s_timers[i].name, name) == 0 && s_timers[i].armed) {
            timer = &s_timers[i];
            break;
        }
    }
    TEST_ASSERT_NOT_NULL(timer);
    TEST_ASSERT_TRUE(timer->armed);
    timer->armed = false;
    timer->cb(NULL);
}

static int log_count(const char *line)
{
    int count = 0;

    for (int i = 0; i < s_logs && i < (int)(sizeof s_log / sizeof s_log[0]); i++) {
        if (strcmp(s_log[i], line) == 0) {
            count++;
        }
    }
    return count;
}

static void reset_world(void)
{
    /* The mode keeps its state between calls; every case starts with an init. */
    s_timer_count = 0;
    s_pattern = (psmd_led_pattern_t)-1;
    s_pattern_calls = 0;
    s_output = false;
    s_toggles = 0;
    s_output_calls = 0;
    s_output_last = false;
    s_window_calls = 0;
    s_window_last = false;
    s_factory_calls = 0;
    s_logs = 0;
}

static void init(bool commissioned)
{
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_mode_init(commissioned, &s_callbacks));
}

/* Init, then end the 5 s startup Fast Blink so the mode's pattern is showing. */
static void init_steady(bool commissioned)
{
    reset_world();
    init(commissioned);
    fire("psmd_mode_startup");
}

/* ---- the cases ---- */

static void test_pairing_before_init_ignored(void)
{
    reset_world();

    psmd_mode_pairing();
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LOCAL, psmd_mode_get());
    TEST_ASSERT_EQUAL_INT(0, s_pattern_calls);
    TEST_ASSERT_EQUAL_INT(0, s_logs);
}

static void test_ota_before_init_ignored(void)
{
    reset_world();

    psmd_mode_ota(true, false);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LOCAL, psmd_mode_get());
    TEST_ASSERT_EQUAL_INT(0, s_pattern_calls);
}

static void test_init_without_callbacks(void)
{
    /* Before any init that copies callbacks, so psmd_mode's table is still
     * all-NULL and this checks that a NULL member is skipped. */
    reset_world();
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_mode_init(true, NULL));
    fire("psmd_mode_startup");

    psmd_mode_button_event(PSMD_BUTTON_EVENT_SHORT_PRESS);   /* no NULL callback call */
    TEST_ASSERT_TRUE(s_output);
    TEST_ASSERT_EQUAL_INT(1, s_toggles);
}

static void test_init_local_runs_startup_blink(void)
{
    reset_world();
    init(false);

    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LOCAL, psmd_mode_get());
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_FAST_BLINK, s_pattern);
    TEST_ASSERT_EQUAL_INT(1, log_count("Operation Mode = LOCAL at Power-up"));

    struct esp_timer *startup = timer_named("psmd_mode_startup");

    TEST_ASSERT_NOT_NULL(startup);
    TEST_ASSERT_TRUE(startup->armed);
    TEST_ASSERT_EQUAL_UINT64(5 * 1000 * 1000, startup->us);

    fire("psmd_mode_startup");
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_OFF, s_pattern);
}

static void test_init_operational_runs_startup_blink(void)
{
    reset_world();
    init(true);

    TEST_ASSERT_EQUAL_INT(PSMD_MODE_OPERATIONAL, psmd_mode_get());
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_FAST_BLINK, s_pattern);
    TEST_ASSERT_EQUAL_INT(1, log_count("Operation Mode = OPERATIONAL at Power-up"));

    fire("psmd_mode_startup");
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_ON, s_pattern);
}

static void test_short_press_in_local(void)
{
    init_steady(false);

    psmd_mode_button_event(PSMD_BUTTON_EVENT_SHORT_PRESS);
    TEST_ASSERT_TRUE(s_output);
    TEST_ASSERT_EQUAL_INT(1, s_toggles);
    TEST_ASSERT_EQUAL_INT(1, s_output_calls);
    TEST_ASSERT_TRUE(s_output_last);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LOCAL, psmd_mode_get());
}

static void test_short_press_in_operational(void)
{
    init_steady(true);

    psmd_mode_button_event(PSMD_BUTTON_EVENT_SHORT_PRESS);
    TEST_ASSERT_TRUE(s_output);
    TEST_ASSERT_EQUAL_INT(1, s_output_calls);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_OPERATIONAL, psmd_mode_get());
}

static void test_short_press_in_pairing_ignored(void)
{
    init_steady(false);
    psmd_mode_button_event(PSMD_BUTTON_EVENT_LONG_PRESS);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_PAIRING, psmd_mode_get());

    psmd_mode_button_event(PSMD_BUTTON_EVENT_SHORT_PRESS);
    TEST_ASSERT_FALSE(s_output);
    TEST_ASSERT_EQUAL_INT(0, s_toggles);
    TEST_ASSERT_EQUAL_INT(0, s_output_calls);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_PAIRING, psmd_mode_get());
}

static void test_long_press_local_enters_pairing(void)
{
    init_steady(false);

    psmd_mode_button_event(PSMD_BUTTON_EVENT_LONG_PRESS);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_PAIRING, psmd_mode_get());
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_SLOW_BLINK, s_pattern);
    TEST_ASSERT_EQUAL_INT(1, s_window_calls);
    TEST_ASSERT_TRUE(s_window_last);
    TEST_ASSERT_EQUAL_INT(0, s_factory_calls);
    TEST_ASSERT_EQUAL_INT(1, log_count("Operation Mode = PAIRING"));
}

static void test_long_press_operational_enters_pairing(void)
{
    init_steady(true);

    psmd_mode_button_event(PSMD_BUTTON_EVENT_LONG_PRESS);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_PAIRING, psmd_mode_get());
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_SLOW_BLINK, s_pattern);
    TEST_ASSERT_EQUAL_INT(1, s_window_calls);
    TEST_ASSERT_TRUE(s_window_last);
    TEST_ASSERT_EQUAL_INT(0, s_factory_calls);
}

static void test_long_press_pairing_factory_resets(void)
{
    init_steady(false);
    psmd_mode_button_event(PSMD_BUTTON_EVENT_LONG_PRESS);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_PAIRING, psmd_mode_get());

    psmd_mode_button_event(PSMD_BUTTON_EVENT_LONG_PRESS);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LOCAL, psmd_mode_get());
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_OFF, s_pattern);
    TEST_ASSERT_EQUAL_INT(2, s_window_calls);
    TEST_ASSERT_FALSE(s_window_last);
    TEST_ASSERT_EQUAL_INT(1, s_factory_calls);
}

static void test_commissioned_goes_operational(void)
{
    init_steady(false);

    psmd_mode_commissioned();
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_OPERATIONAL, psmd_mode_get());
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_ON, s_pattern);
    TEST_ASSERT_EQUAL_INT(1, log_count("Operation Mode = OPERATIONAL"));
}

static void test_window_closed_commissioned_goes_operational(void)
{
    init_steady(false);
    psmd_mode_button_event(PSMD_BUTTON_EVENT_LONG_PRESS);

    psmd_mode_window_closed(true);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_OPERATIONAL, psmd_mode_get());
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_ON, s_pattern);
}

static void test_window_closed_not_commissioned_goes_local(void)
{
    init_steady(false);
    psmd_mode_button_event(PSMD_BUTTON_EVENT_LONG_PRESS);

    psmd_mode_window_closed(false);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LOCAL, psmd_mode_get());
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_OFF, s_pattern);
}

static void test_window_closed_outside_pairing_ignored(void)
{
    init_steady(true);

    psmd_mode_window_closed(false);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_OPERATIONAL, psmd_mode_get());
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_ON, s_pattern);
}

static void test_fabric_removed_goes_local(void)
{
    init_steady(true);

    psmd_mode_fabric_removed();
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LOCAL, psmd_mode_get());
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_OFF, s_pattern);
}

static void test_pairing_twice_logs_once(void)
{
    init_steady(false);
    s_logs = 0;
    s_pattern_calls = 0;

    psmd_mode_pairing();
    psmd_mode_pairing();
    TEST_ASSERT_EQUAL_INT(1, log_count("Operation Mode = PAIRING"));
    TEST_ASSERT_EQUAL_INT(1, s_pattern_calls);
}

static void test_ota_active_overrides_mode(void)
{
    init_steady(true);
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_ON, s_pattern);

    psmd_mode_ota(true, false);
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_FAST_BLINK, s_pattern);

    psmd_mode_ota(false, false);
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_ON, s_pattern);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_OPERATIONAL, psmd_mode_get());
}

static void test_ota_failed_shows_fast_blink_then_mode(void)
{
    init_steady(true);

    psmd_mode_ota(false, true);
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_FAST_BLINK, s_pattern);
    struct esp_timer *failure = timer_named("psmd_mode_ota");

    TEST_ASSERT_NOT_NULL(failure);
    TEST_ASSERT_TRUE(failure->armed);
    TEST_ASSERT_EQUAL_UINT64(10 * 1000 * 1000, failure->us);

    fire("psmd_mode_ota");
    TEST_ASSERT_EQUAL_INT(PSMD_LED_PATTERN_ON, s_pattern);
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_OPERATIONAL, psmd_mode_get());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_pairing_before_init_ignored);
    RUN_TEST(test_ota_before_init_ignored);
    RUN_TEST(test_init_without_callbacks);
    RUN_TEST(test_init_local_runs_startup_blink);
    RUN_TEST(test_init_operational_runs_startup_blink);
    RUN_TEST(test_short_press_in_local);
    RUN_TEST(test_short_press_in_operational);
    RUN_TEST(test_short_press_in_pairing_ignored);
    RUN_TEST(test_long_press_local_enters_pairing);
    RUN_TEST(test_long_press_operational_enters_pairing);
    RUN_TEST(test_long_press_pairing_factory_resets);
    RUN_TEST(test_commissioned_goes_operational);
    RUN_TEST(test_window_closed_commissioned_goes_operational);
    RUN_TEST(test_window_closed_not_commissioned_goes_local);
    RUN_TEST(test_window_closed_outside_pairing_ignored);
    RUN_TEST(test_fabric_removed_goes_local);
    RUN_TEST(test_pairing_twice_logs_once);
    RUN_TEST(test_ota_active_overrides_mode);
    RUN_TEST(test_ota_failed_shows_fast_blink_then_mode);
    return UNITY_END();
}
