/*
 * CellTemp.h - owns the thermistor temperatures (one value per sensor).
 */
#ifndef PHANTOM_DRIVERS_INCLUDE_CELLTEMP_H_
#define PHANTOM_DRIVERS_INCLUDE_CELLTEMP_H_

#include <stdbool.h>
#include "Phantom_samples.h"

// Compressed: int16 per thermistor, degC * SCALE_TEMP. Keep the scale the same in uart_receiver.py
#define SCALE_TEMP                      100.0f
#define CELL_TEMP_COMPRESSED_BYTES      (sizeof(int16_t) * NUMBER_OF_THERMISTORS_TOTAL)

void    CellTemp_Init(void);
bool    CellTemp_Measure(void);         // PLACEHOLDER: always false, the sample stays NAN

void    CellTemp_Get(float * const out);        // NUMBER_OF_THERMISTORS_TOTAL values
ticks_t CellTemp_GetTicks(void);
float   CellTemp_GetMax(void);
float   CellTemp_GetMin(void);
size_t  CellTemp_Compress(uint8_t * const buf, const size_t cap);       // CELL_TEMP_COMPRESSED_BYTES, 0 if cap is too small

// Charge current change the temperatures allow, in A per call: negative = lower the current, positive = it may go up.
// NAN = no opinion (no temperature yet).
float   CellTemp_GetCurrentStep_A(void);

#endif /* PHANTOM_DRIVERS_INCLUDE_CELLTEMP_H_ */
