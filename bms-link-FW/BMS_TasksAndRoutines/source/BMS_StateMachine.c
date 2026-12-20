/*
 * BMS_StateMachine.c
 */
#include "BMS_StateMachine.h"

static BMSState_t bmsState = BMS_INIT;

void BMS_StateMachine_Init(void){
#warning BMS_StateMachine_Init boots into BMS_CHARGING (as the old code did) instead of BMS_INIT, so balancing can run while TASK_BMS_STATE is disabled. Every power-on looks like charging.
    bmsState = BMS_CHARGING;
}

BMSState_t BMS_GetState(void){
    return bmsState;
}
bool BMS_IsCharging(void){
    return bmsState == BMS_CHARGING;
}

#warning BMS_StateMachine_Update is a TODO skeleton - review every case before relying on it on real hardware.
void BMS_StateMachine_Update(const BMS_StateInputs_t * const in){
    BMSState_t next = bmsState;

    // Any fault source wins over every state. Leaving BMS_FAULT needs the fault handler to be clear.
    if(in->hasFault || in->vcuFault){
        bmsState = BMS_FAULT;
        return;
    }

    switch(bmsState){
        case BMS_INIT:
            // TODO: self-test (slave comms, IMD reading, cell voltages sane, contactors open) before BMS_IDLE
            next = BMS_IDLE;
            break;

        case BMS_IDLE:
            if(in->shouldCharge)  { next = BMS_CHARGING; }
            else if(in->runBMS)   { next = BMS_PRECHARGE; }
            // TODO: idle timeout -> BMS_SLEEPING
            break;

        case BMS_PRECHARGE:
#warning BMS_PRECHARGE has no exit transition.
            // TODO: close precharge, wait for the bus voltage, close main (Contactors_SetState), go to BMS_RUNNING.
            //       Needs a timeout to a contactor fault.
            break;

        case BMS_RUNNING:
            // TODO: low voltage cutoff
            if(!in->runBMS){ next = BMS_IDLE; }
            break;

        case BMS_CHARGING:
            // TODO: use Charger_GetState() and go to BMS_DONE_CHARGING when it is done
            if(!in->shouldCharge){ next = BMS_IDLE; }
            break;

        case BMS_DONE_CHARGING:
#warning BMS_DONE_CHARGING has no exit transition.
            // TODO: back to BMS_IDLE when the charger is unplugged
            break;

        case BMS_LOW_VOLTAGE_CUTOFF:
#warning Nothing transitions INTO BMS_LOW_VOLTAGE_CUTOFF, it is unreachable.
            if(in->shouldCharge){ next = BMS_CHARGING; }
            break;

        case BMS_SLEEPING:
#warning Nothing transitions INTO BMS_SLEEPING, it is unreachable.
            if(in->runBMS || in->shouldCharge){ next = BMS_IDLE; }
            break;

        case BMS_FAULT:
            next = BMS_INIT;        // no fault left (checked above): re-run the init checks instead of trusting it
            break;

        default:
            next = BMS_FAULT;       // corrupted value: fail safe
            break;
    }
    bmsState = next;
}

size_t BMS_StateMachine_Compress(uint8_t * const buf, const size_t cap){
    if(cap < BMS_STATE_COMPRESSED_BYTES){
        return 0;
    }
    buf[0] = (uint8_t)bmsState;
    return BMS_STATE_COMPRESSED_BYTES;
}