/*
 * BMS_Routines.c - orchestration, see BMS_Routines.h
 */
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>

#include "BMS_Routines.h"
#include "PhantomAlgorithms.h"

#include "SlaveCommunication_Functions.h"
#include "SlaveState.h"
#include "CellVoltages.h"
#include "CellTemp.h"
#include "BatteryVoltage.h"
#include "Current.h"
#include "SOC.h"
#include "Resistance.h"
#include "Balance.h"
#include "IMD.h"
#include "Charger.h"
#include "Fans.h"
#include "Contactors.h"
#include "BMS_StateMachine.h"
#include "Fault_handler.h"
#include "GIO_helpers.h"
#include "Can_Helpers.h"
#include "LogData.h"

//----------------------------------------------------------------------------------------------------
// Init
//----------------------------------------------------------------------------------------------------
void BMS_Routines_Init(void)
{
    CellVoltages_Init();
    CellTemp_Init();
    BatteryVoltage_Init();
    Current_Init();
    SOC_Init();
    Resistance_Init();
    IMD_Init();
    Balance_Init();
    SlaveState_Init();
    Contactors_Init();
    BMS_StateMachine_Init();

    Charger_Init();
    Fault_Init();           // after CAN and the charger
}

void BMS_Routines_Restart(void)
{
    Fans_Init();
    Fault_Reset();
    if (initLink() == SLAVE_OK) {
        (void)SlaveState_InitConfig();
    }
}

//----------------------------------------------------------------------------------------------------
// Helpers: turn a driver answer into a RoutineResult_t
//----------------------------------------------------------------------------------------------------
// For drivers that only say true/false, the caller picks what a false means.
static RoutineResult_t fromBool(const bool ok, const RoutineResult_t failType)
{
    return ok ? ROUTINE_OK : failType;
}

#warning SlaveStatus_t is defined in a header I was not given. Only OK, PEC, MISMATCH, ASLEEP, NO_DATA and LAYOUT are mapped, any other code (an SPI timeout?) becomes FAIL_COMM. Add the rest.
static RoutineResult_t fromSlave(const SlaveStatus_t status)
{
    switch (status) {
    case SLAVE_OK:
        return ROUTINE_OK;
    case SLAVE_ERR_NO_DATA:     // the chip answered but the ADC value is not there
    case SLAVE_ERR_LAYOUT:      // setup problem, not a wire problem
        return ROUTINE_FAIL_BAD_VALUE;
    case SLAVE_ERR_PEC:         // corrupted on the wire
    case SLAVE_ERR_MISMATCH:    // wrote it, read back something else
    case SLAVE_ERR_ASLEEP:
    default:
        return ROUTINE_FAIL_COMM;
    }
}

//----------------------------------------------------------------------------------------------------
RoutineResult_t MeasureCellVoltage_Routine(RoutineStep_t * const step)
{
    bool over, under;

    (void)step;
    const SlaveStatus_t status = CellVoltages_Measure();
    if (status != SLAVE_OK) { return fromSlave(status); }

    CellVoltages_Check(&over, &under);
    Fault_ReportBMS(CELL_OVERVOLT_FLAG,  over);
    Fault_ReportBMS(CELL_UNDERVOLT_FLAG, under);
    return ROUTINE_OK;
}

//----------------------------------------------------------------------------------------------------
RoutineResult_t UpdateFaultOutputs_Routine(RoutineStep_t * const step)
{
    uint8_t frame[FAULT_CAN_BYTES];

    (void)step;
    // The fault line is low while anything is latched. Nothing else is done before it.
    // gio_write(GIO_IMD_FAULT_PIN, Fault_Any() ? GIO_LOW : GIO_HIGH);

    if (Fault_GetCANFrame(frame) && can_send(BMS2ALL_FAULT, frame, sizeof(frame))) {
        Fault_CANFrameSent();
    }
    return ROUTINE_OK;
}

//----------------------------------------------------------------------------------------------------
RoutineResult_t SetBalanceRate_Routine(RoutineStep_t * const step)
{
    float cellVolts[NUMBER_OF_CELLS_SERIES];
    bool drain[NUMBER_OF_CELLS_SERIES];

    (void)step;
    CellVoltages_Get(cellVolts);

    // Fault mode: balancing is only allowed while charging and with no fault, otherwise every drain is off
    Balance_Update(cellVolts, BMS_IsCharging() && !Fault_Any());
    Balance_GetDrain(drain);

    return fromSlave(SlaveState_WriteDCC(drain, ARRAY_LEN(drain)));
}

