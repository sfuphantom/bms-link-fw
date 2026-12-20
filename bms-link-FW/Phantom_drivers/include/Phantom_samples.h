/*
 * Phantom_samples.h
 *
 * One (the latest) sample per measurement: the tick it was taken at and the value(s).
 * The data itself lives in the module that owns the measurement, as a static sample.
 * Everything starts as NAN with tick 0 (= never measured).
 */
#ifndef PHANTOM_DRIVERS_INCLUDE_PHANTOM_SAMPLES_H_
#define PHANTOM_DRIVERS_INCLUDE_PHANTOM_SAMPLES_H_

#include <stdint.h>
#include <stddef.h>
#include "PhantomTimers.h"
#include "FullBattery_Hardware.h"

#define SAMPLE_NEVER_TICK   0U      // timestamp of a sample that was never set

typedef struct {
    ticks_t ticks;
    float   value;
} Sample_t;

typedef struct {
    ticks_t ticks;
    float   values[NUMBER_OF_CELLS_SERIES];
} CellSample_t;

// ---- scalar ----
void    Sample_Init(Sample_t * const s);
void    Sample_Set(Sample_t * const s, const float value);          // stamps the current tick
float   Sample_Get(const Sample_t * const s);
ticks_t Sample_GetTicks(const Sample_t * const s);

// ---- one value per cell ----
void    CellSample_Init(CellSample_t * const s);
void    CellSample_Set(CellSample_t * const s, const float * const values);   // NUMBER_OF_CELLS_SERIES values
void    CellSample_Get(const CellSample_t * const s, float * const out);
ticks_t CellSample_GetTicks(const CellSample_t * const s);

// ---- one value per thermistor (temperatures are per sensor, not per cell) ----
typedef struct {
    ticks_t ticks;
    float   values[NUMBER_OF_THERMISTORS_TOTAL];
} ThermSample_t;

void    ThermSample_Init(ThermSample_t * const s);
void    ThermSample_Set(ThermSample_t * const s, const float * const values);
void    ThermSample_Get(const ThermSample_t * const s, float * const out);
ticks_t ThermSample_GetTicks(const ThermSample_t * const s);
float   ThermSample_Max(const ThermSample_t * const s);
float   ThermSample_Min(const ThermSample_t * const s);

// Scaled integer, big endian, the way the log and CAN send it: value * scale, rounded, saturated, NaN = 0.
// Return the number of bytes written (2 per value), or 0 if cap is too small.
size_t  Compress_ScaledU16(const float * const values, const size_t count, const float scale, uint8_t * const buf, const size_t cap);
size_t  Compress_ScaledI16(const float * const values, const size_t count, const float scale, uint8_t * const buf, const size_t cap);

// CellSample_ Max/Min/Avg are NaN safe: NAN if any value is NaN
float   CellSample_Max(const CellSample_t * const s);
float   CellSample_Min(const CellSample_t * const s);
float   CellSample_Avg(const CellSample_t * const s);

#endif /* PHANTOM_DRIVERS_INCLUDE_PHANTOM_SAMPLES_H_ */
