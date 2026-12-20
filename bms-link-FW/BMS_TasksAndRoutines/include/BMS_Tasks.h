/*
 * BMS_Tasks.h
 *
 * Task periods live here, the task table itself is in BMS_Tasks.c.
 * Period 0 means "every pass of the main loop".
 */
#ifndef PHANTOM_DRIVERS_INCLUDE_BMS_TASKS_H_
#define PHANTOM_DRIVERS_INCLUDE_BMS_TASKS_H_

#include <stdint.h>
#include <stdbool.h>
#include "PhantomTimers.h"
#include "BMS_Routines.h"

//                                                              MIN, SEC, MS, US, TICK
#define CELL_VOLTAGE_MEASURE_TASK_PERIOD_TICK       (MAKE_TICK(0,  0,  50, 0, 0))
#define CELL_BALANCER_CONTROL_TASK_PERIOD_TICK      (MAKE_TICK(0,  0, 100, 0, 0))
#define SLAVE_FLAG_CHECK_TASK_PERIOD_TICK           (MAKE_TICK(0,  0,  50, 0, 0))
#define PACK_VOLTAGE_TASK_PERIOD_TICK               (MAKE_TICK(0,  0,  10, 0, 0))
#define SEND_CHARGER_CONTROL_TASK_PERIOD_TICK       (MAKE_TICK(0,  0, 100, 0, 0))
#define IMD_MONITOR_TASK_PERIOD_TICK                (MAKE_TICK(0,  0, 100, 0, 0))
#define CELL_TEMP_MONITOR_TASK_PERIOD_TICK          (MAKE_TICK(0,  0, 500, 0, 0))
#define KEEP_SLAVES_AWAKE_TASK_PERIOD_TICK          (MAKE_TICK(0,  0, 500, 0, 0))
#define SOC_ESTIMATE_TASK_PERIOD_TICK               (MAKE_TICK(0,  0, 100, 0, 0))
#define RESISTANCE_MEASURE_TASK_PERIOD_TICK         (MAKE_TICK(30, 0,   0, 0, 0))
#define BMS_STATE_TASK_PERIOD_TICK                  (MAKE_TICK(0,  0, 100, 0, 0))
#define FANS_TASK_PERIOD_TICK                       (MAKE_TICK(0,  1,   0, 0, 0))
#define LOG_TASK_PERIOD_TICK                        (MAKE_TICK(0,  0, 100, 0, 0))
#define FAULT_OUTPUT_TASK_PERIOD_TICK               0       // every loop
#define DEBUG_TASK_PERIOD_TICK                      0       // every loop

//---------------------------------------------------------------------------------------------------------
// The order here is the run order (the table in BMS_Tasks.c uses these as its indexes).
typedef enum {
    // inputs: measure and report faults
    TASK_CELL_VOLTAGE,
    TASK_SLAVE_FLAGS,
    TASK_PACK_VOLTAGE,
    TASK_IMD,
    TASK_CELL_TEMP,
    TASK_SOC,
    TASK_RESISTANCE,
    // outputs: they see the faults the inputs found in this same pass
    TASK_FAULT_OUTPUT,
    TASK_BALANCE,
    TASK_CHARGER_CONTROL,
    TASK_FANS,
    TASK_BMS_STATE,
    TASK_KEEP_SLAVES_AWAKE,
    TASK_LOG,
    TASK_DEBUG,                 // keep it last so it runs after everything else
    TASK_COUNT
} TaskID_t;

//---------------------------------------------------------------------------------------------------------
void init_BMS_system(void);
void restart_BMS_system(void);      // BMS_Routines_Restart() and task counters/timers
void Do_BMS_Tasks(void);            // call from the main loop

// Read / change
bool            BMSTask_IsEnabled(const TaskID_t id);
RoutineResult_t BMSTask_GetLastResult(const TaskID_t id);
uint8_t         BMSTask_GetErrorCount(const TaskID_t id);     // fails in a row, back to 0 on the next OK
TimingStats_t   BMSTask_GetStats(const TaskID_t id);          // run time in ticks, count = number of runs
void            BMSTask_SetEnable(const TaskID_t id, const bool enable);     // a bad id is ignored
//---------------------------------------------------------------------------------------------------------

#endif /* PHANTOM_DRIVERS_INCLUDE_BMS_TASKS_H_ */
