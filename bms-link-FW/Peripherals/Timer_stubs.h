/*
 * Timer_stubs.h
 *
 * Hardware-independent interface for system timer hardware operations and overflow upcall.
 */

#ifndef PERIPHERALS_TIMER_STUBS_H_
#define PERIPHERALS_TIMER_STUBS_H_

#include <stdint.h>
#include "Hardware_Select.h"

#if BOARD == BOARD_TMS570_HW
  #define TIMER_CLOCK_MHZ       40U     /* RTI counter clock frequency (40 MHz) */
#elif BOARD == BOARD_STM32_HW
  #error "STM32 Timer stubs not implemented"
#elif BOARD == BOARD_SIL
  #error "SIL Timer stubs not implemented"
#else
  #error "Unknown BOARD"
#endif

/* Hardware wrapper functions */
void     timerHw_init(void);
void     timerHw_startCounter(void);
void     timerHw_enableOverflow(void);
uint32_t timerHw_getCounter(void);

/* Upcall from timer overflow ISR into PhantomTimers */
void     timer_handleOverflow(void);

#endif /* PERIPHERALS_TIMER_STUBS_H_ */
