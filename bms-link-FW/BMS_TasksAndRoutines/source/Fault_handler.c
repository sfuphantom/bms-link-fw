/*
 * Fault_handler.c
 */
#include <string.h>
#include <math.h>
#include "Fault_handler.h"
#include "PhantomAlgorithms.h"
#include "PhantomTimers.h"

#include "IMD_hardware.h"
#include "SlaveCommunication_Hardware.h"

#warning FAULT_DEBOUNCE_TICK (time with no fault present before the state goes to GONE) is a guess, set the real value.
#define FAULT_DEBOUNCE_TICK MS_TO_TICKS(1000)

// Map these to interrupt disable / enable if faults are raised from interrupts AND the main loop.
#ifndef FAULT_LOCK
#define FAULT_LOCK()        ((void)0)
#define FAULT_UNLOCK()      ((void)0)
#endif

// compile error if the fault data grows past what one CAN frame holds
typedef char FaultData_must_fit_8_bytes[(sizeof(BMSFaultsData_t) <= FAULT_CAN_BYTES) ? 1 : -1];

#define SLAVE_FAULT_MASK    ((uint16_t)MASK_LOW_BITS(NUM_SLAVE_FAULTS))

static BMSFaultsData_t Faults = {0u, 0u, 0x40, FIRST_FAULT_NONE, 0u};   // latched
static uint16_t     bmsPresent;         // conditions that were present at the last report
static uint16_t     slavePresent;
static FaultState_t state = FAULT_STATE_NONE;
static Timeout_t    debounce;
static bool         clearRequested;
static bool         canPending;         // the faults changed since the CAN frame was last sent

//----------------------------------------------------------------------------------------------------
// Fault data -> bytes. Always big endian on the wire, so a different processor changes nothing.
static void Pack(const BMSFaultsData_t* const f, uint8_t* const out){
    memset(out, 0, FAULT_CAN_BYTES);
    write_u16_BE(&out[0], f->Slave_Faults);
    write_u16_BE(&out[2], f->BMS_Faults);
    out[4] = f->IMDState;
    out[5] = f->FirstFault;
    out[6] = f->TripCount;
}

BMSFaultsData_t Fault_Get(void){
    FAULT_LOCK();
    const BMSFaultsData_t copy = Faults;
    FAULT_UNLOCK();
    return copy;
}

bool Fault_GetCANFrame(uint8_t * const frame){
    const BMSFaultsData_t copy = Fault_Get();
    Pack(&copy, frame);
    return canPending;
}

void Fault_CANFrameSent(void){
    canPending = false;
}

bool Fault_Any(void){
    return (Faults.BMS_Faults != 0u) || (Faults.Slave_Faults != 0u);
}
FaultState_t Fault_GetState(void){ return state; }
uint16_t Fault_GetBMSFlags(void){   return Faults.BMS_Faults; }
uint16_t Fault_GetSlaveFlags(void){ return Faults.Slave_Faults; }

//----------------------------------------------------------------------------------------------------
// Latches the bits and remembers which fault came first. Returns the bits that were not latched before.
static uint16_t latch(uint16_t* const flags, const uint16_t mask, const uint8_t source){
    FAULT_LOCK();
    const uint16_t fresh = mask & (uint16_t)~(*flags);

    if (fresh != 0u){
        if (!Fault_Any()){
            Faults.FirstFault = source;
        }
        if (Faults.TripCount < UINT8_MAX){
            Faults.TripCount++;
        }
        *flags |= fresh;
        canPending = true;
    }
    FAULT_UNLOCK();
    return fresh;
}

static uint8_t lowestBit(const uint16_t mask){
    uint8_t bit = 0u;
    while (((mask >> bit) & 1u) == 0u){
        bit++;
    }
    return bit;     // mask must not be 0
}

static void latchBMS(const BMS_Faults fault){
    (void)latch(&Faults.BMS_Faults, (uint16_t)BIT(fault), (uint8_t)fault);
}

void Fault_RaiseBMS(const BMS_Faults fault){
    if (fault < NUM_BMS_FAULTS){
        latchBMS(fault);
    }
}

void Fault_ReportBMS(const BMS_Faults fault, const bool present){
    if (fault >= NUM_BMS_FAULTS){
        return;
    }
    FAULT_LOCK();
    if (present){ BIT_SET(bmsPresent, fault); } else { BIT_CLEAR(bmsPresent, fault); }
    FAULT_UNLOCK();

    if (present){
        latchBMS(fault);
    }
}

void Fault_ReportSlaveMask(const uint16_t present){
    const uint16_t valid = present & SLAVE_FAULT_MASK;

    FAULT_LOCK();
    slavePresent = valid;
    FAULT_UNLOCK();

    if (valid == 0u){
        return;
    }
    (void)latch(&Faults.Slave_Faults, valid, FIRST_FAULT_SLAVE_BIT | lowestBit(valid));
}

void Fault_SetIMDState(const float isolation, const IMDStateEnum imdState){
    const uint8_t compress_iso   = (((uint8_t) roundf(isolation/100*8)) & 0xF) | (isolation>100 ? 0x8 : 0x0);
    const uint8_t compress_state = ((uint8_t) imdState) & 0xF;

    const uint8_t compressed = (uint8_t)(compress_iso<<4 | compress_state);

    FAULT_LOCK();
    if (compressed != Faults.IMDState){
        Faults.IMDState = compressed;
        canPending = true;
    }
    FAULT_UNLOCK();
}