//----------------------------------------------------------------------------------------------------
RoutineResult_t CheckSlaveFlags_Routine(RoutineStep_t * const step)
{
    uint16_t faults;

    (void)step;
    const SlaveStatus_t status = SlaveState_Check(&faults);
    if (status != SLAVE_OK) { return fromSlave(status); }   // a failed read must not look like "no faults"

    Fault_ReportSlaveMask(faults);
    return ROUTINE_OK;
}

//----------------------------------------------------------------------------------------------------
RoutineResult_t MeasurePackVoltage_Routine(RoutineStep_t * const step)
{
    (void)step;
    return fromBool(BatteryVoltage_Measure(), ROUTINE_FAIL_COMM);
}

//----------------------------------------------------------------------------------------------------
RoutineResult_t MonitorIMD_Routine(RoutineStep_t * const step)
{
    bool fault;

    (void)step;
    if (!IMD_Update(&fault)) {
        return ROUTINE_FAIL_BAD_VALUE;
    }
    const IMDData_t imd = IMD_GetData();
    Fault_SetIMDState(imd.isolation, imd.state);
    Fault_ReportBMS(IMD_FAULT_FLAG, fault);
    return ROUTINE_OK;
}

//----------------------------------------------------------------------------------------------------
RoutineResult_t MonitorCellTemp_Routine(RoutineStep_t * const step)
{
    (void)step;
    // CellTemp_Measure is a placeholder. When it works, check the limits here and report OVERTEMP_FLAG / UNDERTEMP_FLAG.
    return CellTemp_Measure() ? ROUTINE_OK : ROUTINE_SKIPPED;
}

//----------------------------------------------------------------------------------------------------
RoutineResult_t EstimateSOC_Routine(RoutineStep_t * const step)
{
    (void)step;
    return SOC_Estimate() ? ROUTINE_OK : ROUTINE_SKIPPED;
}

//----------------------------------------------------------------------------------------------------
RoutineResult_t MeasureResistance_Routine(RoutineStep_t * const step)
{
    // Pseudo code. *step remembers which part we are in, return ROUTINE_WAITING during the waits.
    //  1. must be in charging state (if not: ROUTINE_SKIPPED)
    //  2. stop balancing and charging; override them, probably change the BMS state or raise a global static flag
    //  3. wait 1 min
    //  4. measure cell voltage (CV_open), measure current (I_open)
    //  5. start charging at (~1A)
    //  6. wait 1 min
    //  7. measure cell voltage (CV_load), measure current (I_load)
    //  8. R_i = |(CV_open - CV_load) / (I_open - I_load)|     (check I_open != I_load before dividing)
    //  9. stop overriding the charger and balancing           (also on every fail / timeout exit)
    //     Resistance_Set(cells, pack) stores the result. The waits can use Timeout_t (PhantomTimers.h).

    (void)step;
#warning MeasureResistance_Routine is a placeholder, nothing is measured yet. Returns SKIPPED.
    return ROUTINE_SKIPPED;
}

//----------------------------------------------------------------------------------------------------
// The lowest of the steps wins: a negative one lowers the charge current, positive ones raise it.
// NaN = that limiter has no opinion. Nobody has one: 0, the current stays.
static float lowestStep(const float * const steps, const size_t count)
{
    float lowest = NAN;

    for (size_t i = 0; i < count; i++) {
        if (!isnan(steps[i]) && (isnan(lowest) || (steps[i] < lowest))) {
            lowest = steps[i];
        }
    }
    return isnan(lowest) ? 0.0f : lowest;
}

