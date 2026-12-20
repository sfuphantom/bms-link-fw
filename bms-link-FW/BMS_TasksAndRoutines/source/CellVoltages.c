/*
 * CellVoltages.c
 */
#include "CellVoltages.h"
#include "SlaveCommunication_Functions.h"
#include "BatteryCell_Hardware.h"
#include "PhantomAlgorithms.h"

typedef char CellsFitSlaves[(NUMBER_OF_CELLS_SERIES <= NUMBER_OF_CELLS_SLAVES) ? 1 : -1];

static CellSample_t cellVolt;

void CellVoltages_Init(void){
    CellSample_Init(&cellVolt);
}

SlaveStatus_t CellVoltages_Measure(void){
    uint16_t raw[NUMBER_OF_CELLS_SLAVES];
    float    volts[NUMBER_OF_CELLS_SLAVES];

    SlaveStatus_t status = MeasureCellsCmd_All_NoDis(ADC_MEASURE_MODE);
    if(status == SLAVE_OK){ status = GetVoltageReadings(raw); }
    if(status == SLAVE_OK && arr_u16_any(raw, NUMBER_OF_CELLS_SLAVES, isEqual, ADC_NO_DATA)){
        status = Slave_NoteError(SLAVE_ERR_NO_DATA);
    }
    if(status == SLAVE_OK){
        Slave_ADC2Volts_arr(raw, volts, NUMBER_OF_CELLS_SLAVES);
        CellSample_Set(&cellVolt, volts);       // takes the first NUMBER_OF_CELLS_SERIES
    }
    return status;
}

void    CellVoltages_Get(float * const out){ CellSample_Get(&cellVolt, out); }
ticks_t CellVoltages_GetTicks(void){         return CellSample_GetTicks(&cellVolt); }
float   CellVoltages_GetMax(void){           return CellSample_Max(&cellVolt); }
float   CellVoltages_GetMin(void){           return CellSample_Min(&cellVolt); }
float   CellVoltages_GetAvg(void){           return CellSample_Avg(&cellVolt); }
#warning CellVoltages_Compress: float -> uint16 scale (SCALE_CELL_VOLT) not checked
size_t  CellVoltages_Compress(uint8_t * const buf, const size_t cap){
    return Compress_ScaledU16(cellVolt.values, NUMBER_OF_CELLS_SERIES, SCALE_CELL_VOLT, buf, cap);
}

#warning CellVoltages_Check is new: the old code never raised CELL_OVERVOLT / CELL_UNDERVOLT. It uses CELL_VOLT_100_FULL_F / CELL_VOLT_0_FULL_F, the same limits the slave chips get. Confirm they are the real fault limits.
void CellVoltages_Check(bool * const over, bool * const under){
    *over  = arr_f_any(cellVolt.values, ARRAY_LEN(cellVolt.values), isGreater, CELL_VOLT_100_FULL_F);
    *under = arr_f_any(cellVolt.values, ARRAY_LEN(cellVolt.values), isLess,    CELL_VOLT_0_FULL_F);
}
