/* Host test for the Output State driver: init, set, get and toggle, and that
 * every change reaches the pin with the board's active level. Covers
 * REQ-F-003 and the driver half of REQ-F-001. */

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>

#include <driver/gpio.h>
#include <unity.h>

#include "psmd_board.h"
#include "psmd_output.h"

static int s_level = -1;
static int s_level_calls;
static int s_reset_calls;
static int s_dir_calls;
static gpio_mode_t s_dir_mode;
static esp_err_t s_reset_error;
static esp_err_t s_level_error;
static char s_log[8][64];
static int s_logs;

esp_err_t gpio_reset_pin(gpio_num_t pin)
{
    TEST_ASSERT_EQUAL_INT(PSMD_OUTPUT_GPIO, pin);
    s_reset_calls++;
    return s_reset_error;
}

esp_err_t gpio_set_direction(gpio_num_t pin, gpio_mode_t mode)
{
    TEST_ASSERT_EQUAL_INT(PSMD_OUTPUT_GPIO, pin);
    s_dir_calls++;
    s_dir_mode = mode;
    return ESP_OK;
}

esp_err_t gpio_set_level(gpio_num_t pin, int level)
{
    TEST_ASSERT_EQUAL_INT(PSMD_OUTPUT_GPIO, pin);
    s_level_calls++;
    if (s_level_error != ESP_OK) {
        return s_level_error;
    }
    s_level = level;
    return ESP_OK;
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

static void set_up(void)
{
    s_level = -1;
    s_level_calls = 0;
    s_reset_calls = 0;
    s_dir_calls = 0;
    s_dir_mode = 0;
    s_reset_error = ESP_OK;
    s_level_error = ESP_OK;
    s_logs = 0;
}

static void init(void)
{
    set_up();
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_output_init());
}

static void test_init_configures_pin_and_starts_off(void)
{
    init();

    TEST_ASSERT_EQUAL_INT(1, s_reset_calls);
    TEST_ASSERT_EQUAL_INT(1, s_dir_calls);
    TEST_ASSERT_EQUAL_INT(GPIO_MODE_OUTPUT, s_dir_mode);
    TEST_ASSERT_EQUAL_INT(1, s_level_calls);
    TEST_ASSERT_EQUAL_INT(!PSMD_OUTPUT_ON_LEVEL, s_level);
    TEST_ASSERT_FALSE(psmd_output_get());
    TEST_ASSERT_EQUAL_INT(1, s_logs);
    TEST_ASSERT_EQUAL_STRING("Output State = OFF", s_log[0]);
}

static void test_set_on_drives_pin(void)
{
    init();
    s_level_calls = 0;
    s_logs = 0;

    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_output_set(true));
    TEST_ASSERT_EQUAL_INT(1, s_level_calls);
    TEST_ASSERT_EQUAL_INT(PSMD_OUTPUT_ON_LEVEL, s_level);
    TEST_ASSERT_TRUE(psmd_output_get());
    TEST_ASSERT_EQUAL_STRING("Output State = ON", s_log[0]);
}

static void test_set_off_drives_pin(void)
{
    init();
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_output_set(true));
    s_level_calls = 0;
    s_logs = 0;

    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_output_set(false));
    TEST_ASSERT_EQUAL_INT(1, s_level_calls);
    TEST_ASSERT_EQUAL_INT(!PSMD_OUTPUT_ON_LEVEL, s_level);
    TEST_ASSERT_FALSE(psmd_output_get());
    TEST_ASSERT_EQUAL_STRING("Output State = OFF", s_log[0]);
}

static void test_set_same_value_still_writes(void)
{
    init();
    s_level_calls = 0;

    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_output_set(true));
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_output_set(true));
    TEST_ASSERT_EQUAL_INT(2, s_level_calls);
    TEST_ASSERT_TRUE(psmd_output_get());
}

static void test_toggle_from_off(void)
{
    init();
    s_level_calls = 0;

    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_output_toggle());
    TEST_ASSERT_TRUE(psmd_output_get());
    TEST_ASSERT_EQUAL_INT(PSMD_OUTPUT_ON_LEVEL, s_level);

    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_output_toggle());
    TEST_ASSERT_FALSE(psmd_output_get());
    TEST_ASSERT_EQUAL_INT(!PSMD_OUTPUT_ON_LEVEL, s_level);
    TEST_ASSERT_EQUAL_INT(2, s_level_calls);
}

static void test_init_resets_after_on(void)
{
    init();
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_output_set(true));

    set_up();
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_output_init());
    TEST_ASSERT_FALSE(psmd_output_get());
    TEST_ASSERT_EQUAL_INT(!PSMD_OUTPUT_ON_LEVEL, s_level);
}

static void test_init_reports_reset_error(void)
{
    init();
    s_reset_error = ESP_FAIL;
    s_dir_calls = 0;

    TEST_ASSERT_EQUAL_INT(ESP_FAIL, psmd_output_init());
    TEST_ASSERT_EQUAL_INT(0, s_dir_calls);   /* stopped at the reset */
    TEST_ASSERT_FALSE(psmd_output_get());
}

static void test_set_error_keeps_state(void)
{
    init();
    TEST_ASSERT_EQUAL_INT(ESP_OK, psmd_output_set(true));
    s_level = PSMD_OUTPUT_ON_LEVEL;
    s_level_error = ESP_FAIL;
    s_logs = 0;

    TEST_ASSERT_EQUAL_INT(ESP_FAIL, psmd_output_set(false));
    TEST_ASSERT_TRUE(psmd_output_get());          /* the line is still on */
    TEST_ASSERT_EQUAL_INT(PSMD_OUTPUT_ON_LEVEL, s_level);
    TEST_ASSERT_EQUAL_INT(0, s_logs);             /* no false state in the log */

    TEST_ASSERT_EQUAL_INT(ESP_FAIL, psmd_output_toggle());
    TEST_ASSERT_TRUE(psmd_output_get());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init_configures_pin_and_starts_off);
    RUN_TEST(test_set_on_drives_pin);
    RUN_TEST(test_set_off_drives_pin);
    RUN_TEST(test_set_same_value_still_writes);
    RUN_TEST(test_toggle_from_off);
    RUN_TEST(test_init_resets_after_on);
    RUN_TEST(test_init_reports_reset_error);
    RUN_TEST(test_set_error_keeps_state);
    return UNITY_END();
}
