/*
 * BMS_Tasks.c - runs the routines of BMS_Routines.c on their periods and turns repeated fails into faults.
 */
//----------------------------------------------------------------------------------------------------
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "rti.h"
#include "spi.h"
#include "can.h"
#include "het.h"
#include "ecap.h"
#include "sys_vim.h"
#include "sys_core.h"
#include "system.h"
#include "sci.h"
#include "gio.h"

#include "PhantomAlgorithms.h"
#include "PhantomTimers.h"

#include "Fault_handler.h"
#include "BMS_Tasks.h"
#include "BMS_Routines.h"

//----------------------------------------------------------------------------------------------------
// Task table
//----------------------------------------------------------------------------------------------------
#define TASK_NO_FAULT   NUM_BMS_FAULTS      // for a task that should never raise a fault by itself

typedef struct {
    RoutineFunc_t   run;
    BMS_Faults      fault;          // reported while the task failed ROUTINES_NUMBER_OF_FAILS_ALLOWED times in a row
    bool            enable;         // initial value is chosen in the table
    uint8_t         errorCount;     // fails in a row
    RoutineStep_t   step;           // handed to the routine, where it exited last time (0 = start)
    RoutineResult_t lastResult;
    Periodic_t      timing;
    TimingStats_t   stats;
} Task_t;

#define TASK(fn, period, fault, enable)     { (fn), (fault), (enable), 0, 0, ROUTINE_OK, { (period), 0 }, {0} }

// To add a task: write a RoutineResult_t f(RoutineStep_t *step) in BMS_Routines.c, add an ID in BMS_Tasks.h,
// add its period, add a row here. The IDs give the run order.
static Task_t BMSTask[TASK_COUNT] = {
    // inputs
    [TASK_CELL_VOLTAGE]      = TASK(MeasureCellVoltage_Routine,  CELL_VOLTAGE_MEASURE_TASK_PERIOD_TICK,   BAD_SLAVE_CONNECTION_FLAG,  true),
    [TASK_SLAVE_FLAGS]       = TASK(CheckSlaveFlags_Routine,     SLAVE_FLAG_CHECK_TASK_PERIOD_TICK,       BAD_SLAVE_CONNECTION_FLAG,  true),
    [TASK_PACK_VOLTAGE]      = TASK(MeasurePackVoltage_Routine,  PACK_VOLTAGE_TASK_PERIOD_TICK,           BAD_HV_VOLT_FLAG,           true),
    [TASK_IMD]               = TASK(MonitorIMD_Routine,          IMD_MONITOR_TASK_PERIOD_TICK,            IMD_FAULT_FLAG,             true),
    [TASK_CELL_TEMP]         = TASK(MonitorCellTemp_Routine,     CELL_TEMP_MONITOR_TASK_PERIOD_TICK,      TASK_NO_FAULT,              true),
    [TASK_SOC]               = TASK(EstimateSOC_Routine,         SOC_ESTIMATE_TASK_PERIOD_TICK,           TASK_NO_FAULT,              false),
    [TASK_RESISTANCE]        = TASK(MeasureResistance_Routine,   RESISTANCE_MEASURE_TASK_PERIOD_TICK,     TASK_NO_FAULT,              false),
    // outputs, each has a fault mode
    [TASK_FAULT_OUTPUT]      = TASK(UpdateFaultOutputs_Routine,  FAULT_OUTPUT_TASK_PERIOD_TICK,           TASK_NO_FAULT,              true),
    [TASK_BALANCE]           = TASK(SetBalanceRate_Routine,      CELL_BALANCER_CONTROL_TASK_PERIOD_TICK,  BAD_SLAVE_CONNECTION_FLAG,  true),
    [TASK_CHARGER_CONTROL]   = TASK(SendChargerControls_Routine, SEND_CHARGER_CONTROL_TASK_PERIOD_TICK,   CHARGER_COMMS_FAULT,        true),
    [TASK_FANS]              = TASK(UpdateFans_Routine,          FANS_TASK_PERIOD_TICK,                   TASK_NO_FAULT,              true),
    [TASK_BMS_STATE]         = TASK(UpdateBMSState_Routine,      BMS_STATE_TASK_PERIOD_TICK,              TASK_NO_FAULT,              false),
    [TASK_KEEP_SLAVES_AWAKE] = TASK(KeepSlavesAwake_Routine,     KEEP_SLAVES_AWAKE_TASK_PERIOD_TICK,      BAD_SLAVE_CONNECTION_FLAG,  true),
    [TASK_LOG]               = TASK(SendLog_Routine,             LOG_TASK_PERIOD_TICK,                    TASK_NO_FAULT,              true),
    [TASK_DEBUG]             = TASK(Debug_Routine,               DEBUG_TASK_PERIOD_TICK,                  TASK_NO_FAULT,              false),
};

#warning IMD_FAULT_FLAG and IMD_FAULT both exist in BMS_Faults. Is that on purpose? Check which one the IMD task should raise.

