/*
 * SlaveState.h - owns the slave config and status registers.
 * The only place that writes the config, and so the only place that writes DCC (the balance switches).
 */
#ifndef PHANTOM_DRIVERS_INCLUDE_SLAVESTATE_H_
#define PHANTOM_DRIVERS_INCLUDE_SLAVESTATE_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "SlaveCommunication_Hardware.h"
#include "SlaveCommunication_Drivers.h"

// 1 = the GPIOs are used as analog inputs (thermistors): the 2nd reference is then not measured
// by the status check and not checked. Can be set from the build flags.
#ifndef USE_ANILOG_GPIO
#define USE_ANILOG_GPIO     0
#endif

#define SLAVE_STATE_COMPRESSED_BYTES    (NUMBER_OF_STAT_BYTES_SLAVES)       // the raw status of every chip

void          SlaveState_Init(void);                    // data only, no communication
SlaveStatus_t SlaveState_InitConfig(void);              // default config, written and read back. After initLink()

// drain[i] = discharge cell i (i = 0 .. count-1, count <= all the cells of the chips). The rest is switched off.
// Writes the config to the chips.
SlaveStatus_t SlaveState_WriteDCC(const bool * const drain, const size_t count);

// Measures and reads the status, then returns the faults of all chips together:
// bit n = Slave_Faults n. Nothing is written to *faults if it fails.
SlaveStatus_t SlaveState_Check(uint16_t * const faults);

void SlaveState_GetSC(float * const SC);                // NUMBER_OF_SLAVE_BOARDS_TOTAL values, NAN until read
void SlaveState_GetBoardTempC(float * const BoardTempC);
size_t         SlaveState_Compress(uint8_t * const buf, const size_t cap);   // the raw status, SLAVE_STATE_COMPRESSED_BYTES

#endif /* PHANTOM_DRIVERS_INCLUDE_SLAVESTATE_H_ */