//----------------------------------------------------------------------------------------------------
static void clearLatched(void){
    FAULT_LOCK();
    Faults.Slave_Faults = 0u;
    Faults.BMS_Faults   = 0u;
    Faults.FirstFault   = FIRST_FAULT_NONE;
    Faults.TripCount    = 0u;
    canPending = true;
    FAULT_UNLOCK();
}

void Fault_RequestClear(void){
    clearRequested = true;
}

void Fault_Update(void){
    FAULT_LOCK();
    const bool present = (bmsPresent | slavePresent) != 0u;
    FAULT_UNLOCK();

    switch (state){
        case FAULT_STATE_NONE:
            if (Fault_Any()){ state = FAULT_STATE_ACTIVE; }
            break;

        case FAULT_STATE_ACTIVE:
            if (!present){
                timeout_start(&debounce, FAULT_DEBOUNCE_TICK);
                state = FAULT_STATE_DEBOUNCE;
            }
            break;

        case FAULT_STATE_DEBOUNCE:
            if (present){                           state = FAULT_STATE_ACTIVE; }
            else if (timeout_expired(&debounce)){   state = FAULT_STATE_GONE; }
            break;

        case FAULT_STATE_GONE:
            if (present){                           state = FAULT_STATE_ACTIVE; }
            else if (clearRequested){               state = FAULT_STATE_CLEAR_COMMANDED; }
            break;

        case FAULT_STATE_CLEAR_COMMANDED:
            if (present){
                state = FAULT_STATE_ACTIVE;         // came back before the clear ran, keep it latched
            } else {
                clearLatched();
                state = FAULT_STATE_NONE;
            }
            break;

        default:
            state = FAULT_STATE_ACTIVE;             // corrupted value: fail safe
            break;
    }
    clearRequested = false;                         // a request only counts for the Fault_Update() right after it
}

void Fault_Reset(void){
    clearLatched();
    FAULT_LOCK();
    bmsPresent     = 0u;
    slavePresent   = 0u;
    FAULT_UNLOCK();
    timeout_cancel(&debounce);
    clearRequested = false;
    state          = FAULT_STATE_NONE;
}

//----------------------------------------------------------------------------------------------------
// Fault types
#define OV_BMS_FAULTS        (BIT(CELL_OVERVOLT_FLAG))
#define UV_BMS_FAULTS        (BIT(CELL_UNDERVOLT_FLAG))
#define COMM_BMS_FAULTS      (BIT(CHARGER_COMMS_FAULT) | BIT(BAD_SLAVE_CONNECTION_FLAG))
#define OVERTEMP_BMS_FAULTS  (BIT(OVERTEMP_FLAG))
#define UNDERTEMP_BMS_FAULTS (BIT(UNDERTEMP_FLAG))

#define OV_SLAVE_FAULTS        (BIT(BAD_OV_flags))
#define UV_SLAVE_FAULTS        (BIT(BAD_UV_flags))
#define OVERTEMP_SLAVE_FAULTS  (BIT(BAD_TEMP_flags))

uint8_t Fault_GetTypes(void){
    const BMSFaultsData_t f = Fault_Get();
    uint8_t types = 0u;

    if ((f.BMS_Faults | f.Slave_Faults) != 0u){                          types |= FAULT_TYPE_GENERAL; }
    if ((f.BMS_Faults & OV_BMS_FAULTS)  || (f.Slave_Faults & OV_SLAVE_FAULTS)){       types |= FAULT_TYPE_OV; }
    if ((f.BMS_Faults & UV_BMS_FAULTS)  || (f.Slave_Faults & UV_SLAVE_FAULTS)){       types |= FAULT_TYPE_UV; }
    if ((f.BMS_Faults & COMM_BMS_FAULTS) != 0u){                         types |= FAULT_TYPE_COMM; }
    if ((f.BMS_Faults & OVERTEMP_BMS_FAULTS) || (f.Slave_Faults & OVERTEMP_SLAVE_FAULTS)){ types |= FAULT_TYPE_OVERTEMP; }
    if ((f.BMS_Faults & UNDERTEMP_BMS_FAULTS) != 0u){                    types |= FAULT_TYPE_UNDERTEMP; }
    return types;
}

bool Fault_IsGeneral(void){   return (Fault_GetTypes() & FAULT_TYPE_GENERAL)   != 0u; }
bool Fault_IsOV(void){        return (Fault_GetTypes() & FAULT_TYPE_OV)        != 0u; }
bool Fault_IsUV(void){        return (Fault_GetTypes() & FAULT_TYPE_UV)        != 0u; }
bool Fault_IsComm(void){      return (Fault_GetTypes() & FAULT_TYPE_COMM)      != 0u; }
bool Fault_IsOverTemp(void){  return (Fault_GetTypes() & FAULT_TYPE_OVERTEMP)  != 0u; }
bool Fault_IsUnderTemp(void){ return (Fault_GetTypes() & FAULT_TYPE_UNDERTEMP) != 0u; }

size_t Fault_CompressFlags(uint8_t * const buf, const size_t cap){
    if (cap < FAULT_FLAGS_COMPRESSED_BYTES){
        return 0;
    }
    write_u16_BE(buf, Fault_GetBMSFlags());
    return FAULT_FLAGS_COMPRESSED_BYTES;
}

//----------------------------------------------------------------------------------------------------
void Debug_GIO_Notification(void){
    Fault_RaiseBMS(DEBUG_FLAG);
}

void Fault_Init(void){
    Fault_Reset();
}
