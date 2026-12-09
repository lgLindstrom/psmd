/* PSMD – Matter Controller (MC)
 *
 * The firmware for PSMD: an ESP32-C6 that switches one mains Output and measures
 * the Load connected to it. It is the Matter Controller side (`MC`) of the
 * application. The Power Unit (`PU`, the relay) and the Measurement Unit (`MU`)
 * are simulated until the product hardware exists (`TBD-C18`); the real `MU`
 * arrives with M7 behind the same psmd_mu interface.
 *
 * Matter shape: one endpoint that is both an On/Off Plug-in Unit (0x010A) and
 * an Electrical Sensor (0x0510), as the specification §12.1 requires.
 *   - OnOff (0x0006) mirrors Output State in both directions.
 *   - Electrical Power Measurement (0x0090): the seven instantaneous values.
 *   - Electrical Energy Measurement (0x0091): CumulativeEnergyImported (mWh).
 *   - Power Topology (0x009C): TreeTopology, the endpoint measures itself.
 *
 * Runtime, once app_main() has started everything:
 *   - psmd_button turns the pin into Short/Long Press; psmd_mode owns the
 *     Operation Mode state machine and the LED pattern.
 *   - psmd_mode -> psmd_output drives Output State; a local change is reported
 *     to Matter through on_output_changed().
 *   - A write to OnOff from Home Assistant reaches app_attribute_update_cb()
 *     and sets Output State; the output reports the state back the same way.
 *   - psmd_measure reads psmd_mu in OPERATIONAL every 5 s and calls
 *     report_measurement(), which feeds the two measurement clusters.
 *
 * Any call that touches the CHIP data model must run with the chip stack lock
 * held; see report_measurement() and the Accuracy block in app_main(). Writing
 * to the data model from an ESP-Matter callback is already locked.
 */

#include <esp_err.h>
#include <esp_log.h>
#include <esp_mac.h>
#include <esp_ota_ops.h>
#include <nvs_flash.h>

#include <cstdio>
#include <cstring>

#include <esp_matter.h>
#include <esp_matter_data_model_provider.h>
#include <esp_matter_ota.h>
#include <app/clusters/electrical-energy-measurement-server/electrical-energy-measurement-server.h>
#include <app/clusters/electrical-power-measurement-server/ElectricalPowerMeasurementDelegate.h>
#include <platform/CHIPDeviceLayer.h>
#include <platform/ConfigurationManager.h>
#include <platform/DeviceInstanceInfoProvider.h>

#include <app/server/Server.h>
#include <setup_payload/OnboardingCodesUtil.h>

#include "psmd_button.h"
#include "psmd_led.h"
#include "psmd_measure.h"
#include "psmd_mode.h"
#include "psmd_mu.h"
#include "psmd_output.h"

static const char *TAG = "psmd_main";

/* `Pairing Timeout`: 3 min (`TBD-31`). */
#define PSMD_PAIRING_TIMEOUT_S 180

using namespace esp_matter;
using namespace esp_matter::attribute;
using namespace chip::app::Clusters;

static uint16_t s_endpoint_id;  /* The one endpoint; OnOff reports go to it. */

/* EnergyMeasurementStruct.Energy constraint 0…2^62-1 mWh; used for `Accuracy`. */
constexpr int64_t kMaxEnergyMwh = 0x3FFFFFFFFFFFFFFF;

static void print_onboarding_codes(void)
{
    PrintOnboardingCodes(chip::RendezvousInformationFlags(chip::RendezvousInformationFlag::kBLE));
}

/* One line per Fabric, so a test can tell two entries of the same Fabric (the
 * same compressed ID) from two controllers. */
static void log_fabrics(const char *when)
{
    auto &table = chip::Server::GetInstance().GetFabricTable();
    ESP_LOGI(TAG, "%s: %u fabric(s)", when, (unsigned)table.FabricCount());
    for (const auto &fabric : table) {
        ESP_LOGI(TAG,
                 "  index %u compressed 0x%016llX fabric 0x%016llX node 0x%016llX vendor 0x%04X",
                 (unsigned)fabric.GetFabricIndex(), (unsigned long long)fabric.GetCompressedFabricId(),
                 (unsigned long long)fabric.GetFabricId(), (unsigned long long)fabric.GetNodeId(),
                 (unsigned)fabric.GetVendorId());
    }
}

