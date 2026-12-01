/*
 * PWM_stubs.h
 *
 * Hardware-independent interface for PWM output and pulse-capture input.
 */

#ifndef PERIPHERALS_PWM_STUBS_H_
#define PERIPHERALS_PWM_STUBS_H_

#include <stdint.h>
#include <stdbool.h>
#include "Hardware_Select.h"
#include "PhantomPinAlloc.h"

/* Hardware wrapper functions */
void pwmHw_init(void);
void pwmHw_write(const PwmWriteName_t name, const uint8_t dutyPct, const uint32_t freqHz);
bool pwmHw_readDuty(const PwmReadName_t name, float * const duty);
bool pwmHw_readFreq(const PwmReadName_t name, float * const freq);

#endif /* PERIPHERALS_PWM_STUBS_H_ */
