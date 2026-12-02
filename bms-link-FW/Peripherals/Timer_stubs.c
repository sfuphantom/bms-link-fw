/*
 * Timer_stubs.c
 *
 * Hardware-specific timer implementation. The ONLY timer file including HALCoGen headers.
 */

#include "Hardware_Select.h"
#include "Timer_stubs.h"

#if BOARD == BOARD_TMS570_HW

#include "rti.h"

void timerHw_init(void)
{
    rtiInit();
}

void timerHw_startCounter(void)
{
    if ((rtiREG1->GCTRL & (1U << rtiCOUNTER_BLOCK0)) == 0U) {
        rtiStartCounter(rtiCOUNTER_BLOCK0);
    }
}

void timerHw_enableOverflow(void)
{
    rtiEnableNotification(rtiNOTIFICATION_COUNTER0);
}

uint32_t timerHw_getCounter(void)
{
    return rtiREG1->CNT[rtiCOUNTER_BLOCK0].FRCx;
}

/* HALCoGen ISR callback */
void rtiNotification(uint32 notification)
{
    if (notification == rtiNOTIFICATION_COUNTER0) {
        rtiREG1->INTFLAG = rtiNOTIFICATION_COUNTER0;    /* write 1 to clear (no read-modify-write) */
        timer_handleOverflow();
    }
}

#elif BOARD == BOARD_STM32_HW
  #error "STM32 Timer stubs not implemented"
#elif BOARD == BOARD_SIL
  #error "SIL Timer stubs not implemented"
#else
  #error "Unknown BOARD"
#endif
