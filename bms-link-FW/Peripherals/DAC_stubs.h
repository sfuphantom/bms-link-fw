/*
 * DAC_stubs.h
 *
 * Hardware-independent interface for DAC hardware operations.
 */

#ifndef PERIPHERALS_DAC_STUBS_H_
#define PERIPHERALS_DAC_STUBS_H_

#include <stdint.h>
#include "Hardware_Select.h"
#include "PhantomPinAlloc.h"

/* Hardware wrapper functions */
void dacHw_init(void);
void dacHw_write(const DacName_t name, const uint16_t value);

#endif /* PERIPHERALS_DAC_STUBS_H_ */
