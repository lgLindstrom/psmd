/* Host test for the button task. The IDF calls it makes are replaced by a fake
 * clock, a pin level that varies over time and a captured task function, so the
 * poll, debounce and Press Threshold logic runs unchanged on the host. Covers
 * LC-04, LC-07 and LC-08, including the contact bounce a hand cannot make. */

#include <setjmp.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include <driver/gpio.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <unity.h>

#include "psmd_board.h"
#include "psmd_button.h"

/* ---- the fake world ---- */

typedef struct {
    int64_t at_us;   /* the pin takes this level from this time on */
    bool pressed;
} edge_t;

static const edge_t *s_edges;
static int s_edge_count;
static int64_t s_now_us;
static int64_t s_stop_us;
static jmp_buf s_stop;
static bool s_armed;

static TaskFunction_t s_task;
static char s_task_name[24];
static uint32_t s_task_stack;
static UBaseType_t s_task_prio;
static void *s_task_arg;

static int s_events;
static psmd_button_event_t s_event[32];
static int64_t s_event_at[32];
static int s_short;
static int s_long;
static char s_log[32][64];
static int s_logs;

static int s_gpio_reset;
static int s_gpio_dir;
static int s_gpio_pull;
static gpio_mode_t s_dir_mode;
static gpio_pull_mode_t s_pull_mode;

static bool level_at(int64_t now)
{
    bool pressed = false;

    for (int i = 0; i < s_edge_count; i++) {
        if (now >= s_edges[i].at_us) {
            pressed = s_edges[i].pressed;
        }
    }
    return pressed;
}

/* ---- the IDF surface psmd_button.c uses ---- */

int gpio_get_level(gpio_num_t pin)
{
    TEST_ASSERT_EQUAL_INT(PSMD_BUTTON_GPIO, pin);
    return level_at(s_now_us) ? PSMD_BUTTON_PRESSED_LEVEL : !PSMD_BUTTON_PRESSED_LEVEL;
}

esp_err_t gpio_reset_pin(gpio_num_t pin)
{
    TEST_ASSERT_EQUAL_INT(PSMD_BUTTON_GPIO, pin);
    s_gpio_reset++;
    return ESP_OK;
}

esp_err_t gpio_set_direction(gpio_num_t pin, gpio_mode_t mode)
{
    TEST_ASSERT_EQUAL_INT(PSMD_BUTTON_GPIO, pin);
    s_gpio_dir++;
    s_dir_mode = mode;
    return ESP_OK;
}

esp_err_t gpio_set_pull_mode(gpio_num_t pin, gpio_pull_mode_t mode)
{
    TEST_ASSERT_EQUAL_INT(PSMD_BUTTON_GPIO, pin);
    s_gpio_pull++;
    s_pull_mode = mode;
    return ESP_OK;
}

int64_t esp_timer_get_time(void)
{
    return s_now_us;
}

void vTaskDelay(TickType_t ticks)
{
    s_now_us += (int64_t)ticks * 1000;   /* 1 tick = 1 ms */
    if (s_armed && s_now_us > s_stop_us) {
        longjmp(s_stop, 1);              /* a run is a bounded slice of the loop */
    }
}

BaseType_t xTaskCreate(TaskFunction_t fn, const char *name, uint32_t stack,
                       void *arg, UBaseType_t prio, TaskHandle_t *out)
{
    s_task = fn;
    snprintf(s_task_name, sizeof s_task_name, "%s", name);
    s_task_stack = stack;
    s_task_prio = prio;
    s_task_arg = arg;
    (void)out;
    return pdPASS;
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

static void on_event(psmd_button_event_t event)
{
    if (s_events < (int)(sizeof s_event / sizeof s_event[0])) {
        s_event[s_events] = event;
        s_event_at[s_events] = s_now_us;
    }
    s_events++;
    if (event == PSMD_BUTTON_EVENT_SHORT_PRESS) {
        s_short++;
    } else {
        s_long++;
    }
}

/* ---- driving it ---- */

static void start(const edge_t *edges, int count)
{
    s_edges = edges;
    s_edge_count = count;
    s_now_us = 0;
    s_events = 0;
    s_short = 0;
    s_long = 0;
    s_logs = 0;
    s_task = NULL;
    s_task_arg = NULL;
    s_task_name[0] = '\0';
    s_task_stack = 0;
    s_task_prio = 0;
    s_gpio_reset = s_gpio_dir = s_gpio_pull = 0;
    s_dir_mode = 0;
    s_pull_mode = 0;
    s_armed = false;

    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_button_init(on_event));
    TEST_ASSERT_NOT_NULL(s_task);
}

