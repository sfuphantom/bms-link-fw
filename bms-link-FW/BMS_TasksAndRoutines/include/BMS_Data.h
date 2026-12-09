/*
 * BMS_Data.h
 *
 *  Created on: Jun 8, 2026
 *      Author: tanjo
 *
 */

#ifndef PHANTOM_DRIVERS_INCLUDE_BATTERYDATA_H_
#define PHANTOM_DRIVERS_INCLUDE_BATTERYDATA_H_
#include <stdint.h>
#include <stdbool.h>
#include "strings.h"
#include "FullBattery_Hardware.h"
#include "IMD_hardware.h"
//////////////////////////////////////////////////////////////
/* Currently unused anywhere in this module - if this is meant to be a
 * global "compile the driver out" switch, it needs to actually gate
 * something (e.g. #if KILL_DRIVER around the bodies in BatteryData.c).
 * Left as-is but fixed to a real boolean instead of an undefined TRUE. */
#define KILL_DRIVER false
/////////////////////////////////////////////////////////////////
#define NUMBER_OF_VOLT_SAMPLES_SAVED 1
#define NUMBER_OF_TEMP_SAMPLES_SAVED 1
#define NUMBER_OF_RES_SAMPLES_SAVED 1
#define NUMBER_OF_SOC_SAMPLES_SAVED 1
//////////////////////////////////////////////////////////////

//#define PROTO_CODE TRUE

/* See fix #10 above for what changed from the original list. */
typedef enum {
    BMS_INIT = 0,           /* power-on self-test / hardware init, before anything is trusted */
    BMS_IDLE,               /* pack healthy, contactors open, waiting for a charge or run request */
    BMS_PRECHARGE,          /* precharge relay closed, ramping bus voltage before closing the main contactor */
    BMS_RUNNING,            /* main contactor closed, powering the load (discharging) */
    BMS_CHARGING,           /* charger connected and actively charging */
    BMS_DONE_CHARGING,      /* charge complete/balanced; charger still connected but idle */
    BMS_LOW_VOLTAGE_CUTOFF, /* discharge stopped because SOC/voltage hit the cutoff - needs a charge */
    BMS_SLEEPING,           /* low-power sleep; wake periodically to check pack health */
    BMS_FAULT               /* latched fault - outputs disabled until cleared */
} BMSState_t;

/* Fault bitmask (fix #11) - lets multiple concurrent fault causes be tracked
 * and cleared independently instead of one opaque bool. Extend as needed. */
typedef uint16_t BMSFaults_t;
#define BMS_FAULT_NONE                (0U)
#define BMS_FAULT_CELL_OVERVOLTAGE    (1U << 0)
#define BMS_FAULT_CELL_UNDERVOLTAGE   (1U << 1)
#define BMS_FAULT_OVERTEMP            (1U << 2)
#define BMS_FAULT_UNDERTEMP           (1U << 3)
#define BMS_FAULT_CELL_IMBALANCE      (1U << 4)
#define BMS_FAULT_SLAVE_COMM_TIMEOUT  (1U << 5)
#define BMS_FAULT_ISOLATION           (1U << 6)  /* from IMD/ecap data - see fix #12, no conversion yet */
#define BMS_FAULT_CONTACTOR           (1U << 7)  /* weld/failed-to-close/failed-to-open detect */
#define BMS_FAULT_EXTERNAL            (1U << 8)  /* VCU or other upstream system requested a fault */

//----------------------------------------------------------------------------------------------------
typedef struct {
    float duty;
    float freq;
    float isolation;
    float resistance;
    IMDStateEnum state;
} IMDData_t;

typedef struct {
    float Volt;
    float SOC;
    float Res;
    /* Current removed - see fix #4. Use Pack_GetCurrent()/Pack_SetCurrent(). */
} FullBatteryData_t;

typedef struct {
    float CellVolt[NUMBER_OF_VOLT_SAMPLES_SAVED][NUMBER_OF_CELLS_SERIES];
    float CellTempData[NUMBER_OF_TEMP_SAMPLES_SAVED][NUMBER_OF_CELLS_SERIES];  /* per cell (not per thermistor) - currently unused */
    float CellRes[NUMBER_OF_RES_SAMPLES_SAVED][NUMBER_OF_CELLS_SERIES];
    float CellSOC[NUMBER_OF_SOC_SAMPLES_SAVED][NUMBER_OF_CELLS_SERIES];
    bool  Drain[NUMBER_OF_CELLS_SERIES];  /* true = this cell's drain is on (one per cell, no history rows) */
} CellData_t;

/* New (fix #11): there was nowhere to even record contactor state before. */
typedef enum {
    CONTACTORS_OPEN = 0,    /* main and precharge both open */
    CONTACTORS_PRECHARGE,   /* precharge closed, main open - bus voltage ramping */
    CONTACTORS_CLOSED       /* main closed, precharge open - normal running */
} ContactorState_t;

//----------------------------------------------------------------------------------------------------
/* ---- Init ---- */
void BatteryData_Init(void);

