/*
 * Fans.c
 *
 *  Created on: Jun 30, 2026
 *      Author: tanjo
 */

#include <string.h>
#include "het.h"
#include "Fans.h"

/* Compile-time check, works with #defines, enums and consts alike */
#define FANS_STATIC_ASSERT(name, cond) typedef char name[(cond) ? 1 : -1]
FANS_STATIC_ASSERT(fans_total_is_multiple_of_module,
                   (NUMBER_OF_FANS_TOTAL % NUMBER_OF_FANS_PER_MODULE) == 0);
FANS_STATIC_ASSERT(fans_start_duty_in_range,
                   FAN_START_DUTY >= FAN_MIN_DUTY && FAN_START_DUTY <= FAN_MAX_DUTY);

/* WARNING: assumes fan index == HET PWM channel number. If the wiring differs,
 * change this one macro (or point it at a lookup table). */
#define FAN_PWM_CHANNEL(fanID) (fanID)

/* Last duty written, in percent. WARNING: not protected against ISR/task
 * concurrency; wrap writers in a critical section if both contexts use this. */
static uint8_t FanDuty[NUMBER_OF_FANS_TOTAL];

static FansState_t fansState = FANS_STATE_HIGH;     /* the same as FAN_START_DUTY */

static uint8_t clampDuty(const uint8_t duty)
{
    if (duty > FAN_MAX_DUTY) return FAN_MAX_DUTY;
    /* WARNING: clamping to the minimum means a fan can never be fully stopped.
     * Remove this line if 0% must be allowed. */
    if (duty < FAN_MIN_DUTY) return FAN_MIN_DUTY;
    return duty;
}

///////////////////////////////////////////////////////////
bool Fans_SetDuty(const uint8_t fanID, const uint8_t duty)
{
    if (fanID >= NUMBER_OF_FANS_TOTAL) return false;

    const uint8_t safeDuty = clampDuty(duty);
    pwmSetDuty(FAN_HET_RAM, FAN_PWM_CHANNEL(fanID), safeDuty);
    FanDuty[fanID] = safeDuty;
    return true;
}

bool Fans_GetDuty(const uint8_t fanID, uint8_t *const duty)
{
    if (fanID >= NUMBER_OF_FANS_TOTAL || duty == NULL) return false;

    *duty = FanDuty[fanID];
    return true;
}

///////////////////////////////////////////////////////////
bool Fans_SetModuleDuty(const uint8_t moduleID, const uint8_t duty)
{
    if (moduleID >= FAN_MODULE_COUNT) return false;

    const uint8_t firstFan = moduleID * NUMBER_OF_FANS_PER_MODULE;
    uint8_t i;
    for (i = 0; i < NUMBER_OF_FANS_PER_MODULE; i++) {
        Fans_SetDuty(firstFan + i, duty);
    }
    return true;
}

bool Fans_GetModuleDuty(const uint8_t moduleID, uint8_t out[NUMBER_OF_FANS_PER_MODULE])
{
    if (moduleID >= FAN_MODULE_COUNT || out == NULL) return false;

    memcpy(out, &FanDuty[moduleID * NUMBER_OF_FANS_PER_MODULE], NUMBER_OF_FANS_PER_MODULE);
    return true;
}

///////////////////////////////////////////////////////////
void Fans_SetAllDuty(const uint8_t duty)
{
    uint8_t i;
    for ( i = 0; i < NUMBER_OF_FANS_TOTAL; i++) {
        Fans_SetDuty(i, duty);
    }
}

void Fans_GetAllDuty(uint8_t out[NUMBER_OF_FANS_TOTAL])
{
    if (out == NULL) return;
    memcpy(out, FanDuty, sizeof(FanDuty));
}

///////////////////////////////////////////////////////////
void Fans_Init(void)
{
    const hetSIGNAL_t signal = {FAN_START_DUTY, FAN_PWM_PERIOD_US};
    uint8_t i;
    for (i = 0; i < NUMBER_OF_FANS_TOTAL; i++) {
        pwmSetSignal(FAN_HET_RAM, FAN_PWM_CHANNEL(i), signal);
        pwmStart(FAN_HET_RAM, FAN_PWM_CHANNEL(i));
        FanDuty[i] = FAN_START_DUTY;
    }
    fansState = FANS_STATE_HIGH;
}

#warning Fans_Update: the duty below FAN_TEMP_LOW_C is FAN_DUTY_LOW = FAN_MIN_DUTY (the request said 95 for both, which looked like a typo). With no temperature (NaN) the fans stay in the state they were in, so they keep the 95 % start duty.
void Fans_Update(const bool fault, const float maxCellTemp_C)
{
    if (fault || (maxCellTemp_C > FAN_TEMP_HIGH_C)) {
        fansState = FANS_STATE_HIGH;
    }
    else if (maxCellTemp_C < FAN_TEMP_LOW_C) {
        fansState = FANS_STATE_LOW;
    }
    /* else: between the two, or NaN: keep the state */

    Fans_SetAllDuty((fansState == FANS_STATE_HIGH) ? FAN_DUTY_HIGH : FAN_DUTY_LOW);
}

size_t Fans_Compress(uint8_t * const buf, const size_t cap)
{
    if (cap < FANS_COMPRESSED_BYTES) return 0;
    memcpy(buf, FanDuty, FANS_COMPRESSED_BYTES);
    return FANS_COMPRESSED_BYTES;
}

///////////////////////////////////////////////////////////
/* WARNING: assumes current scales linearly with duty. Real fans usually don't
 * (and have startup surge), so treat this as a rough estimate only. */
float Fans_EstimateCurrent_A(void)
{
    uint32_t dutySum = 0;
    uint8_t i;
    for (i = 0; i < NUMBER_OF_FANS_TOTAL; i++) {
        dutySum += FanDuty[i];
    }
    return FAN_CURRENT_AT_100_A * (float)dutySum / 100.0f;
}
