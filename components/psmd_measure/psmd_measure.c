#include "psmd_measure.h"

#include <inttypes.h>
#include <stdbool.h>

#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "psmd_mode.h"
#include "psmd_mu.h"

static const char *TAG = "psmd_measure";

#define MEASURE_INTERVAL_MS 5000
#define MEASURE_TASK_STACK  4096
#define MEASURE_TASK_PRIO   5

static psmd_measure_report_t s_report;

static void measure_task(void *arg)
{
    (void)arg;
    /* `read_error` makes a dead MU log once per outage, not every 5 s. */
    bool read_error = false;

    for (;;) {
        /* Measurement itself runs always; only reporting waits for OPERATIONAL
         * (the MU keeps measuring and counting energy in the other modes). */
        if (psmd_mode_get() == PSMD_MODE_OPERATIONAL) {
            psmd_measurement_t m;
            esp_err_t err = psmd_mu_read(&m);

            if (err == ESP_OK) {
                if (read_error) {
                    ESP_LOGI(TAG, "MU available again");
                    read_error = false;
                }
                if (s_report != NULL) {
                    s_report(&m);
                }
                ESP_LOGI(TAG,
                         "V=%" PRId32 " mV I=%" PRId32 " mA S=%" PRId32 " mVA P=%" PRId32
                         " mW Q=%" PRId32 " mVAR phase=%" PRId32 " F=%" PRId32 " mHz E=%" PRId64
                         " mWh",
                         m.voltage_mv, m.current_ma, m.apparent_power_mva, m.active_power_mw,
                         m.reactive_power_mvar, m.phase_delay_pct100, m.frequency_mhz, m.energy_mwh);
            } else if (!read_error) {
                ESP_LOGW(TAG, "MU read failed: %s", esp_err_to_name(err));
                read_error = true;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(MEASURE_INTERVAL_MS));
    }
}

esp_err_t psmd_measure_start(psmd_measure_report_t report)
{
    s_report = report;
    return xTaskCreate(measure_task, "psmd_measure", MEASURE_TASK_STACK, NULL, MEASURE_TASK_PRIO,
                       NULL) == pdPASS
               ? ESP_OK
               : ESP_ERR_NO_MEM;
}
