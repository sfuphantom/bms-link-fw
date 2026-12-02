/*
 * ADC_helpers.c
 *
 * Chip-agnostic ADC helpers routing through ADC_stubs.
 */

#include "ADC_helpers.h"
#include "ADC_stubs.h"

uint16_t adc_read(const AdcName_t name)
{
    return adcHw_read(name);
}
