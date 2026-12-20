/*
 * LogData.h
 *
 *  Data the MCU collected. One MSG_DATA frame with every enabled section.
 *  Every frame carries the "now" tick, the Python side uses it as the time of the row.
 *
 *  LogData does not read any module. The caller (SendLog_Routine in BMS_Routines) lets every module
 *  compress its own data into LogInputs_t, the sizes come from the *_COMPRESSED_BYTES of the modules.
 */

#ifndef PHANTOM_DRIVERS_INCLUDE_LOGDATA_H_
#define PHANTOM_DRIVERS_INCLUDE_LOGDATA_H_

#include <stdint.h>
#include <stdbool.h>

#include "LogHelpers.h"

// only for the *_COMPRESSED_BYTES sizes
#include "CellVoltages.h"
#include "CellTemp.h"
#include "Resistance.h"
#include "SOC.h"
#include "BatteryVoltage.h"
#include "Current.h"
#include "IMD.h"
#include "Charger.h"
#include "SlaveState.h"
#include "Fans.h"
#include "Balance.h"
#include "BMS_StateMachine.h"
#include "Contactors.h"
#include "Fault_handler.h"

#define SERIAL_SECTION_MAX  1024          // biggest data section, in bytes

// One block of data inside MSG_DATA. Same numbers in uart_receiver.py (SecId).
typedef enum {
    SEC_CELL_VOLT = 1,
    SEC_CELL_TEMP,
    SEC_CELL_RES,
    SEC_CELL_SOC,
    SEC_PACK,
    SEC_IMD,
    SEC_CHARGER,
    SEC_SLAVE_STATE,
    SEC_FANS,
    SEC_PWM,
    SEC_BMS_STATE
} SectionId_t;

// The compressed data of every module. Each member is filled by the Compress function of its module.
typedef struct {
    uint8_t cellVolt[CELL_VOLTAGE_COMPRESSED_BYTES];
    uint8_t cellTemp[CELL_TEMP_COMPRESSED_BYTES];
    uint8_t cellRes[CELL_RESISTANCE_COMPRESSED_BYTES];
    uint8_t cellSOC[CELL_SOC_COMPRESSED_BYTES];

    uint8_t packVolt[PACK_VOLTAGE_COMPRESSED_BYTES];        // the four of SEC_PACK, in this order
    uint8_t packCurrent[PACK_CURRENT_COMPRESSED_BYTES];
    uint8_t packSOC[PACK_SOC_COMPRESSED_BYTES];
    uint8_t packRes[PACK_RESISTANCE_COMPRESSED_BYTES];

    uint8_t imd[IMD_COMPRESSED_BYTES];
    uint8_t charger[CHARGER_COMPRESSED_BYTES];
    uint8_t slaveState[SLAVE_STATE_COMPRESSED_BYTES];
    uint8_t fans[FANS_COMPRESSED_BYTES];
    uint8_t balance[BALANCE_COMPRESSED_BYTES];              // SEC_PWM

    uint8_t bmsState[BMS_STATE_COMPRESSED_BYTES];           // the three of SEC_BMS_STATE, in this order
    uint8_t contactors[CONTACTORS_COMPRESSED_BYTES];
    uint8_t faultFlags[FAULT_FLAGS_COMPRESSED_BYTES];
} LogInputs_t;

typedef struct {
    uint32_t framesDropped;     // another send was in progress (ISR), the frame was thrown away
    uint32_t sizeMismatch;      // a section wrote another size than the len in its table
    uint8_t  badSection;        // the last section that did
} SerialStats_t;

// Sends one MSG_DATA with every enabled section, in the order of the sections[] table in the .c
void SendDataRoutine_Serial(const LogInputs_t * const in);
void Serial_EnableSection(const SectionId_t id, const bool enable);

const SerialStats_t * Serial_GetStats(void);

#endif /* PHANTOM_DRIVERS_INCLUDE_LOGDATA_H_ */
