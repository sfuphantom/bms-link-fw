/*
 * Phantom_samples.c
 */
#include <math.h>
#include <string.h>
#include "Phantom_samples.h"
#include "PhantomAlgorithms.h"

void Sample_Init(Sample_t * const s){
    s->ticks = SAMPLE_NEVER_TICK;
    s->value = NAN;
}
void Sample_Set(Sample_t * const s, const float value){
    s->value = value;
    s->ticks = getNow_tick();
}
float Sample_Get(const Sample_t * const s){
    return s->value;
}
ticks_t Sample_GetTicks(const Sample_t * const s){
    return s->ticks;
}

void CellSample_Init(CellSample_t * const s){
    s->ticks = SAMPLE_NEVER_TICK;
    arr_f_fill(s->values, ARRAY_LEN(s->values), NAN);
}
void CellSample_Set(CellSample_t * const s, const float * const values){
    memcpy(s->values, values, sizeof(s->values));
    s->ticks = getNow_tick();
}
void CellSample_Get(const CellSample_t * const s, float * const out){
    memcpy(out, s->values, sizeof(s->values));
}
ticks_t CellSample_GetTicks(const CellSample_t * const s){
    return s->ticks;
}

float CellSample_Max(const CellSample_t * const s){
    float max;
    if(arr_f_anyNaN(s->values, ARRAY_LEN(s->values)) || !arr_f_max(s->values, ARRAY_LEN(s->values), &max, NULL)){
        return NAN;
    }
    return max;
}
float CellSample_Min(const CellSample_t * const s){
    float min;
    if(arr_f_anyNaN(s->values, ARRAY_LEN(s->values)) || !arr_f_min(s->values, ARRAY_LEN(s->values), &min, NULL)){
        return NAN;
    }
    return min;
}
float CellSample_Avg(const CellSample_t * const s){
    return (float)arr_f_avg(s->values, ARRAY_LEN(s->values));   // NaN in -> NaN out
}

void ThermSample_Init(ThermSample_t * const s){
    s->ticks = SAMPLE_NEVER_TICK;
    arr_f_fill(s->values, ARRAY_LEN(s->values), NAN);
}
void ThermSample_Set(ThermSample_t * const s, const float * const values){
    memcpy(s->values, values, sizeof(s->values));
    s->ticks = getNow_tick();
}
void ThermSample_Get(const ThermSample_t * const s, float * const out){
    memcpy(out, s->values, sizeof(s->values));
}
ticks_t ThermSample_GetTicks(const ThermSample_t * const s){
    return s->ticks;
}
float ThermSample_Max(const ThermSample_t * const s){
    float max;
    if(arr_f_anyNaN(s->values, ARRAY_LEN(s->values)) || !arr_f_max(s->values, ARRAY_LEN(s->values), &max, NULL)){
        return NAN;
    }
    return max;
}
float ThermSample_Min(const ThermSample_t * const s){
    float min;
    if(arr_f_anyNaN(s->values, ARRAY_LEN(s->values)) || !arr_f_min(s->values, ARRAY_LEN(s->values), &min, NULL)){
        return NAN;
    }
    return min;
}

size_t Compress_ScaledU16(const float * const values, const size_t count, const float scale, uint8_t * const buf, const size_t cap){
    if(cap < (count * sizeof(uint16_t))){
        return 0;
    }
    for(size_t i = 0; i < count; i++){
        const uint16_t word = isnan(values[i]) ? 0U : (uint16_t)clampValue(roundf(values[i] * scale), 0.0, 65535.0);
        write_u16_BE(&buf[i * sizeof(uint16_t)], word);
    }
    return count * sizeof(uint16_t);
}

size_t Compress_ScaledI16(const float * const values, const size_t count, const float scale, uint8_t * const buf, const size_t cap){
    if(cap < (count * sizeof(int16_t))){
        return 0;
    }
    for(size_t i = 0; i < count; i++){
        const int16_t word = isnan(values[i]) ? 0 : (int16_t)clampValue(roundf(values[i] * scale), -32768.0, 32767.0);
        write_u16_BE(&buf[i * sizeof(int16_t)], (uint16_t)word);
    }
    return count * sizeof(int16_t);
}