/*
 * BMS_Routines.h
 *
 * Orchestration layer. The logic of each routine lives in the module that owns the data
 * (CellVoltages, Balance, SlaveState, BatteryVoltage, IMD, ...). The routines here
 *   1. gather the inputs, 2. call the module, 3. apply the output (hardware, other modules),
 *   4. report faults to Fault_handler.
 *
 * A routine is one attempt at a job. It returns what happened, the task layer (BMS_Tasks.c)
 * decides what to do about it (retry, count, raise the fault).
 *
 * step: owned by the task, starts at 0. A routine that needs several calls (non-blocking wait) writes
 * where it exited into *step and picks up from there on the next call. The task sets it back to 0
 * after any result except ROUTINE_WAITING and ROUTINE_INCOMPLETE. Routines that do not need it: (void)step;
 */
#ifndef PHANTOM_DRIVERS_INCLUDE_BMS_ROUTINES_H_
#define PHANTOM_DRIVERS_INCLUDE_BMS_ROUTINES_H_

#include <stdint.h>
#include <stdbool.h>

// Fails in a row before the task raises its fault
#ifndef ROUTINES_NUMBER_OF_FAILS_ALLOWED
#define ROUTINES_NUMBER_OF_FAILS_ALLOWED    3
#endif

//---------------------------------------------------------------------------------------------------------
// Keep the groups in this order: ROUTINE_IS_FAIL() is everything from ROUTINE_FAIL_TIMEOUT on.
typedef enum {
    //-----------------------------------------------------------------------------------------------------
    // routine ok / still going return values >>
    ROUTINE_OK = 0,             // worked, finished
    ROUTINE_INCOMPLETE,         // not finished, not an error. Run again at the normal period (step keeps the position)
    ROUTINE_WAITING,            // non-blocking wait in progress. Run again on the next pass, the period is ignored

    //-----------------------------------------------------------------------------------------------------
    // routine skipped return values (not an error, try again at the next period) >>
    ROUTINE_SKIPPED,            // nothing to do
    ROUTINE_SKIPPED_BUSY,       // port / ADC / SPI / CAN in use by someone else
    ROUTINE_SKIPPED_INPUT,      // the input is bad right now, try again later

    //-----------------------------------------------------------------------------------------------------
    // routine fail return values >>
    ROUTINE_FAIL_TIMEOUT,       // waited too long
    ROUTINE_FAIL_COMM,          // SPI / CAN / slave did not answer correctly
    ROUTINE_FAIL_BAD_VALUE,     // answered, but the value or the start conditions are wrong
    ROUTINE_FAIL_INPUT,         // something about the input caused an error / fault / shutdown condition
    ROUTINE_FAIL_INTERRUPT,     // an interrupt got in the way
    ROUTINE_FAIL_FAULT          // a fault is already active, not counted as a task error
} RoutineResult_t;

#define ROUTINE_IS_FAIL(result)     ((result) >= ROUTINE_FAIL_TIMEOUT)

typedef uint8_t RoutineStep_t;
typedef RoutineResult_t (*RoutineFunc_t)(RoutineStep_t * const step);

//---------------------------------------------------------------------------------------------------------
void BMS_Routines_Init(void);       // data of every module -> NAN / safe defaults, charger and fault handler. Once, after CAN is up
void BMS_Routines_Restart(void);    // fans, faults cleared, slave link and config. Also used to recover

//---------------------------------------------------------------------------------------------------------
RoutineResult_t MeasureCellVoltage_Routine(RoutineStep_t * const step);
// Output routines. Each one has a fault mode: with a fault latched they go to their safe output.
RoutineResult_t UpdateFaultOutputs_Routine(RoutineStep_t * const step);   // fault line low while a fault is latched, sends the fault CAN frame
RoutineResult_t SetBalanceRate_Routine(RoutineStep_t * const step);       // fault: all drains off
RoutineResult_t CheckSlaveFlags_Routine(RoutineStep_t * const step);
RoutineResult_t MeasurePackVoltage_Routine(RoutineStep_t * const step);
RoutineResult_t MonitorIMD_Routine(RoutineStep_t * const step);
RoutineResult_t MonitorCellTemp_Routine(RoutineStep_t * const step);      // placeholder
RoutineResult_t EstimateSOC_Routine(RoutineStep_t * const step);          // placeholder
RoutineResult_t MeasureResistance_Routine(RoutineStep_t * const step);    // placeholder, pseudo code in the .c
RoutineResult_t SendChargerControls_Routine(RoutineStep_t * const step);  // fault: charger fault state (output off)
RoutineResult_t UpdateFans_Routine(RoutineStep_t * const step);           // fault: fans high
RoutineResult_t UpdateBMSState_Routine(RoutineStep_t * const step);       // skeleton, its task is disabled. fault: contactors open
RoutineResult_t KeepSlavesAwake_Routine(RoutineStep_t * const step);
RoutineResult_t SendLog_Routine(RoutineStep_t * const step);              // compresses every module and sends one log frame
RoutineResult_t Debug_Routine(RoutineStep_t * const step);                // toggles GIO_DEBUG_PIN, put your own probes here

#endif /* PHANTOM_DRIVERS_INCLUDE_BMS_ROUTINES_H_ */
