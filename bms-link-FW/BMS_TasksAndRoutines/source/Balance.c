/*
 * Balance.c
 *
 *  Created on: Aug 31, 2026
 *      Author: tanjo
 */
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "Balance.h"

//////////////////////////////////////////////////////////////////////////////////////////
void Balance_Update(const float *cellVolts, bool *drain){
    if(arr_f_anyNaN(cellVolts, NUMBER_OF_CELLS_SERIES)){
        memset(drain, 0, NUMBER_OF_CELLS_SERIES * sizeof(drain[0]));
        return;
    }

    float minCellVolt;
    arr_f_min(cellVolts, NUMBER_OF_CELLS_SERIES, &minCellVolt, NULL);

    for(uint8_t cell = 0; cell < NUMBER_OF_CELLS_SERIES; cell++){
        const float above = cellVolts[cell] - minCellVolt;

        const bool turnOn  = cellVolts[cell] > BALANCE_TARGET_VOLTS
                          || above >= BALANCE_LEAD_ON_V;

        const bool turnOff = cellVolts[cell] <= BALANCE_TARGET_VOLTS - BALANCE_TARGET_HYST_V
                          && above <= BALANCE_LEAD_ON_V - BALANCE_LEAD_HYST_V;

        if(turnOn)
            drain[cell] = true;
        else if(turnOff)
            drain[cell] = false;
        // else: inside a hysteresis band, keep the last state
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
float Balance_GetDrainAmps(const float *cellVolts, const bool *drain){

    float totalAmps = 0.0f;
    for(uint8_t cell = 0; cell < NUMBER_OF_CELLS_SERIES; cell++){
        if(drain[cell])
            totalAmps += cellVolts[cell] / DRAIN_OHMS;
    }
    return totalAmps;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Charge current the highest cell allows (can be negative far over the target)
static float VoltsLimitAmps(const float maxCellVolt){

    // what the drain can hold at the target
    const float holdAmps = MIN_VAL(MAX_CHARGE_AMPS,
            BALANCE_CHARGE_DRAIN_MARGIN * BALANCE_TARGET_VOLTS / DRAIN_OHMS);

    const float over = maxCellVolt - BALANCE_TARGET_VOLTS;
    if(over <= 0.0f)
        return holdAmps - BALANCE_CHARGE_KC_AMPS_PER_V * over;
    return holdAmps * (1.0f - over / BALANCE_OVERSHOOT_STOP_V);
}

// The limit is the measured charger current plus a delta towards the voltage limit, at most one ramp step up.
// Being based on what the charger really gives, there is no integrator that can wind up.
float Balance_GetMaxChargeAmps(const float maxCellVolt, const float chargerAmps){

    if(isnan(maxCellVolt) || isnan(chargerAmps))
        return 0.0f;    // can't see the cells or the charger: don't charge

    const float nowAmps = (float)clampValue(chargerAmps, 0.0, MAX_CHARGE_AMPS);
    const float delta = MIN_VAL(VoltsLimitAmps(maxCellVolt) - nowAmps, BALANCE_CHARGE_RAMP_AMPS);

    return (float)clampValue(nowAmps + delta, 0.0, MAX_CHARGE_AMPS);
}