static const char *ota_event_name(chip::DeviceLayer::OtaState state)
{
    switch (state) {
    case chip::DeviceLayer::kOtaSpaceAvailable:
        return "space available";
    case chip::DeviceLayer::kOtaDownloadInProgress:
        return "download in progress";
    case chip::DeviceLayer::kOtaDownloadComplete:
        return "download complete";
    case chip::DeviceLayer::kOtaDownloadFailed:
        return "download failed";
    case chip::DeviceLayer::kOtaDownloadAborted:
        return "download aborted";
    case chip::DeviceLayer::kOtaApplyInProgress:
        return "apply in progress";
    case chip::DeviceLayer::kOtaApplyComplete:
        return "apply complete";
    case chip::DeviceLayer::kOtaApplyFailed:
        return "apply failed";
    default:
        return "unknown";
    }
}

static const char *ota_image_state_name(esp_ota_img_states_t state)
{
    switch (state) {
    case ESP_OTA_IMG_NEW:
        return "NEW";
    case ESP_OTA_IMG_PENDING_VERIFY:
        return "PENDING_VERIFY";
    case ESP_OTA_IMG_VALID:
        return "VALID";
    case ESP_OTA_IMG_INVALID:
        return "INVALID";
    case ESP_OTA_IMG_ABORTED:
        return "ABORTED";
    case ESP_OTA_IMG_UNDEFINED:
    default:
        return "UNDEFINED";
    }
}

/* Confirm the running image after an OTA apply. ESP-Matter applies the image
 * but leaves the confirmation to the application; a reset before this call
 * rolls back to the previous slot (TBD-41). */
static void confirm_ota_image(void)
{
    const esp_partition_t *running = esp_ota_get_running_partition();
    if (running == nullptr) {
        ESP_LOGW(TAG, "OTA running partition not found");
        return;
    }
    esp_ota_img_states_t state;
    esp_err_t err = esp_ota_get_state_partition(running, &state);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "OTA state unavailable: %s", esp_err_to_name(err));
        return;
    }
    ESP_LOGI(TAG, "OTA image state: %s", ota_image_state_name(state));
    if (state != ESP_OTA_IMG_PENDING_VERIFY) {
        return;
    }
    err = esp_ota_mark_app_valid_cancel_rollback();
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "OTA image confirmed");
    } else {
        ESP_LOGE(TAG, "OTA image confirm failed: %s", esp_err_to_name(err));
    }
}

static esp_err_t app_identification_cb(identification::callback_type_t type, uint16_t endpoint_id,
                                       uint8_t effect_id, uint8_t effect_variant, void *priv_data)
{
    ESP_LOGI(TAG, "Identify: type %u, effect %u, variant %u", type, effect_id, effect_variant);
    return ESP_OK;
}

static esp_err_t app_attribute_update_cb(callback_type_t type, uint16_t endpoint_id, uint32_t cluster_id,
                                         uint32_t attribute_id, esp_matter_attr_val_t *val, void *priv_data)
{
    if (type == PRE_UPDATE && cluster_id == OnOff::Id && attribute_id == OnOff::Attributes::OnOff::Id) {
        // PRE_UPDATE runs before the attribute is stored, so a failing output
        // update rejects the write. One endpoint: OnOff is the Output.
        return psmd_output_set(val->val.b);
    }
    return ESP_OK;
}

static void publish_output_state(bool on)
{
    // A local change has already set the value; the report tells subscribers
    // (Home Assistant) about it.
    esp_matter_attr_val_t val = esp_matter_bool(on);
    esp_err_t err = attribute::report(s_endpoint_id, OnOff::Id, OnOff::Attributes::OnOff::Id, &val);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "OnOff report failed: %s", esp_err_to_name(err));
    }
}

/* The sample last published in OPERATIONAL. The delegate serves it to Matter
 * and the 5 s cycle marks the attributes dirty, so Home Assistant gets a report
 * even when the value did not change. Nothing is published in LOCAL or
 * PAIRING. */
static psmd_measurement_t s_sample;
static bool s_sample_valid;

using MeasurementValue = chip::app::DataModel::Nullable<int64_t>;

/* Matter shows `null` (unknown) until the first sample exists. */
static MeasurementValue published(int32_t value)
{
    return s_sample_valid ? MeasurementValue(value) : MeasurementValue();
}

