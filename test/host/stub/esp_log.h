#pragma once

/* Captures the formatted line instead of printing it, so a case can assert on
 * the text the manual plans match. A test that expects no log declares the
 * function anyway; a module that never logs needs no sink. */
void test_log_line(const char *tag, const char *fmt, ...);

#define ESP_LOGI(tag, fmt, ...) test_log_line(tag, fmt, ##__VA_ARGS__)
#define ESP_LOGW(tag, fmt, ...) test_log_line(tag, fmt, ##__VA_ARGS__)
#define ESP_LOGE(tag, fmt, ...) test_log_line(tag, fmt, ##__VA_ARGS__)
