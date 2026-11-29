/* PSMD – one measurement sample
 *
 * One 5 s sample from the Measurement Unit (MU), already in the units Matter
 * uses, so neither the measurement loop nor the reporting code has to scale it.
 * Seven fields are instantaneous values of the current sample (`TBD-C23`);
 * `energy_mwh` is the only accumulated value. The MU owns it (`TBD-C22`) and
 * keeps it across power loss (`TBD-12`), so `MC` never adds to it.
 *
 * `MC` (this firmware) does not measure or derive a value; it republishes the
 * sample as Matter attributes. A failed read leaves the struct undefined; the
 * caller must check the return value of psmd_mu_read() first.
 */

#pragma once

#include <stdint.h>

typedef struct {
    /** Voltage, mV (mains RMS, e.g. 230000 = 230 V). 0 with no Load connected. */
    int32_t voltage_mv;
    /** Active current, mA (e.g. 870 = 0.87 A). 0 with no Load connected. */
    int32_t current_ma;
    /** Apparent power, mVA (e.g. 200000 = 200 VA). */
    int32_t apparent_power_mva;
    /** Active power, mW (e.g. 180000 = 180 W). */
    int32_t active_power_mw;
    /** Reactive power, mVAR (e.g. 87178 = 87.178 var). */
    int32_t reactive_power_mvar;
    /** Phase delay reported as PowerFactor, percent100ths (0.90 -> 9000). */
    int32_t phase_delay_pct100;
    /** Frequency, mHz (e.g. 50000 = 50 Hz). */
    int32_t frequency_mhz;
    /** Accumulated imported energy, mWh. Cumulative, not instantaneous; the MU
     *  keeps the running total (TBD-C22, TBD-12). */
    int64_t energy_mwh;
} psmd_measurement_t;
