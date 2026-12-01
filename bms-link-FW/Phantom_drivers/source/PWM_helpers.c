/*
 * PWM_helpers.c
 *
 * Chip-agnostic PWM helpers routing through PWM_stubs.
 */

#include "PWM_helpers.h"
#include "PWM_stubs.h"

void pwm_write(const PwmWriteName_t name, const uint8_t dutyPct, const uint32_t freqHz)
{
    const uint8_t clamped = (dutyPct > 100U) ? 100U : dutyPct;
    pwmHw_write(name, clamped, freqHz);
}

bool pwm_readDuty(const PwmReadName_t name, float * const duty)
{
    return pwmHw_readDuty(name, duty);
}

bool pwm_readFreq(const PwmReadName_t name, float * const freq)
{
    return pwmHw_readFreq(name, freq);
}
