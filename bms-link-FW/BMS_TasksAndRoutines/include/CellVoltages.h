/*
 * CellVoltages.h - owns the cell voltage sample. Cell i is chip i / CELLS_PER_SLAVE_BOARD, channel i % CELLS_PER_SLAVE_BOARD.
 */
#ifndef PHANTOM_DRIVERS_INCLUDE_CELLVOLTAGES_H_
#define PHANTOM_DRIVERS_INCLUDE_CELLVOLTAGES_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "Phantom_samples.h"
#include "SlaveCommunication_Hardware.h"
#include "SlaveCommunication_drivers.h"

// Compressed: uint16 per cell, value * SCALE_CELL_VOLT. Keep the scale the same in uart_receiver.py
#define SCALE_CELL_VOLT                 10000.0f
#define CELL_VOLTAGE_COMPRESSED_BYTES   (sizeof(uint16_t) * NUMBER_OF_CELLS_SERIES)

void          CellVoltages_Init(void);
SlaveStatus_t CellVoltages_Measure(void);                       // measures and stores a new sample, the old one stays if it fails

void    CellVoltages_Get(float * const out);                    // NUMBER_OF_CELLS_SERIES values
ticks_t CellVoltages_GetTicks(void);
float   CellVoltages_GetMax(void);
float   CellVoltages_GetMin(void);
float   CellVoltages_GetAvg(void);
size_t  CellVoltages_Compress(uint8_t * const buf, const size_t cap);     // CELL_VOLTAGE_COMPRESSED_BYTES, 0 if cap is too small

// Limits are the ones the slave chips are configured with. NaN cells never count as over / under.
void    CellVoltages_Check(bool * const over, bool * const under);

#endif /* PHANTOM_DRIVERS_INCLUDE_CELLVOLTAGES_H_ */