/* Electrical Power Measurement serves its attributes from a delegate;
 * PowerMode and NumberOfMeasurementTypes are managed by the cluster and cannot
 * be set through the attribute store. */
class PowerMeasurementDelegate : public ElectricalPowerMeasurement::Delegate
{
public:
    ElectricalPowerMeasurement::PowerModeEnum GetPowerMode() override
    {
        return ElectricalPowerMeasurement::PowerModeEnum::kAc;
    }
    uint8_t GetNumberOfMeasurementTypes() override { return 7; }

    /* One entry is mandatory: the load is 0…200 W.
     * shortcut: the accuracy is a placeholder until the MU calibration
     * (TBD-28, GAP-02). */
    CHIP_ERROR StartAccuracyRead() override { return CHIP_NO_ERROR; }
    CHIP_ERROR GetAccuracyByIndex(uint8_t index,
                                  ElectricalPowerMeasurement::Structs::MeasurementAccuracyStruct::Type &out) override
    {
        if (index != 0) {
            return CHIP_ERROR_PROVIDER_LIST_EXHAUSTED;
        }
        s_accuracy_range.rangeMin = 0;
        s_accuracy_range.rangeMax = 200000;
        s_accuracy_range.percentMax = chip::Optional<chip::Percent100ths>(chip::Percent100ths(500));
        out.measurementType = ElectricalPowerMeasurement::MeasurementTypeEnum::kActivePower;
        out.measured = true;
        out.minMeasuredValue = 0;
        out.maxMeasuredValue = 200000;
        out.accuracyRanges =
            chip::Span<const ElectricalPowerMeasurement::Structs::MeasurementAccuracyRangeStruct::Type>(
                &s_accuracy_range, 1);
        return CHIP_NO_ERROR;
    }
    CHIP_ERROR EndAccuracyRead() override { return CHIP_NO_ERROR; }

    CHIP_ERROR StartRangesRead() override { return CHIP_ERROR_NOT_IMPLEMENTED; }
    CHIP_ERROR GetRangeByIndex(uint8_t,
                               ElectricalPowerMeasurement::Structs::MeasurementRangeStruct::Type &) override
    {
        return CHIP_ERROR_NOT_IMPLEMENTED;
    }
    CHIP_ERROR EndRangesRead() override { return CHIP_NO_ERROR; }

    CHIP_ERROR StartHarmonicCurrentsRead() override { return CHIP_ERROR_NOT_IMPLEMENTED; }
    CHIP_ERROR GetHarmonicCurrentsByIndex(uint8_t,
                                          ElectricalPowerMeasurement::Structs::HarmonicMeasurementStruct::Type &) override
    {
        return CHIP_ERROR_NOT_IMPLEMENTED;
    }
    CHIP_ERROR EndHarmonicCurrentsRead() override { return CHIP_NO_ERROR; }

    CHIP_ERROR StartHarmonicPhasesRead() override { return CHIP_ERROR_NOT_IMPLEMENTED; }
    CHIP_ERROR GetHarmonicPhasesByIndex(uint8_t,
                                        ElectricalPowerMeasurement::Structs::HarmonicMeasurementStruct::Type &) override
    {
        return CHIP_ERROR_NOT_IMPLEMENTED;
    }
    CHIP_ERROR EndHarmonicPhasesRead() override { return CHIP_NO_ERROR; }

    MeasurementValue GetVoltage() override { return published(s_sample.voltage_mv); }
    MeasurementValue GetActiveCurrent() override { return published(s_sample.current_ma); }
    MeasurementValue GetActivePower() override { return published(s_sample.active_power_mw); }
    MeasurementValue GetApparentPower() override { return published(s_sample.apparent_power_mva); }
    MeasurementValue GetReactivePower() override { return published(s_sample.reactive_power_mvar); }
    MeasurementValue GetPowerFactor() override { return published(s_sample.phase_delay_pct100); }
    MeasurementValue GetFrequency() override { return published(s_sample.frequency_mhz); }

