/*
 * SOC.h - owns the cell and pack state of charge (percent).
 */
#ifndef PHANTOM_DRIVERS_INCLUDE_SOC_H_
#define PHANTOM_DRIVERS_INCLUDE_SOC_H_

#include <stdbool.h>
#include "Phantom_samples.h"

// Compressed: uint16, value * SCALE_SOC. Keep the scale the same in uart_receiver.py
#define SCALE_SOC               100.0f
#define CELL_SOC_COMPRESSED_BYTES   (sizeof(uint16_t) * NUMBER_OF_CELLS_SERIES)
#define PACK_SOC_COMPRESSED_BYTES   (sizeof(uint16_t))

void    SOC_Init(void);
bool    SOC_Estimate(void);                     // PLACEHOLDER: always false, nothing is estimated yet
void    SOC_Set(const float * const cellSOC, const float packSOC);

void    SOC_GetCells(float * const out);        // NUMBER_OF_CELLS_SERIES values
float   SOC_GetPack(void);
ticks_t SOC_GetCellsTicks(void);
ticks_t SOC_GetPackTicks(void);
size_t  SOC_CompressCells(uint8_t * const buf, const size_t cap);
size_t  SOC_CompressPack(uint8_t * const buf, const size_t cap);

#endif /* PHANTOM_DRIVERS_INCLUDE_SOC_H_ */
