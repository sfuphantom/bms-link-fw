/*
 * DAC_helpers.h
 *
 * Chip-agnostic DAC write helper.
 */

#ifndef PHANTOM_DRIVERS_INCLUDE_DAC_HELPERS_H_
#define PHANTOM_DRIVERS_INCLUDE_DAC_HELPERS_H_

#include <stdint.h>
#include "PhantomPinAlloc.h"

void dac_write(const DacName_t name, const uint16_t value);

#endif /* PHANTOM_DRIVERS_INCLUDE_DAC_HELPERS_H_ */