    /* Optional attributes PSMD does not expose. */
    MeasurementValue GetReactiveCurrent() override { return MeasurementValue(); }
    MeasurementValue GetApparentCurrent() override { return MeasurementValue(); }
    MeasurementValue GetRMSVoltage() override { return MeasurementValue(); }
    MeasurementValue GetRMSCurrent() override { return MeasurementValue(); }
    MeasurementValue GetRMSPower() override { return MeasurementValue(); }
    MeasurementValue GetNeutralCurrent() override { return MeasurementValue(); }

private:
    ElectricalPowerMeasurement::Structs::MeasurementAccuracyRangeStruct::Type s_accuracy_range;
};

/* One 5 s sample in OPERATIONAL: publish it and tell Matter to report it. The
 * seven instantaneous attributes are served by the delegate, so report() (the
 * attribute store) does not apply; they are marked dirty every cycle, so Home
 * Assistant gets a report even when the value did not change. Energy is pushed
 * as a snapshot and is reported by CHIP only when the value changes. Nothing is
 * published in LOCAL or PAIRING. */
static void report_measurement(const psmd_measurement_t *sample)
{
    static const uint32_t attribute_ids[] = {
        ElectricalPowerMeasurement::Attributes::Voltage::Id,
        ElectricalPowerMeasurement::Attributes::ActiveCurrent::Id,
        ElectricalPowerMeasurement::Attributes::ActivePower::Id,
        ElectricalPowerMeasurement::Attributes::ApparentPower::Id,
        ElectricalPowerMeasurement::Attributes::ReactivePower::Id,
        ElectricalPowerMeasurement::Attributes::PowerFactor::Id,
        ElectricalPowerMeasurement::Attributes::Frequency::Id,
    };

    s_sample = *sample;
    s_sample_valid = true;

    lock::ScopedChipStackLock lock(portMAX_DELAY);
    for (uint32_t id : attribute_ids) {
        data_model::provider::get_instance().ReportAttributeChanged(
            chip::app::AttributePathParams(s_endpoint_id, ElectricalPowerMeasurement::Id, id));
    }

    /* M6: `CumulativeEnergyImported` = EnergyMeasurementStruct{ Energy = mWh },
     * the accumulated energy owned by the MU (`TBD-C22`); no exported energy,
     * no reset (`TBD-38` deferred). Optional timestamps are omitted. */
    ElectricalEnergyMeasurement::Structs::EnergyMeasurementStruct::Type energy{};
    energy.energy = sample->energy_mwh;
    chip::app::DataModel::Nullable<ElectricalEnergyMeasurement::Structs::EnergyMeasurementStruct::Type> imported(energy);
    ElectricalEnergyMeasurement::NotifyCumulativeEnergyMeasured(s_endpoint_id, imported, chip::app::DataModel::NullNullable);
}

/* The Electrical Sensor shares the endpoint with the On/Off Plug-in Unit
 * (specification §12.1) and measures the load the Output switches. It adds two
 * measurement clusters on that endpoint:
 *   - Electrical Power Measurement (0x0090) with the AC feature, served by the
 *     delegate below;
 *   - Electrical Energy Measurement (0x0091) with ImportedEnergy + CumulativeEnergy.
 * Power Topology requires exactly one feature: TreeTopology covers the endpoint
 * itself (Core §11.8), which is what a plug measures. */
static void add_electrical_sensor(endpoint_t *endpoint)
{
    static PowerMeasurementDelegate delegate;
    endpoint::electrical_sensor::config_t config;
    config.power_topology.feature_flags = cluster::power_topology::feature::tree_topology::get_id();
    config.with_electrical_power_measurement().feature_flags =
        cluster::electrical_power_measurement::feature::alternating_current::get_id();
    config.with_electrical_power_measurement().delegate = &delegate;
    // M6: Electrical Energy Measurement, accumulated energy imported by the load.
    config.with_electrical_energy_measurement().feature_flags =
        cluster::electrical_energy_measurement::feature::imported_energy::get_id() |
        cluster::electrical_energy_measurement::feature::cumulative_energy::get_id();
    ESP_ERROR_CHECK(endpoint::electrical_sensor::add(endpoint, &config));

    cluster_t *power_cluster = cluster::get(endpoint, ElectricalPowerMeasurement::Id);
    ESP_ERROR_CHECK(power_cluster == nullptr ? ESP_FAIL : ESP_OK);

    // ActivePower comes with the cluster; the other optional attributes are
    // added here, and the delegate reports them as unknown until the first
    // sample.
    attribute_t *(*const creators[])(cluster_t *, nullable<int64_t>) = {
        cluster::electrical_power_measurement::attribute::create_voltage,
        cluster::electrical_power_measurement::attribute::create_active_current,
        cluster::electrical_power_measurement::attribute::create_apparent_power,
        cluster::electrical_power_measurement::attribute::create_reactive_power,
        cluster::electrical_power_measurement::attribute::create_power_factor,
        cluster::electrical_power_measurement::attribute::create_frequency,
    };
    for (auto create : creators) {
        attribute_t *created = create(power_cluster, nullable<int64_t>());
        ESP_ERROR_CHECK(created == nullptr ? ESP_FAIL : ESP_OK);
    }
}

