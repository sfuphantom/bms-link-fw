/*
 * CellTemp.c
 */
#include <math.h>
#include "CellTemp.h"

static ThermSample_t thermistors;

void CellTemp_Init(void){
    ThermSample_Init(&thermistors);
}

bool CellTemp_Measure(void){
#warning CellTemp_Measure is a placeholder: nothing reads the thermistors, so temperatures stay NAN and nothing limits the charge current for temperature. Needs the AUX read (MeasureAUXCmd_All + GetAUXReadings) and the voltage -> degC conversion.
    return false;
}

void    CellTemp_Get(float * const out){ ThermSample_Get(&thermistors, out); }
ticks_t CellTemp_GetTicks(void){         return ThermSample_GetTicks(&thermistors); }
float   CellTemp_GetMax(void){           return ThermSample_Max(&thermistors); }
float   CellTemp_GetMin(void){           return ThermSample_Min(&thermistors); }

#warning CellTemp_Compress: float -> int16 scale (SCALE_TEMP) not checked
size_t CellTemp_Compress(uint8_t * const buf, const size_t cap){
    return Compress_ScaledI16(thermistors.values, NUMBER_OF_THERMISTORS_TOTAL, SCALE_TEMP, buf, cap);
}

float CellTemp_GetCurrentStep_A(void){
#warning CellTemp_GetCurrentStep_A is a placeholder (NAN = no opinion). The old charger over temp / cold states are gone, so this has to lower the current (negative step, down to stopping the charger) when the cells are too hot or too cold.
    return NAN;
}
