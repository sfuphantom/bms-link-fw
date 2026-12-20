/*
 * Current.h - owns the pack current sample. Positive = charging, negative = discharging.
 */
#ifndef PHANTOM_DRIVERS_INCLUDE_CURRENT_H_
#define PHANTOM_DRIVERS_INCLUDE_CURRENT_H_

#include <stdint.h>
#include <stdbool.h>
#include "Phantom_samples.h"

// 0 = estimate from charger / inverter / fan currents (current hardware)
// 1 = real pack current sensor (future). Can be set from the build flags.
#ifndef USE_CURRENT_SENSOR
#define USE_CURRENT_SENSOR      0
#endif

#if USE_CURRENT_SENSOR
float ReadCurrentSensor_A(void);        // TODO: write this (driver for the real sensor)
#endif

// Compressed: int16, amps * SCALE_CURRENT. Keep the scale the same in uart_receiver.py
#define SCALE_CURRENT                   10.0f
#define PACK_CURRENT_COMPRESSED_BYTES   (sizeof(int16_t))

void    Current_Init(void);
void    Current_Measure(void);          // stores a new sample
float   Current_Get(void);
ticks_t Current_GetTicks(void);
size_t  Current_Compress(uint8_t * const buf, const size_t cap);

#endif /* PHANTOM_DRIVERS_INCLUDE_CURRENT_H_ */
