/*
 * Balance.h
 *
 *  Created on: Aug 30, 2026
 *      Author: tanjo
 */

#ifndef PHANTOM_DRIVERS_INCLUDE_BALANCE_H_
#define PHANTOM_DRIVERS_INCLUDE_BALANCE_H_

#include <stdint.h>
#include <stdbool.h>
#include "SlaveCommunication_Hardware.h"
#include "BatteryCell_Hardware.h"
#include "FullBattery_Hardware.h"
#include "PhantomAlgorithms.h"

#define MAX_CHARGE_AMPS 10

///////////////////////////////////////////////////////////////////
// Cell volts are assumed to be open-circuit volts.
#define BALANCE_TARGET_VOLTS        (MAX_CELL_CHARGING_VOLTAGE_TARGET_F)

// A cell drains while it is above the target, or above the lowest cell by LEAD_ON_V.
// Each rule has hysteresis: the drain stays on until the cell is below BOTH off levels.
#define BALANCE_TARGET_HYST_V       0.005f  // off at TARGET - HYST
#define BALANCE_LEAD_ON_V           0.030f  // on  at (cell - lowest) >= LEAD_ON_V
#define BALANCE_LEAD_HYST_V         0.010f  // off at (cell - lowest) <= LEAD_ON_V - HYST

///////////////////////////////////////////////////////////////////
// Charge current limit from the highest cell. At the target the voltage rule allows what the drain can hold,
// below it the allowed current goes up by Kc, above it it goes down to 0 over OVERSHOOT_STOP_V.
#define BALANCE_CHARGE_KC_AMPS_PER_V    500.0f
#define BALANCE_CHARGE_DRAIN_MARGIN     0.8f    // hold at most this part of the drain current
#define BALANCE_OVERSHOOT_STOP_V        0.010f  // charger is stopped this far over the target
#define BALANCE_CHARGE_RAMP_AMPS        1.0f    // limit is at most this far above the current the charger gives now

///////////////////////////////////////////////////////////////////
// Compressed: one nibble per cell, 0xF = draining, 0x0 = not. 2 cells per byte, the first cell in the high nibble.
#define BALANCE_COMPRESSED_BYTES    ((NUMBER_OF_CELLS_SERIES + 1) / 2)

void Balance_Init(void);

// Call it often. Updates the drain state (the hysteresis memory is in here).
// Everything goes off if balancing is not allowed or any cell voltage is NaN.
void Balance_Update(const float * const cellVolts, const bool allowBalance);

// The current drain state, true = draining, NUMBER_OF_CELLS_SERIES values.
void Balance_GetDrain(bool * const drain);

size_t Balance_Compress(uint8_t * const buf, const size_t cap);

// Charge current change the cells allow, A per call: negative = lower the current, positive = it may go up
// (at most one ramp step). chargerAmps = what the charger gives now. A NaN input gives the biggest drop (no charging).
float Balance_GetCurrentStep_A(const float maxCellVolt, const float chargerAmps);

#endif /* PHANTOM_DRIVERS_INCLUDE_BALANCE_H_ */
