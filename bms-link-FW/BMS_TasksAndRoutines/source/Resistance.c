/*
 * Resistance.c
 */
#include "Resistance.h"

static CellSample_t cellRes;
static Sample_t     packRes;

void Resistance_Init(void){
    CellSample_Init(&cellRes);
    Sample_Init(&packRes);
}

void Resistance_Set(const float * const cells, const float pack){
    CellSample_Set(&cellRes, cells);
    Sample_Set(&packRes, pack);
}

void    Resistance_GetCells(float * const out){ CellSample_Get(&cellRes, out); }
float   Resistance_GetPack(void){               return Sample_Get(&packRes); }
ticks_t Resistance_GetCellsTicks(void){         return CellSample_GetTicks(&cellRes); }
ticks_t Resistance_GetPackTicks(void){          return Sample_GetTicks(&packRes); }

#warning Resistance_Compress*: float -> uint16 scale (SCALE_RES) not checked
size_t Resistance_CompressCells(uint8_t * const buf, const size_t cap){
    return Compress_ScaledU16(cellRes.values, NUMBER_OF_CELLS_SERIES, SCALE_RES, buf, cap);
}

size_t Resistance_CompressPack(uint8_t * const buf, const size_t cap){
    return Compress_ScaledU16(&packRes.value, 1, SCALE_RES, buf, cap);
}