static Task_t * getTask(const TaskID_t id)
{
    return ((unsigned)id < (unsigned)TASK_COUNT) ? &BMSTask[id] : NULL;
}

//----------------------------------------------------------------------------------------------------
// Running tasks
//----------------------------------------------------------------------------------------------------
static bool isDue(Task_t * const task)
{
    if (task->lastResult == ROUTINE_WAITING) { return true; }   // non-blocking routine, keep calling it
    if (task->timing.period == 0)            { return true; }   // handled here so periodic_due() never sees 0
    return periodic_due(&task->timing);
}

// Several tasks can share a fault (the slave ones): it is present while any of them is failing
static bool faultStreak(const BMS_Faults fault)
{
    for (size_t i = 0; i < ARRAY_LEN(BMSTask); i++) {
        if (BMSTask[i].fault == fault && BMSTask[i].errorCount >= ROUTINES_NUMBER_OF_FAILS_ALLOWED) {
            return true;
        }
    }
    return false;
}

static void recordResult(Task_t * const task)
{
    const RoutineResult_t result = task->lastResult;
    bool counted = false;

    if (result == ROUTINE_OK) {
        task->errorCount = 0;
        counted = true;
    }
    else if (ROUTINE_IS_FAIL(result) && result != ROUTINE_FAIL_FAULT) {
        if (task->errorCount < UINT8_MAX) { task->errorCount++; }
        counted = true;
    }
    // INCOMPLETE, WAITING, the SKIPPED_* and FAIL_FAULT do not change the error count

    if (counted && task->fault < NUM_BMS_FAULTS) {
        Fault_ReportBMS(task->fault, faultStreak(task->fault));
    }

    // Still in the middle of something: keep step. Anything else ends the sequence, so the next run starts at 0.
    if (result != ROUTINE_WAITING && result != ROUTINE_INCOMPLETE) {
        task->step = 0;
    }
}

static void do_Task_step(Task_t * const task){
    const ticks_t tic_ = timer_tic_tick();
    task->lastResult = task->run(&task->step);
    timingStats_add((&task->stats), timer_toc_tick(tic_));

    recordResult(task);
}

void Do_BMS_Tasks(void)
{
    for (size_t i = 0; i < ARRAY_LEN(BMSTask); i++) {
        Task_t * const task = &BMSTask[i];

        if (!task->enable || !isDue(task)) {
            continue;
        }
        do_Task_step(task);
    }
    Fault_Update();
}

//----------------------------------------------------------------------------------------------------
// Read / change a task
//----------------------------------------------------------------------------------------------------
bool BMSTask_IsEnabled(const TaskID_t id)
{
    const Task_t * const task = getTask(id);
    return (task != NULL) && task->enable;
}

RoutineResult_t BMSTask_GetLastResult(const TaskID_t id)
{
    const Task_t * const task = getTask(id);
    return (task != NULL) ? task->lastResult : ROUTINE_FAIL_BAD_VALUE;      // bad id
}

uint8_t BMSTask_GetErrorCount(const TaskID_t id)
{
    const Task_t * const task = getTask(id);
    return (task != NULL) ? task->errorCount : 0;
}

TimingStats_t BMSTask_GetStats(const TaskID_t id)
{
    static const TimingStats_t empty = {0};
    const Task_t * const task = getTask(id);
    return (task != NULL) ? task->stats : empty;
}

void BMSTask_SetEnable(const TaskID_t id, const bool enable)
{
    Task_t * const task = getTask(id);
    if (task == NULL) { return; }

    if (enable && !task->enable) {
        // starting fresh: forget a half finished sequence and restart the period
        task->step = 0;
        task->lastResult = ROUTINE_OK;
        periodic_init(&task->timing, task->timing.period);
    }
    task->enable = enable;
}

//----------------------------------------------------------------------------------------------------
static void initTasks(void)
{
    for (size_t i = 0; i < ARRAY_LEN(BMSTask); i++) {
        Task_t * const task = &BMSTask[i];

        task->errorCount = 0;
        task->step = 0;
        task->lastResult = ROUTINE_OK;
        periodic_init(&task->timing, task->timing.period);
        timingStats_reset(&task->stats);
    }
}

//----------------------------------------------------------------------------------------------------
// Init
//----------------------------------------------------------------------------------------------------
static void enableAllInterrupts(void)
{
    vimInit();
    _enable_IRQ();
    _enable_interrupt_();
}

void restart_BMS_system(void)
{
    BMS_Routines_Restart();
    initTasks();
}

void init_BMS_system(void)
{
    systemInit();

#warning Interrupts are on before the peripherals below are initialized (same as the old code). Move it to the end if an early interrupt can touch uninitialized data.
    enableAllInterrupts();

    spiInit();
    canInit();
    gioInit();
    hetInit();
    ecapInit();
    sciInit();

    rtiInit();
    initPhantomTimers();
    rtiStartCounter(rtiCOUNTER_BLOCK0);

    BMS_Routines_Init();    // module data, charger, fault handler (needs CAN)
    restart_BMS_system();
}
