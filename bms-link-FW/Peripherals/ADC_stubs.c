/*
 * ADC_stubs.c
 *
 * Hardware-specific ADC implementation. The ONLY ADC file including HALCoGen headers.
 */

#include <stddef.h>
#include "Hardware_Select.h"
#include "ADC_stubs.h"
#include "Stub_Pins.h"

#if BOARD == BOARD_TMS570_HW

#include "adc.h"

void adcHw_init(void)
{
    adcInit();
}

uint16_t adcHw_read(const AdcName_t name)
{
#if ADC_COUNT == 0
    (void)name;
    return 0U;
#else
    /* TODO: Add AdcHw_t lookup via Stub_Pins.h when ADC channels are assigned. */
    adcData_t data[1U];
    adcBASE_t * const reg = adcREG1;
    const uint32 group = adcGROUP1;

    (void)name;
    adcStartConversion(reg, group);
    while (adcIsConversionComplete(reg, group) == 0U) {
        /* wait for conversion */
    }
    if (adcGetData(reg, group, data) > 0U) {
        return (uint16_t)data[0U].value;
    }
    return 0U;
#endif
}

#elif BOARD == BOARD_STM32_HW
  #error "STM32 ADC stubs not implemented"
#elif BOARD == BOARD_SIL
  #error "SIL ADC stubs not implemented"
#else
  #error "Unknown BOARD"
#endif
