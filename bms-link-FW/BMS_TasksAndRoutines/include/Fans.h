/*
 * Fans.h
 *
 *  Created on: Jun 30, 2026
 *      Author: tanjo
 */

#ifndef PHANTOM_DRIVERS_INCLUDE_FANS_H_
#define PHANTOM_DRIVERS_INCLUDE_FANS_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "het.h"
#include "BatteryModule.h"
#include "FullBattery_Hardware.h"

/* ---- Hardware selection: which HET block drives the fans (1 or 2) ---- */
#define FANS_HET_INSTANCE 1

#if FANS_HET_INSTANCE == 1
    #define FAN_HET_REG  hetREG1
    #define FAN_HET_RAM  hetRAM1
    #define FAN_HET_PORT hetPORT1
#elif FANS_HET_INSTANCE == 2
    #define FAN_HET_REG  hetREG2
    #define FAN_HET_RAM  hetRAM2
    #define FAN_HET_PORT hetPORT2
#else
    #error "FANS_HET_INSTANCE must be 1 or 2"
#endif

/* ---- Tuning ---- */
#define FAN_MAX_DUTY      (95u)     /* percent */
#define FAN_MIN_DUTY      (5u)      /* percent */
#define FAN_START_DUTY    (95u)     /* percent, applied at init */
#define FAN_PWM_PERIOD_US (40.0)    /* 25 kHz, the standard 4-wire fan PWM frequency */

/* WARNING: placeholder value. Set this to the measured current of ONE fan at 100% duty. */
#define FAN_CURRENT_AT_100_A (1.0f)

/* Fan state machine (Fans_Update). Below the low temperature the fans go to the minimum duty. */
#define FAN_TEMP_HIGH_C   (50.0f)   /* above this: FAN_DUTY_HIGH */
#define FAN_TEMP_LOW_C    (40.0f)   /* below this: FAN_DUTY_LOW  */
#define FAN_DUTY_HIGH     FAN_MAX_DUTY
#define FAN_DUTY_LOW      FAN_MIN_DUTY

/* Compressed: the duty in percent of every fan, 1 byte each */
#define FANS_COMPRESSED_BYTES (sizeof(uint8_t) * NUMBER_OF_FANS_TOTAL)

/* NUMBER_OF_FANS_TOTAL and NUMBER_OF_FANS_PER_MODULE come from BatteryModule.h / FullBattery_Hardware.h */
#define FAN_MODULE_COUNT (NUMBER_OF_FANS_TOTAL / NUMBER_OF_FANS_PER_MODULE)

typedef enum { 
    FANS_STATE_LOW, 
    FANS_STATE_TUNE,
    FANS_STATE_HIGH,
    FANS_STATE_DEBOUCE,
    FANS_STATE_FAULT,
} FansState_t;




/* All setters return false (and do nothing) if an ID is out of range. */
bool Fans_SetDuty(uint8_t fanID, uint8_t duty);
bool Fans_GetDuty(uint8_t fanID, uint8_t *duty);

bool Fans_SetModuleDuty(uint8_t moduleID, uint8_t duty);
bool Fans_GetModuleDuty(uint8_t moduleID, uint8_t out[NUMBER_OF_FANS_PER_MODULE]);

void Fans_SetAllDuty(uint8_t duty);
void Fans_GetAllDuty(uint8_t out[NUMBER_OF_FANS_TOTAL]);

void Fans_Init(void);

/* The fan state machine, call it regularly. Fault mode: any fault = high duty.
 *   fault                   -> HIGH
 *   maxCellTemp_C > 50      -> HIGH
 *   maxCellTemp_C < 40      -> LOW
 *   in between (or NaN)     -> the state it was in
 * It starts in HIGH (FAN_START_DUTY). */
void Fans_Update(bool fault, float maxCellTemp_C);

size_t Fans_Compress(uint8_t * const buf, const size_t cap);

float Fans_EstimateCurrent_A(void);

#endif /* PHANTOM_DRIVERS_INCLUDE_FANS_H_ */
