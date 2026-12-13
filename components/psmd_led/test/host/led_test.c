/* Host test for Operation Mode LED1: the pattern-to-level function, its
 * absolute-time phase, and that a pattern change does not restart a blink.
 * Covers the timing half of REQ-F-005; psmd_mode's test covers which pattern
 * each mode asks for. */

#include <setjmp.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include <driver/gpio.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <unity.h>

#include "psmd_board.h"
#include "psmd_led.h"

static int64_t s_now_us;
static int64_t s_stop_us;
static jmp_buf s_stop;
static bool s_armed;

static TaskFunction_t s_task;
static char s_task_name[24];
static uint32_t s_task_stack;
static UBaseType_t s_task_prio;
static void *s_task_arg;

static int s_level = -1;
static int s_level_calls;
static int s_reset_calls;
static int s_dir_calls;
static gpio_mode_t s_dir_mode;

esp_err_t gpio_reset_pin(gpio_num_t pin)
{
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LED_GPIO, pin);
    s_reset_calls++;
    return ESP_OK;
}

esp_err_t gpio_set_direction(gpio_num_t pin, gpio_mode_t mode)
{
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LED_GPIO, pin);
    s_dir_calls++;
    s_dir_mode = mode;
    return ESP_OK;
}

esp_err_t gpio_set_level(gpio_num_t pin, int level)
{
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LED_GPIO, pin);
    s_level_calls++;
    s_level = level;
    return ESP_OK;
}

int64_t esp_timer_get_time(void)
{
    return s_now_us;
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

void vTaskDelay(TickType_t ticks)
{
    s_now_us += (int64_t)ticks * 1000;   /* 1 tick = 1 ms */
    if (s_armed && s_now_us > s_stop_us) {
        longjmp(s_stop, 1);              /* a draw is one iteration of the loop */
    }
}

/* One task iteration at an absolute time: the level the task would drive. */
static int level_at(int64_t now_us)
{
    s_now_us = now_us;
    s_stop_us = now_us + 1;
    s_armed = true;
    s_level = -1;
    s_level_calls = 0;
    if (setjmp(s_stop) == 0) {
        s_task(s_task_arg);
    }
    s_armed = false;
    TEST_ASSERT_EQUAL_INT(1, s_level_calls);
    return s_level;
}

static void test_init_configures_pin_and_task(void)
{
    s_task = NULL;
    s_task_arg = NULL;
    s_task_name[0] = '\0';
    s_task_stack = 0;
    s_task_prio = 0;
    s_reset_calls = s_dir_calls = s_level_calls = 0;
    s_dir_mode = 0;

    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_led_init());
    TEST_ASSERT_EQUAL_INT(1, s_reset_calls);
    TEST_ASSERT_EQUAL_INT(1, s_dir_calls);
    TEST_ASSERT_EQUAL_INT(GPIO_MODE_OUTPUT, s_dir_mode);
    TEST_ASSERT_EQUAL_INT(1, s_level_calls);
    TEST_ASSERT_EQUAL_INT(!PSMD_MODE_LED_ON_LEVEL, s_level);  /* starts off */
    TEST_ASSERT_NOT_NULL(s_task);
    TEST_ASSERT_EQUAL_STRING("psmd_led", s_task_name);
    TEST_ASSERT_EQUAL_INT(2048, s_task_stack);
    TEST_ASSERT_EQUAL_INT(5, s_task_prio);
    TEST_ASSERT_NULL(s_task_arg);
}

static void test_off_is_low(void)
{
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_led_set_pattern(PSMD_LED_PATTERN_OFF));
    TEST_ASSERT_EQUAL_INT(!PSMD_MODE_LED_ON_LEVEL, level_at(0));
    TEST_ASSERT_EQUAL_INT(!PSMD_MODE_LED_ON_LEVEL, level_at(123456));
}

static void test_on_is_high(void)
{
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_led_set_pattern(PSMD_LED_PATTERN_ON));
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LED_ON_LEVEL, level_at(0));
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LED_ON_LEVEL, level_at(5000000));
}

static void test_fast_blink_boundaries(void)
{
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_led_set_pattern(PSMD_LED_PATTERN_FAST_BLINK));

    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LED_ON_LEVEL, level_at(0));
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LED_ON_LEVEL, level_at(249999));
    TEST_ASSERT_EQUAL_INT(!PSMD_MODE_LED_ON_LEVEL, level_at(250000));
    TEST_ASSERT_EQUAL_INT(!PSMD_MODE_LED_ON_LEVEL, level_at(499999));
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LED_ON_LEVEL, level_at(500000));
}

static void test_slow_blink_boundaries(void)
{
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_led_set_pattern(PSMD_LED_PATTERN_SLOW_BLINK));

    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LED_ON_LEVEL, level_at(0));
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LED_ON_LEVEL, level_at(999999));
    TEST_ASSERT_EQUAL_INT(!PSMD_MODE_LED_ON_LEVEL, level_at(1000000));
    TEST_ASSERT_EQUAL_INT(!PSMD_MODE_LED_ON_LEVEL, level_at(1999999));
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LED_ON_LEVEL, level_at(2000000));
}

static void test_pattern_change_keeps_absolute_phase(void)
{
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_led_set_pattern(PSMD_LED_PATTERN_FAST_BLINK));
    TEST_ASSERT_EQUAL_INT(PSMD_MODE_LED_ON_LEVEL, level_at(1240000));

    /* 1.25 s is an odd 250 ms phase, so Fast Blink is low. A change that
     * restarted the phase would read high. */
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_led_set_pattern(PSMD_LED_PATTERN_SLOW_BLINK));
    TEST_ASSERT_EQUAL_INT(!PSMD_MODE_LED_ON_LEVEL, level_at(1240000));
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_led_set_pattern(PSMD_LED_PATTERN_FAST_BLINK));
    TEST_ASSERT_EQUAL_INT(!PSMD_MODE_LED_ON_LEVEL, level_at(1250000));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init_configures_pin_and_task);
    RUN_TEST(test_off_is_low);
    RUN_TEST(test_on_is_high);
    RUN_TEST(test_fast_blink_boundaries);
    RUN_TEST(test_slow_blink_boundaries);
    RUN_TEST(test_pattern_change_keeps_absolute_phase);
    return UNITY_END();
}