//----------------------------------------------------------------------------------------------------
/* ---- BMS state machine ---- */
void        BMS_SetState(const BMSState_t State);
BMSState_t  BMS_GetState(void);
bool        BMS_IsCharging(void);
bool        BMS_IsRunning(void);
bool        BMS_IsFaulted(void);
/* Skeleton only - see the #warning and per-case TODOs in BatteryData.c. */
void BMS_UpdateStateMachine(const bool shouldCharge, const bool clearFault, const bool RunBMS, const bool VCUFault, const bool hasFault);

/* ---- Fault flags (fix #11) ---- */
void        BMS_SetFault(const BMSFaults_t fault);
void        BMS_ClearFault(const BMSFaults_t fault);
void        BMS_ClearAllFaults(void);
bool        BMS_HasFault(const BMSFaults_t fault);
BMSFaults_t BMS_GetFaultFlags(void);

/* ---- Contactor state (fix #11) ---- */
void             BMS_SetContactorState(const ContactorState_t state);
ContactorState_t BMS_GetContactorState(void);

//----------------------------------------------------------------------------------------------------
/* ---- Pack current (its own global, per request - fix #4) ---- */
void  Pack_SetCurrent(const float Current_Val);
float Pack_GetCurrent(void);
//----------------------------------------------------------------------------------------------------
/* ---- Bulk row-buffer read pointers (index 0 = most recent sample) ---- */
const float*    Cell_GetVoltReadPtr(const uint8_t index);
const float*    Thermistor_GetReadPtr(const uint8_t index);
const float*    Cell_GetResReadPtr(const uint8_t index);
const float*    Cell_GetSOCReadPtr(const uint8_t index);
const bool*     Cell_GetDrainReadPtr(void);
const CellData_t* Cell_GetDataPtr(void);
//----------------------------------------------------------------------------------------------------
/* ---- Bulk row-buffer write pointers (shifts history, returns row 0) ---- */
float*    Cell_GetVoltWritePtr(void);
float*    Thermistor_GetWritePtr(void);
bool*     Cell_GetDrainWritePtr(void);
float*    Cell_GetResWritePtr(void);
float*    Cell_GetSOCWritePtr(void);
//----------------------------------------------------------------------------------------------------
void Cell_SetVolt(const float* CellVolt);
void Thermistor_Set(const float* temps);
void Cell_SetRes(const float *CellRes);
void Cell_SetSOC(const float *CellSOC);
void Cell_GetVolt(float* const CellVolt);
void Thermistor_Get(float* const temps);
void Cell_GetRes(float* const CellRes);
void Cell_GetSOC(float* const CellSOC);
void Cell_SetDrain(const bool* Drain);
void Cell_GetDrain(bool* const Drain);
/* Per-cell drain switch. cellIndex must be < NUMBER_OF_CELLS_SERIES (unchecked,
 * consistent with the rest of this file's indexed accessors). */
void Cell_SetDrain_signal(const uint8_t cellIndex, const bool drain);
bool Cell_GetDrain_signal(const uint8_t cellIndex);
//----------------------------------------------------------------------------------------------------
/* ---- Aggregate cell stats (fix #1: now actually declared) ---- */
size_t  Cell_GetMaxVoltIndex(void);   /* new (fix #11): which cell, not just the value */
size_t  Cell_GetMinVoltIndex(void);
float    Cell_GetAvgVolt(void);
float    Cell_GetMaxVolt(void);
float    Cell_GetMinVolt(void);

size_t  Thermistor_GetMaxTempIndex(void);
size_t  Thermistor_GetMinTempIndex(void);
float Thermistor_GetAvgTemp(void);
float Thermistor_GetMaxTemp(void);
float Thermistor_GetMinTemp(void);

/* New (fix #11): averages CellSOC into FullBattery.SOC. Call after a fresh
 * Cell_SetSOC() if you want the pack-level SOC to track the cells. */
void Pack_UpdateSOCFromCells(void);

/* New (fix #11): lets a watchdog/state-machine detect a stalled slave-board
 * link instead of silently charging/discharging on stale cell data forever. */
uint64_t Cell_GetDataAgeTicks(void);
bool     Cell_IsDataStale(const uint64_t maxAgeTicks);

//----------------------------------------------------------------------------------------------------
/* ---- Pack-level (full battery) data ---- */
const FullBatteryData_t* Pack_GetData(void);
float Pack_GetVolt(void);
float Pack_GetSOC(void);
float Pack_GetRes(void);
void Pack_SetVolt(const float Volt);
void Pack_SetSOC(const float SOC);
void Pack_SetRes(const float Res);
void Pack_SetData(const FullBatteryData_t * FullBatteryData);
/* NOTE: signature changed - Current is no longer part of this struct (fix
 * #4), so it's no longer a parameter here either. Use Pack_SetCurrent()
 * for current. Update any existing callers accordingly. */
void Pack_SetAll(const float Volt, const float SOC, const float Res);

//----------------------------------------------------------------------------------------------------
/* ---- IMD /  ---- */
void      IMD_SetData(const IMDData_t ecapIMDData);
IMDData_t IMD_GetData(void);

#endif /* PHANTOM_DRIVERS_INCLUDE_BATTERYDATA_H_ */