static void run_until(int64_t end_us)
{
    s_stop_us = end_us;
    s_armed = true;
    if (setjmp(s_stop) == 0) {
        s_task(s_task_arg);
    }
    s_armed = false;
    TEST_ASSERT_GREATER_THAN_INT64(end_us, s_now_us);
}

/* ---- the cases ---- */

static void test_init_rejects_null(void)
{
    s_task = NULL;
    s_gpio_reset = s_gpio_dir = s_gpio_pull = 0;

    TEST_ASSERT_EQUAL_INT(ESP_ERR_INVALID_ARG, psmd_button_init(NULL));
    TEST_ASSERT_NULL(s_task);
    TEST_ASSERT_EQUAL_INT(0, s_gpio_reset);
    TEST_ASSERT_EQUAL_INT(0, s_gpio_dir);
    TEST_ASSERT_EQUAL_INT(0, s_gpio_pull);
}

static void test_init_configures_pin_and_task(void)
{
    start(NULL, 0);

    TEST_ASSERT_EQUAL_INT(1, s_gpio_reset);
    TEST_ASSERT_EQUAL_INT(1, s_gpio_dir);
    TEST_ASSERT_EQUAL_INT(GPIO_MODE_INPUT, s_dir_mode);
    TEST_ASSERT_EQUAL_INT(1, s_gpio_pull);
    TEST_ASSERT_EQUAL_INT(GPIO_PULLUP_ONLY, s_pull_mode);
    TEST_ASSERT_EQUAL_STRING("psmd_button", s_task_name);
    TEST_ASSERT_EQUAL_INT(2048, s_task_stack);
    TEST_ASSERT_EQUAL_INT(5, s_task_prio);
    TEST_ASSERT_NULL(s_task_arg);
}

static void test_no_press_no_event(void)
{
    start(NULL, 0);
    run_until(1000000);

    TEST_ASSERT_EQUAL_INT(0, s_events);
    TEST_ASSERT_EQUAL_INT(0, s_logs);
}

static void test_short_press(void)
{
    static const edge_t e[] = {{100000, true}, {500000, false}};
    start(e, 2);
    run_until(1000000);

    TEST_ASSERT_EQUAL_INT(1, s_short);
    TEST_ASSERT_EQUAL_INT(0, s_long);
    TEST_ASSERT_EQUAL_INT(PSMD_BUTTON_EVENT_SHORT_PRESS, s_event[0]);
    TEST_ASSERT_EQUAL_INT64(530000, s_event_at[0]);   /* release plus 30 ms */
    TEST_ASSERT_EQUAL_INT(1, s_logs);
    TEST_ASSERT_EQUAL_STRING("Short Press", s_log[0]);
}

static void test_hold_below_threshold(void)
{
    static const edge_t e[] = {{100000, true}, {2999999, false}};
    start(e, 2);
    run_until(3200000);

    TEST_ASSERT_EQUAL_INT(1, s_short);                /* 2.9 s is a Short Press */
    TEST_ASSERT_EQUAL_INT(0, s_long);
}

static void test_hold_exactly_three_seconds(void)
{
    /* The release is accepted in the same poll the threshold would be reached,
     * so exactly 3 s is still a Short Press. */
    static const edge_t e[] = {{0, true}, {3000000, false}};
    start(e, 2);
    run_until(3200000);

    TEST_ASSERT_EQUAL_INT(1, s_short);
    TEST_ASSERT_EQUAL_INT(0, s_long);
}

static void test_hold_just_over_threshold(void)
{
    static const edge_t e[] = {{0, true}, {3000005, false}};
    start(e, 2);
    run_until(3200000);

    TEST_ASSERT_EQUAL_INT(1, s_long);
    TEST_ASSERT_EQUAL_INT(0, s_short);
    TEST_ASSERT_EQUAL_INT64(3030000, s_event_at[0]);  /* pressed at 30 ms, plus 3 s */
}

