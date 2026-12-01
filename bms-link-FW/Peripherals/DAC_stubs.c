/*
 * DAC_stubs.c
 *
 * Hardware-specific DAC implementation.
 * TMS570LS12x has no on-chip DAC; emits #error if any DAC channel is configured.
 */

#include "Hardware_Select.h"
#include "DAC_stubs.h"

#if BOARD == BOARD_TMS570_HW

#if DAC_COUNT > 0
  #error "TMS570LS12x has no DAC"
#endif

void dacHw_init(void)
{
}

void dacHw_write(const DacName_t name, const uint16_t value)
{
    (void)name;
    (void)value;
}

#elif BOARD == BOARD_STM32_HW
  #error "STM32 DAC stubs not implemented"
#elif BOARD == BOARD_SIL
  #error "SIL DAC stubs not implemented"
#else
  #error "Unknown BOARD"
#endif
