#include <sdkconfig.h>

#if CONFIG_PSMD_MU_SIM

#include "mu_backend.h"

#include <esp_check.h>
#include <esp_log.h>
#include <nvs.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>

#include <inttypes.h>

#include "mu_sim_model.h"
#include "psmd_output.h"

static const char *TAG = "psmd_mu";

#define SIM_INTERVAL_US (5 * 1000 * 1000)

/* TBD-12: the accumulated energy survives a power loss; owned by the MU. */
#define NVS_NAMESPACE "psmd_mu_sim"
#define NVS_KEY_ENERGY "energy_mwh"

/* Written by the timer callback, read by psmd_mu_read(). */
static psmd_measurement_t s_sample;
static int64_t s_energy_mwh;
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static esp_timer_handle_t s_timer;
static nvs_handle_t s_nvs;
static bool s_nvs_ok;

static void sim_tick(void *arg)
{
    (void)arg;
    /* The simulated MU sees only the Output State, never Operation Mode. */
    bool load = psmd_output_get();
    psmd_measurement_t sample;
    int64_t energy_before = s_energy_mwh;
    mu_sim_model_step(load, &sample, &s_energy_mwh);

    taskENTER_CRITICAL(&s_lock);
    s_sample = sample;
    taskEXIT_CRITICAL(&s_lock);

    /* shortcut: one NVS commit per changed 5 s cycle; throttle for flash wear
     * when the real MU arrives or energy needs a shorter granularity. */
    if (s_nvs_ok && s_energy_mwh != energy_before) {
        if (nvs_set_i64(s_nvs, NVS_KEY_ENERGY, s_energy_mwh) == ESP_OK) {
            (void)nvs_commit(s_nvs);
        }
    }
}

esp_err_t mu_backend_init(void)
{
    /* TBD-12: restore accumulated energy across power loss. app_main() calls
     * nvs_flash_init() first; a missing/failed handle just starts from the
     * restored-or-zero value without blocking measurement. */
    esp_err_t nvs_err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &s_nvs);
    if (nvs_err == ESP_OK) {
        int64_t stored = 0;
        if (nvs_get_i64(s_nvs, NVS_KEY_ENERGY, &stored) == ESP_OK) {
            s_energy_mwh = stored;
        }
        s_nvs_ok = true;
        ESP_LOGI(TAG, "Restored accumulated energy %" PRId64 " mWh", s_energy_mwh);
    } else {
        ESP_LOGW(TAG, "NVS open failed (%s); energy starts at 0", esp_err_to_name(nvs_err));
    }

    /* Seed the first readable sample with the restored total, so nothing can
     * report `CumulativeEnergyImported` = 0 before the first sim_tick. */
    s_sample.energy_mwh = s_energy_mwh;

    const esp_timer_create_args_t args = {
        .callback = sim_tick,
        .name = "psmd_mu_sim",
    };
    ESP_RETURN_ON_ERROR(esp_timer_create(&args, &s_timer), TAG, "timer create failed");
    ESP_RETURN_ON_ERROR(esp_timer_start_periodic(s_timer, SIM_INTERVAL_US), TAG, "timer start failed");

    ESP_LOGI(TAG, "Simulated MU on a 5 s cycle");
    return ESP_OK;
}

esp_err_t mu_backend_read(psmd_measurement_t *out)
{
    taskENTER_CRITICAL(&s_lock);
    *out = s_sample;
    taskEXIT_CRITICAL(&s_lock);
    return ESP_OK;
}

#endif
