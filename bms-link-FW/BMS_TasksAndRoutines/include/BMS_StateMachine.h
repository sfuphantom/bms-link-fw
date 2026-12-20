/*
 * BMS_StateMachine.h - owns the BMS state. Fault handling is NOT here, see Fault_handler.
 */
#ifndef PHANTOM_DRIVERS_INCLUDE_BMS_STATEMACHINE_H_
#define PHANTOM_DRIVERS_INCLUDE_BMS_STATEMACHINE_H_

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

typedef enum {
    BMS_INIT = 0,           // power-on self-test / hardware init, before anything is trusted
    BMS_IDLE,               // pack healthy, contactors open, waiting for a charge or run request
    BMS_PRECHARGE,          // precharge closed, ramping bus voltage before closing the main contactor
    BMS_RUNNING,            // main contactor closed, powering the load (discharging)
    BMS_CHARGING,           // charger connected and actively charging
    BMS_DONE_CHARGING,      // charge complete/balanced; charger still connected but idle
    BMS_LOW_VOLTAGE_CUTOFF, // discharge stopped at the cutoff - needs a charge
    BMS_SLEEPING,           // low-power sleep; wake periodically to check pack health
    BMS_FAULT               // a fault is active or waiting to be cleared - outputs disabled
} BMSState_t;

typedef struct {
    bool shouldCharge;
    bool runBMS;
    bool vcuFault;          // upstream system asks for a fault
    bool hasFault;          // Fault_Any()
    bool clearFault;        // someone asked to leave BMS_FAULT (the caller also asks the fault handler)
} BMS_StateInputs_t;

#define BMS_STATE_COMPRESSED_BYTES  (sizeof(uint8_t))       // the BMSState_t

void       BMS_StateMachine_Init(void);
void       BMS_StateMachine_Update(const BMS_StateInputs_t * const in);
BMSState_t BMS_GetState(void);
bool       BMS_IsCharging(void);
size_t     BMS_StateMachine_Compress(uint8_t * const buf, const size_t cap);

#endif /* PHANTOM_DRIVERS_INCLUDE_BMS_STATEMACHINE_H_ */