static void commissioning_window_work(intptr_t open)
{
    auto &manager = chip::Server::GetInstance().GetCommissioningWindowManager();

    if (open != 0) {
        if (manager.IsCommissioningWindowOpen()) {
            // The 900 s window from Power-up may still be open (TBD-31); do not
            // restart its timer.
            ESP_LOGI(TAG, "Commissioning window already open");
            psmd_mode_pairing();
            return;
        }
        CHIP_ERROR err = manager.OpenBasicCommissioningWindow(chip::System::Clock::Seconds32(PSMD_PAIRING_TIMEOUT_S));
        if (err == CHIP_NO_ERROR) {
            // The event callback logs "Commissioning window opened"; only the
            // codes are printed here. PAIRING follows the open, not the event,
            // so the boot window that is closed again does not show it.
            psmd_mode_pairing();
            print_onboarding_codes();
        } else {
            ESP_LOGE(TAG, "Commissioning window: %" CHIP_ERROR_FORMAT, err.Format());
        }
    } else if (manager.IsCommissioningWindowOpen()) {
        // The event callback logs "Commissioning window closed".
        manager.CloseCommissioningWindow();
    }
}

static void on_commissioning_window(bool open)
{
    // CHIP calls the event handler on its own task; the window manager has to
    // run on the platform task.
    CHIP_ERROR err = chip::DeviceLayer::PlatformMgr().ScheduleWork(commissioning_window_work, open ? 1 : 0);
    if (err != CHIP_NO_ERROR) {
        ESP_LOGE(TAG, "ScheduleWork: %" CHIP_ERROR_FORMAT, err.Format());
    }
}

/* CHIP lifecycle events. `app_event_cb` runs on the CHIP task and must not
 * block, so a commissioning-window change is handed to the platform task
 * through on_commissioning_window(). */
static void app_event_cb(const ChipDeviceEvent *event, intptr_t arg)
{
    switch (event->Type) {
    case chip::DeviceLayer::DeviceEventType::kCommissioningComplete:
        ESP_LOGI(TAG, "Commissioning complete");
        psmd_mode_commissioned();
        log_fabrics("Fabrics after commissioning");
        break;
    case chip::DeviceLayer::DeviceEventType::kCommissioningWindowOpened:
        ESP_LOGI(TAG, "Commissioning window opened");
        log_fabrics("Fabrics at window open");
        break;
    case chip::DeviceLayer::DeviceEventType::kCommissioningWindowClosed:
        ESP_LOGI(TAG, "Commissioning window closed");
        // CHIP also stops advertising when PASE is established, so the event
        // alone does not mean the attempt failed: an armed fail-safe means the
        // commissioning is still running.
        if (!chip::Server::GetInstance().GetFailSafeContext().IsFailSafeArmed()) {
            psmd_mode_window_closed(chip::Server::GetInstance().GetFabricTable().FabricCount() > 0);
        }
        break;
    case chip::DeviceLayer::DeviceEventType::kFabricRemoved: {
        // Removing one Fabric does not make the device commissionable: another
        // controller may still own one (multi-admin), so the mode and the window
        // wait for the last.
        uint8_t fabrics_left = chip::Server::GetInstance().GetFabricTable().FabricCount();
        ESP_LOGI(TAG, "Fabric removed (%u left)", (unsigned)fabrics_left);
        log_fabrics("Fabrics after removal");
        if (fabrics_left == 0) {
            psmd_mode_fabric_removed();
            // No administrator left: the device must not stay on the network.
            chip::DeviceLayer::ConnectivityMgr().ClearWiFiStationProvision();
            ESP_LOGI(TAG, "Wi-Fi credentials erased");
            on_commissioning_window(true);
        }
        break;
    }
    case chip::DeviceLayer::DeviceEventType::kOtaStateChanged: {
        chip::DeviceLayer::OtaState ota = event->OtaStateChanged.newState;
        switch (ota) {
        case chip::DeviceLayer::kOtaDownloadInProgress:
        case chip::DeviceLayer::kOtaDownloadComplete:
        case chip::DeviceLayer::kOtaApplyInProgress:
        case chip::DeviceLayer::kOtaApplyComplete:
            psmd_mode_ota(true, false);
            break;
        case chip::DeviceLayer::kOtaDownloadFailed:
        case chip::DeviceLayer::kOtaDownloadAborted:
        case chip::DeviceLayer::kOtaApplyFailed:
            psmd_mode_ota(false, true);
            break;
        default:
            // kOtaSpaceAvailable is not a transition; keep the current pattern.
            break;
        }
        ESP_LOGI(TAG, "OTA: %s", ota_event_name(ota));
        break;
    }
    default:
        break;
    }
}

