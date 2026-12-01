/*
 * PWM_helpers.h
 *
 * Chip-agnostic PWM output and capture-input helpers.
 */

#ifndef PHANTOM_DRIVERS_INCLUDE_PWM_HELPERS_H_
#define PHANTOM_DRIVERS_INCLUDE_PWM_HELPERS_H_

#include <stdint.h>
#include <stdbool.h>
#include "PhantomPinAlloc.h"

void pwm_write(const PwmWriteName_t name, const uint8_t dutyPct, const uint32_t freqHz);
bool pwm_readDuty(const PwmReadName_t name, float * const duty);
bool pwm_readFreq(const PwmReadName_t name, float * const freq);

#endif /* PHANTOM_DRIVERS_INCLUDE_PWM_HELPERS_H_ */
