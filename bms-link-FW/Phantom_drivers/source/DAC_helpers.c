/*
 * DAC_helpers.c
 *
 * Chip-agnostic DAC helpers routing through DAC_stubs.
 */

#include "DAC_helpers.h"
#include "DAC_stubs.h"

void dac_write(const DacName_t name, const uint16_t value)
{
    dacHw_write(name, value);
}
