/*
 * ADC_stubs.h
 *
 * Hardware-independent interface for ADC hardware operations.
 */

#ifndef PERIPHERALS_ADC_STUBS_H_
#define PERIPHERALS_ADC_STUBS_H_

#include <stdint.h>
#include "Hardware_Select.h"
#include "PhantomPinAlloc.h"

/* Hardware wrapper functions */
void     adcHw_init(void);
uint16_t adcHw_read(const AdcName_t name);

#endif /* PERIPHERALS_ADC_STUBS_H_ */
