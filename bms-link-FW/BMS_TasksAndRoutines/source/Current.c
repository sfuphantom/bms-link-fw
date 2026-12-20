/*
 * Current.c
 */
#include "Current.h"
#include "FullBattery_Hardware.h"
#include "PhantomAlgorithms.h"
#if !USE_CURRENT_SENSOR
#include "Charger.h"
#include "Fans.h"
#endif

static Sample_t packCurrent;

void Current_Init(void){
    Sample_Init(&packCurrent);
}

void Current_Measure(void){
#if USE_CURRENT_SENSOR
    Sample_Set(&packCurrent, ReadCurrentSensor_A());
#else
#warning Current is ESTIMATED, not measured. Switch USE_CURRENT_SENSOR to 1 once a sensor exists.
#warning There is no inverter current source yet, it is taken as 0 A (only right while charging). The charger current comes from Charger_GetOutputCurrent(); check the sign convention.
    const float inverterAmps = 0.0f;
    Sample_Set(&packCurrent, Charger_GetOutputCurrent() - inverterAmps - Fans_EstimateCurrent_A());
#endif
}

float   Current_Get(void){      return Sample_Get(&packCurrent); }

#warning Current_Compress: float -> int16 scale (SCALE_CURRENT) not checked
size_t Current_Compress(uint8_t * const buf, const size_t cap){
    return Compress_ScaledI16(&packCurrent.value, 1, SCALE_CURRENT, buf, cap);
}
ticks_t Current_GetTicks(void){ return Sample_GetTicks(&packCurrent); }