RoutineResult_t SendChargerControls_Routine(RoutineStep_t * const step)
{
#warning CHARGER_CTRL_FLAG_CHARGE_ENABLE is still never set (as before), so the charger does not charge. Set it from the BMS state when the temperatures are real.
    // Fault mode: with a fault the charger goes to its fault state (output off), when it is gone it may leave it
    const uint8_t chargerFlags = Fault_Any() ? CHARGER_CTRL_FLAG_EXTERNAL_FAULT : CHARGER_CTRL_FLAG_FAULT_RESET;

    (void)step;
    Current_Measure();      // NEW: nothing ever stored the pack current before, it was always 0

    const float soc = SOC_GetPack();
    const uint8_t socPercent = isnan(soc) ? 0 : (uint8_t)clampValue(soc, 0.0, 100.0);

    const float currentSteps[] = {
        Balance_GetCurrentStep_A(CellVoltages_GetMax(), Charger_GetOutputCurrent()),
        CellTemp_GetCurrentStep_A(),
    };

#warning actual_Ah needs a function and calculation, it is 0 for now.
    const battery2Charger_t battery2Charger = {
        .actual_Ah        = 0,
        .pack_voltage_V   = BatteryVoltage_Get(),
        .charge_current_A = Current_Get(),
        .soc              = socPercent,
        .temp_max         = CellTemp_GetMax(),
        .temp_min         = CellTemp_GetMin(),
        .cell_max_V       = CellVoltages_GetMax(),
        .cell_min_V       = CellVoltages_GetMin(),
        .cell_avg_V       = CellVoltages_GetAvg(),
        .current_step_A   = lowestStep(currentSteps, ARRAY_LEN(currentSteps)),
    };

    // The CAN result is ignored, as before
    Charger_Update(&battery2Charger, chargerFlags);

    return ROUTINE_OK;
}

//----------------------------------------------------------------------------------------------------
RoutineResult_t UpdateFans_Routine(RoutineStep_t * const step)
{
    (void)step;
    Fans_Update(Fault_Any(), CellTemp_GetMax());        // fault mode is in the fan state machine
    return ROUTINE_OK;
}

//----------------------------------------------------------------------------------------------------
RoutineResult_t KeepSlavesAwake_Routine(RoutineStep_t * const step)
{
    (void)step;
    return fromSlave(KeepAlive());
}

//----------------------------------------------------------------------------------------------------
RoutineResult_t UpdateBMSState_Routine(RoutineStep_t * const step)
{
    (void)step;
#warning UpdateBMSState_Routine: shouldCharge / runBMS / vcuFault / clearFault have no source yet (all false). The task is disabled.
    BMS_StateInputs_t in = { .shouldCharge = false, .runBMS = false, .vcuFault = false,
                             .hasFault = Fault_Any(), .clearFault = false };

    if (in.hasFault)   { Contactors_SetState(CONTACTORS_OPEN); }     // fault mode
    if (in.clearFault) { Fault_RequestClear(); }
    BMS_StateMachine_Update(&in);
    return ROUTINE_OK;
}

//----------------------------------------------------------------------------------------------------
// Every module compresses its own data, LogData only frames and sends it
RoutineResult_t SendLog_Routine(RoutineStep_t * const step)
{
    LogInputs_t in;

    (void)step;
    memset(&in, 0, sizeof(in));

    CellVoltages_Compress(in.cellVolt, sizeof(in.cellVolt));
    CellTemp_Compress(in.cellTemp, sizeof(in.cellTemp));
    Resistance_CompressCells(in.cellRes, sizeof(in.cellRes));
    SOC_CompressCells(in.cellSOC, sizeof(in.cellSOC));

    BatteryVoltage_Compress(in.packVolt, sizeof(in.packVolt));
    Current_Compress(in.packCurrent, sizeof(in.packCurrent));
    SOC_CompressPack(in.packSOC, sizeof(in.packSOC));
    Resistance_CompressPack(in.packRes, sizeof(in.packRes));

    IMD_Compress(in.imd, sizeof(in.imd));
    Charger_Compress(in.charger, sizeof(in.charger));
    SlaveState_Compress(in.slaveState, sizeof(in.slaveState));
    Fans_Compress(in.fans, sizeof(in.fans));
    Balance_Compress(in.balance, sizeof(in.balance));

    BMS_StateMachine_Compress(in.bmsState, sizeof(in.bmsState));
    Contactors_Compress(in.contactors, sizeof(in.contactors));
    Fault_CompressFlags(in.faultFlags, sizeof(in.faultFlags));

    SendDataRoutine_Serial(&in);
    return ROUTINE_OK;
}

//----------------------------------------------------------------------------------------------------
RoutineResult_t Debug_Routine(RoutineStep_t * const step)
{
    (void)step;
#warning GIO_DEBUG_PIN (A2) also has the Debug_GIO_Notification interrupt in Fault_handler.h. If A2 is an input/interrupt there, toggling it will not show on a scope (or may trigger that callback). Use a free output pin if so.
    gio_toggle(GIO_DEBUG_PIN);      // scope this: one toggle per run, so a period of 0 shows the loop time
    return ROUTINE_OK;
}
