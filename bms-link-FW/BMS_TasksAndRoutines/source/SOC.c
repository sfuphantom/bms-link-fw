/*
 * SOC.c
 */
#include "SOC.h"

static CellSample_t cellSOC;
static Sample_t     packSOC;

void SOC_Init(void){
    CellSample_Init(&cellSOC);
    Sample_Init(&packSOC);
}

bool SOC_Estimate(void){
#warning SOC_Estimate is a placeholder, nothing is estimated yet (call SOC_Set with the result).
    return false;
}

void SOC_Set(const float * const cells, const float pack){
    CellSample_Set(&cellSOC, cells);
    Sample_Set(&packSOC, pack);
}

void    SOC_GetCells(float * const out){ CellSample_Get(&cellSOC, out); }
float   SOC_GetPack(void){               return Sample_Get(&packSOC); }
ticks_t SOC_GetCellsTicks(void){         return CellSample_GetTicks(&cellSOC); }
ticks_t SOC_GetPackTicks(void){          return Sample_GetTicks(&packSOC); }

#warning SOC_Compress*: float -> uint16 scale (SCALE_SOC) not checked
size_t SOC_CompressCells(uint8_t * const buf, const size_t cap){
    return Compress_ScaledU16(cellSOC.values, NUMBER_OF_CELLS_SERIES, SCALE_SOC, buf, cap);
}

size_t SOC_CompressPack(uint8_t * const buf, const size_t cap){
    return Compress_ScaledU16(&packSOC.value, 1, SCALE_SOC, buf, cap);
}
