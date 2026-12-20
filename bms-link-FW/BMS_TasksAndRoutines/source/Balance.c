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
#include "PhantomAlgorithms.h"

//////////////////////////////////////////////////////////////////////////////////////////
static bool drainState[NUMBER_OF_CELLS_SERIES];     // last result, the hysteresis needs it

void Balance_Init(void){
    arr_bool_fill(drainState, ARRAY_LEN(drainState), false);
}

void Balance_Update(const float * const cellVolts, const bool allowBalance){
    float minCellVolt;

    if(!allowBalance || arr_f_anyNaN(cellVolts, NUMBER_OF_CELLS_SERIES)){
        arr_bool_fill(drainState, ARRAY_LEN(drainState), false);
        return;
    }
    arr_f_min(cellVolts, NUMBER_OF_CELLS_SERIES, &minCellVolt, NULL);

    for(uint8_t cell = 0; cell < NUMBER_OF_CELLS_SERIES; cell++){
        const float volts = cellVolts[cell];
        const float above = volts - minCellVolt;

        const bool turnOn  = volts > BALANCE_TARGET_VOLTS
                          || above >= BALANCE_LEAD_ON_V;

        const bool turnOff = volts <= BALANCE_TARGET_VOLTS - BALANCE_TARGET_HYST_V
                          && above <= BALANCE_LEAD_ON_V - BALANCE_LEAD_HYST_V;

        if(turnOn)
            drainState[cell] = true;
        else if(turnOff)
            drainState[cell] = false;
        // else: inside a hysteresis band, keep the last state
    }
}

void Balance_GetDrain(bool * const drain){
    memcpy(drain, drainState, sizeof(drainState));
}

size_t Balance_Compress(uint8_t * const buf, const size_t cap){
    //buf[((NUMBER_OF_CELLS_SERIES+7)/8)]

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

// The charger measured current plus a delta towards the voltage limit, at most one ramp step up.
// Being based on what the charger really gives, there is no integrator that can wind up.
float Balance_GetCurrentStep_A(const float maxCellVolt, const float chargerAmps){

    if(isnan(maxCellVolt) || isnan(chargerAmps))
        return -MAX_CHARGE_AMPS;    // can't see the cells or the charger: don't charge

    const float nowAmps = (float)clampValue(chargerAmps, 0.0, MAX_CHARGE_AMPS);

    return MIN_VAL(VoltsLimitAmps(maxCellVolt) - nowAmps, BALANCE_CHARGE_RAMP_AMPS);
}