static void test_long_press_while_still_held(void)
{
    static const edge_t e[] = {{100000, true}, {4130000, false}};
    start(e, 2);
    run_until(4200000);

    TEST_ASSERT_EQUAL_INT(1, s_long);
    TEST_ASSERT_EQUAL_INT64(3130000, s_event_at[0]);
    TEST_ASSERT_EQUAL_INT(0, s_short);                /* the release is silent */
    TEST_ASSERT_EQUAL_INT(1, s_logs);
    TEST_ASSERT_EQUAL_STRING("Long Press", s_log[0]);
}

static void test_long_press_ten_seconds_sends_once(void)
{
    static const edge_t e[] = {{0, true}, {10000000, false}};
    start(e, 2);
    run_until(10100000);

    TEST_ASSERT_EQUAL_INT(1, s_long);
    TEST_ASSERT_EQUAL_INT(0, s_short);
    TEST_ASSERT_EQUAL_INT(1, s_events);
}

static void test_press_after_long_press(void)
{
    static const edge_t e[] = {
        {0, true}, {4000000, false}, {5000000, true}, {5200000, false},
    };
    start(e, 4);
    run_until(5400000);

    TEST_ASSERT_EQUAL_INT(1, s_long);
    TEST_ASSERT_EQUAL_INT(1, s_short);
    TEST_ASSERT_EQUAL_INT(2, s_events);
    TEST_ASSERT_EQUAL_INT(PSMD_BUTTON_EVENT_LONG_PRESS, s_event[0]);
    TEST_ASSERT_EQUAL_INT(PSMD_BUTTON_EVENT_SHORT_PRESS, s_event[1]);
}

static void test_repeated_taps(void)
{
    static const edge_t e[] = {
        {100000, true},  {200000, false}, {300000, true},   {400000, false},
        {500000, true},  {600000, false}, {700000, true},   {800000, false},
        {900000, true},  {1000000, false},
    };
    start(e, 10);
    run_until(1100000);

    TEST_ASSERT_EQUAL_INT(5, s_short);
    TEST_ASSERT_EQUAL_INT(0, s_long);
    TEST_ASSERT_EQUAL_INT(5, s_logs);
}

static void test_debounce_rejects_short_spike(void)
{
    static const edge_t e[] = {{0, true}, {29000, false}};
    start(e, 2);
    run_until(200000);

    TEST_ASSERT_EQUAL_INT(0, s_events);               /* never stable for 30 ms */
}

static void test_debounce_accepts_long_enough_spike(void)
{
    static const edge_t e[] = {{0, true}, {31000, false}};
    start(e, 2);
    run_until(200000);

    TEST_ASSERT_EQUAL_INT(1, s_short);
    TEST_ASSERT_EQUAL_INT(0, s_long);
}

static void test_debounce_rejects_bouncing_level(void)
{
    /* Contact bounce: the level flips every 20 ms for 300 ms. */
    static const edge_t e[] = {
        {0, true},      {20000, false},  {40000, true},   {60000, false},
        {80000, true},  {100000, false}, {120000, true},  {140000, false},
        {160000, true}, {180000, false}, {200000, true},  {220000, false},
        {240000, true}, {260000, false}, {280000, true},  {300000, false},
    };
    start(e, 16);
    run_until(400000);

    TEST_ASSERT_EQUAL_INT(0, s_events);
}

static void test_second_press_after_release(void)
{
    static const edge_t e[] = {
        {0, true}, {3300000, false}, {3500000, true}, {3600000, false},
    };
    start(e, 4);
    run_until(3700000);

    TEST_ASSERT_EQUAL_INT(1, s_long);                 /* 3.3 s */
    TEST_ASSERT_EQUAL_INT(1, s_short);                /* 100 ms */
    TEST_ASSERT_EQUAL_INT(2, s_logs);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init_rejects_null);
    RUN_TEST(test_init_configures_pin_and_task);
    RUN_TEST(test_no_press_no_event);
    RUN_TEST(test_short_press);
    RUN_TEST(test_hold_below_threshold);
    RUN_TEST(test_hold_exactly_three_seconds);
    RUN_TEST(test_hold_just_over_threshold);
    RUN_TEST(test_long_press_while_still_held);
    RUN_TEST(test_long_press_ten_seconds_sends_once);
    RUN_TEST(test_press_after_long_press);
    RUN_TEST(test_repeated_taps);
    RUN_TEST(test_debounce_rejects_short_spike);
    RUN_TEST(test_debounce_accepts_long_enough_spike);
    RUN_TEST(test_debounce_rejects_bouncing_level);
    RUN_TEST(test_second_press_after_release);
    return UNITY_END();
}