static void on_output_changed(bool on)
{
    /* Local control path: psmd_mode already drove the pin, this only tells
     * Matter subscribers. */
    publish_output_state(on);
}

static void on_factory_reset(void)
{
    ESP_LOGW(TAG, "Factory reset");
    esp_err_t err = esp_matter::factory_reset();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Factory reset failed: %s", esp_err_to_name(err));
    }
}

/* Per-unit `SerialNumber` (`TBD-30`): the board's base MAC, stored once. */
static void store_serial_number(void)
{
    uint8_t mac[6];
    esp_err_t mac_err = esp_read_mac(mac, ESP_MAC_BASE);
    if (mac_err != ESP_OK) {
        ESP_LOGE(TAG, "Base MAC: %s", esp_err_to_name(mac_err));
        return;
    }
    char serial[32];
    snprintf(serial, sizeof(serial), "PSMD-DEV-%02X%02X%02X%02X%02X%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    char stored[32] = {};
    CHIP_ERROR err = chip::DeviceLayer::GetDeviceInstanceInfoProvider()->GetSerialNumber(stored, sizeof(stored));
    // Skip the NVS write when the stored value already matches: it is written
    // once per unit, not once per boot.
    if (err == CHIP_NO_ERROR && strcmp(stored, serial) == 0) {
        return;
    }
    err = chip::DeviceLayer::ConfigurationMgr().StoreSerialNumber(serial, strlen(serial));
    if (err == CHIP_NO_ERROR) {
        ESP_LOGI(TAG, "SerialNumber = %s", serial);
    } else {
        ESP_LOGE(TAG, "StoreSerialNumber: %" CHIP_ERROR_FORMAT, err.Format());
    }
}

extern "C" void app_main()
{
    /* 1. Drivers first. NVS must exist before esp-matter and the simulated MU
     *    read it; the LED and Output start in their Power-up states. */
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(psmd_led_init());
    ESP_ERROR_CHECK(psmd_output_init());
    ESP_ERROR_CHECK(psmd_mu_init());

    /* 2. Static Matter data model: node, endpoint and clusters. Nothing is
     *    served yet; esp_matter::start() picks it up below. */
    node::config_t node_config;
    node_t *node = node::create(&node_config, app_attribute_update_cb, app_identification_cb);
    ESP_ERROR_CHECK(node == nullptr ? ESP_FAIL : ESP_OK);

    endpoint::on_off_plug_in_unit::config_t plug_config;
    plug_config.on_off.on_off = false;
    // Power-loss Recovery: Output State is OFF at Power-up.
    plug_config.on_off_lighting.start_up_on_off = nullable<uint8_t>(0);

    endpoint_t *endpoint = endpoint::on_off_plug_in_unit::create(node, &plug_config, ENDPOINT_FLAG_NONE, nullptr);
    ESP_ERROR_CHECK(endpoint == nullptr ? ESP_FAIL : ESP_OK);
    s_endpoint_id = endpoint::get_id(endpoint);

    ESP_LOGI(TAG, "On/Off Plug-in Unit on endpoint %u", s_endpoint_id);
    add_electrical_sensor(endpoint);
    ESP_LOGI(TAG, "Electrical Sensor on endpoint %u: 7 instantaneous values reported every 5 s",
             s_endpoint_id);

    /* 3. Let CHIP serve the data model and run its own tasks. The event
     *    callback now owns everything that happens after this point. */
    ESP_ERROR_CHECK(esp_matter::start(app_event_cb));
    store_serial_number();

    /* Detect a stalled OTA download: the requestor's watchdog defaults to 6 h
     * (DefaultOTARequestorDriver.h), not the 300 s its header claims. */
    esp_matter_ota_config_t ota_config = {};
    ota_config.watchdog_timeout = 300;
    ESP_ERROR_CHECK(esp_matter_ota_requestor_set_config(ota_config));

    /* 4. Post-start attributes. `Accuracy` is mandatory in Electrical Energy
     *    Measurement; one range is required. Values are placeholders until MU
     *    calibration (`TBD-28`, `GAP-02`), `MeasurementType` = ElectricalEnergy,
     *    range 0…2^62-1 mWh.
     *    shortcut: no accuracy data from the MU; refine with real calibration. */
    static ElectricalEnergyMeasurement::Structs::MeasurementAccuracyRangeStruct::Type energy_accuracy_range{};
    energy_accuracy_range.rangeMin = 0;
    energy_accuracy_range.rangeMax = kMaxEnergyMwh;
    static ElectricalEnergyMeasurement::Structs::MeasurementAccuracyStruct::Type energy_accuracy{};
    energy_accuracy.measurementType = ElectricalEnergyMeasurement::MeasurementTypeEnum::kElectricalEnergy;
    energy_accuracy.measured = true;
    energy_accuracy.minMeasuredValue = 0;
    energy_accuracy.maxMeasuredValue = kMaxEnergyMwh;
    energy_accuracy.accuracyRanges =
        chip::Span<const ElectricalEnergyMeasurement::Structs::MeasurementAccuracyRangeStruct::Type>(
            &energy_accuracy_range, 1);
    CHIP_ERROR accuracy_err;
    {
        // `SetMeasurementAccuracy` notifies attribute listeners; needs the stack lock (see `report_measurement`).
        lock::ScopedChipStackLock energy_lock(portMAX_DELAY);
        accuracy_err = ElectricalEnergyMeasurement::SetMeasurementAccuracy(s_endpoint_id, energy_accuracy);
    }
    if (accuracy_err != CHIP_NO_ERROR) {
        ESP_LOGE(TAG, "SetMeasurementAccuracy: %" CHIP_ERROR_FORMAT, accuracy_err.Format());
    }

    // Power-loss Recovery: OnOff is non-volatile and esp-matter restores the
    // stored value at Power-up, so Output State is set to OFF again.
    esp_matter_attr_val_t off = esp_matter_bool(false);
    ESP_ERROR_CHECK(attribute::update(s_endpoint_id, OnOff::Id, OnOff::Attributes::OnOff::Id, &off));

    /* 5. Application behaviour: Operation Mode, the measurement loop and the
     *    button. psmd_mode_init() logs the boot mode and starts the 5 s startup
     *    blink; psmd_measure starts reading; the button task comes last so the
     *    device never reacts before its state machine exists. */
    // Boot Mode: OPERATIONAL when the device already has a Fabric, otherwise
    // LOCAL. The count is logged so a test can tell how many are present.
    uint8_t fabrics = chip::Server::GetInstance().GetFabricTable().FabricCount();
    ESP_LOGI(TAG, "Fabrics at Power-up = %u", (unsigned)fabrics);
    log_fabrics("Fabrics at Power-up");
    bool commissioned = fabrics > 0;
    psmd_mode_callbacks_t callbacks = {};
    callbacks.on_output_changed = on_output_changed;
    callbacks.on_commissioning_window = on_commissioning_window;
    callbacks.on_factory_reset = on_factory_reset;
    ESP_ERROR_CHECK(psmd_mode_init(commissioned, &callbacks));
    ESP_ERROR_CHECK(psmd_measure_start(report_measurement));
    ESP_ERROR_CHECK(psmd_button_init(psmd_mode_button_event));

    /* Every boot path is up: confirm a pending OTA image, so the bootloader
     * keeps it instead of rolling back on the next reset (TBD-41). */
    confirm_ota_image();

    /* 6. Pair only on Long Press: close the window ESP-Matter opens at Power-up,
     *    so the device is never pairable outside PAIRING and its slow blink. */
    if (!commissioned) {
        on_commissioning_window(false);
    }
}
