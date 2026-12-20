/*
 * Resistance.h - owns the cell and pack internal resistance (ohm).
 * The measurement sequence is stateful (it needs the charger and balancing), so it is
 * MeasureResistance_Routine in BMS_Routines.c, which calls Resistance_Set with the result.
 */
#ifndef PHANTOM_DRIVERS_INCLUDE_RESISTANCE_H_
#define PHANTOM_DRIVERS_INCLUDE_RESISTANCE_H_

#include "Phantom_samples.h"

// Compressed: uint16, value * SCALE_RES. Keep the scale the same in uart_receiver.py
#define SCALE_RES               10000.0f
#define CELL_RESISTANCE_COMPRESSED_BYTES   (sizeof(uint16_t) * NUMBER_OF_CELLS_SERIES)
#define PACK_RESISTANCE_COMPRESSED_BYTES   (sizeof(uint16_t))

void    Resistance_Init(void);
void    Resistance_Set(const float * const cellRes, const float packRes);

void    Resistance_GetCells(float * const out);     // NUMBER_OF_CELLS_SERIES values
float   Resistance_GetPack(void);
ticks_t Resistance_GetCellsTicks(void);
ticks_t Resistance_GetPackTicks(void);
size_t  Resistance_CompressCells(uint8_t * const buf, const size_t cap);
size_t  Resistance_CompressPack(uint8_t * const buf, const size_t cap);

#endif /* PHANTOM_DRIVERS_INCLUDE_RESISTANCE_H_ */
