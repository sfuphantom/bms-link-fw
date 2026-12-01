/*
 * ADC_helpers.h
 *
 * Chip-agnostic ADC read helper.
 */

#ifndef PHANTOM_DRIVERS_INCLUDE_ADC_HELPERS_H_
#define PHANTOM_DRIVERS_INCLUDE_ADC_HELPERS_H_

#include <stdint.h>
#include "PhantomPinAlloc.h"

uint16_t adc_read(const AdcName_t name);

#endif /* PHANTOM_DRIVERS_INCLUDE_ADC_HELPERS_H_ */
