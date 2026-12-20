/*
 * Fault_handler.h - owns all fault data and the fault state machine.
 * It does NOT drive any output (fault line, charger, fans, CAN ...). Every output routine reads
 * Fault_Any() / the fault types below and has its own fault mode.
 *
 * Routines only DETECT. BMS_Routines reports what they found:
 *   Fault_ReportBMS(fault, present)   a condition that can come and go (call it every time it was checked)
 *   Fault_ReportSlaveMask(present)    same for the slave faults, bit n = Slave_Faults n
 *   Fault_RaiseBMS(fault)             a one-shot event (interrupts)
 * The first time a fault is seen it is latched, and stays latched until it is cleared.
 *
 * State machine, run by Fault_Update():
 *   NONE ---latched---> ACTIVE ---nothing present---> DEBOUNCE ---FAULT_DEBOUNCE_TICK passed---> GONE
 *   DEBOUNCE/GONE ---a fault is present again---> ACTIVE
 *   GONE ---Fault_RequestClear()---> CLEAR_COMMANDED ---next Fault_Update()---> NONE (everything cleared)
 * A clear request in any other state is dropped.
 */
#ifndef PHANTOM_DRIVERS_INCLUDE_FAULT_HANDLER_H_
#define PHANTOM_DRIVERS_INCLUDE_FAULT_HANDLER_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "SlaveCommunication_Hardware.h"
#include "IMD_hardware.h"

//--------------------------------------------------------------------------
// Each value is a bit number in the matching fault word. Add new faults before the COUNT.

typedef enum {
    DEBUG_FLAG, BAD_HV_VOLT_FLAG, CHARGER_COMMS_FAULT, BAD_SLAVE_CONNECTION_FLAG,
    CELL_OVERVOLT_FLAG, CELL_UNDERVOLT_FLAG, OVERTEMP_FLAG, UNDERTEMP_FLAG,
    IMD_FAULT_FLAG, CONTACTOR_FAULT_FLAG, EXTERNAL_FAULT_FLAG, IMD_FAULT,
    NUM_BMS_FAULTS
} BMS_Faults;

typedef enum {
    FAULT_STATE_NONE = 0,       // nothing latched
    FAULT_STATE_ACTIVE,         // a fault is latched and at least one is still present
    FAULT_STATE_DEBOUNCE,       // nothing is present any more, waiting to be sure
    FAULT_STATE_GONE,           // condition gone for good, still latched, waiting for a clear command
    FAULT_STATE_CLEAR_COMMANDED // clear accepted, done by the next Fault_Update()
} FaultState_t;

//--------------------------------------------------------------------------
// What kind of fault is latched. A fault can be of several kinds, GENERAL is set for every fault.
// Cell and slave faults are counted together (CELL_OVERVOLT_FLAG and a slave BAD_OV_flags are both OV).
typedef enum {
    FAULT_TYPE_GENERAL   = (1u << 0),   // anything latched
    FAULT_TYPE_OV        = (1u << 1),   // over voltage
    FAULT_TYPE_UV        = (1u << 2),   // under voltage
    FAULT_TYPE_COMM      = (1u << 3),   // slave or charger communication
    FAULT_TYPE_OVERTEMP  = (1u << 4),
    FAULT_TYPE_UNDERTEMP = (1u << 5)
} FaultType_t;

//--------------------------------------------------------------------------
// Everything about the faults, 8 bytes max (checked at compile time in the .c)
// FirstFault: FIRST_FAULT_NONE, a BMS_Faults value, or FIRST_FAULT_SLAVE_BIT | a Slave_Faults value
// TripCount:  how many faults were newly latched since the last clear (stops at 255)
#define FIRST_FAULT_NONE        0xFFu
#define FIRST_FAULT_SLAVE_BIT   0x80u

typedef struct {
    uint16_t Slave_Faults;      // latched
    uint16_t BMS_Faults;        // latched
    uint8_t  IMDState;          // compressed isolation (high nibble) + IMDStateEnum (low nibble), last IMD reading
    uint8_t  FirstFault;
    uint8_t  TripCount;
} BMSFaultsData_t;

//--------------------------------------------------------------------------
#define FAULT_CAN_BYTES                 8
#define FAULT_FLAGS_COMPRESSED_BYTES    (sizeof(uint16_t))      // the latched BMS_Faults word

void Fault_Init(void);
void Fault_Reset(void);         // hard reset: clears everything, state NONE. For (re)starting the system, not for operation
void Fault_Update(void);        // runs the state machine, call it regularly

void Fault_ReportBMS(const BMS_Faults fault, const bool present);
void Fault_ReportSlaveMask(const uint16_t present);
void Fault_RaiseBMS(const BMS_Faults fault);
void Fault_SetIMDState(const float isolation, const IMDStateEnum state);

void Fault_RequestClear(void);

bool            Fault_Any(void);                // anything latched
FaultState_t    Fault_GetState(void);
uint16_t        Fault_GetBMSFlags(void);
uint16_t        Fault_GetSlaveFlags(void);
BMSFaultsData_t Fault_Get(void);                // copy, safe to read while interrupts raise faults

// The kind of the latched faults: FaultType_t bits, 0 = no fault
uint8_t Fault_GetTypes(void);
bool    Fault_IsGeneral(void);                  // any fault
bool    Fault_IsOV(void);
bool    Fault_IsUV(void);
bool    Fault_IsComm(void);
bool    Fault_IsOverTemp(void);
bool    Fault_IsUnderTemp(void);

// CAN frame with the faults, for the output routine that sends it.
// Fault_GetCANFrame fills frame (FAULT_CAN_BYTES) and returns true if something changed since the last Fault_CANFrameSent().
bool Fault_GetCANFrame(uint8_t * const frame);
void Fault_CANFrameSent(void);

size_t Fault_CompressFlags(uint8_t * const buf, const size_t cap);     // FAULT_FLAGS_COMPRESSED_BYTES

// GIO interrupt callback
void Debug_GIO_Notification(void);

#endif /* PHANTOM_DRIVERS_INCLUDE_FAULT_HANDLER_H_ */
