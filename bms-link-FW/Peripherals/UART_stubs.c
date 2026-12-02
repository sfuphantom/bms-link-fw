/*
 * UART_stubs.c
 *
 * Hardware-specific UART implementation. The ONLY UART file including HALCoGen headers.
 */

#include <stddef.h>
#include "Hardware_Select.h"
#include "UART_stubs.h"

#if BOARD == BOARD_TMS570_HW

#include "sci.h"
#include "reg_sci.h"

#ifndef USE_USB_N_PINS
#define USE_USB_N_PINS          1
#endif

#if USE_USB_N_PINS
  #define UART_REG              sciREG
#else
  #define UART_REG              scilinREG
#endif

void uartHw_init(void)
{
    sciInit();
}

/* sciSend must be in polling mode (no TX interrupt), as caller data may live on the stack. */
void uartHw_write(const uint8_t * const data, const uint16_t len)
{
    if ((data == NULL) || (len == 0U)) {
        return;
    }
    sciSend(UART_REG, (uint32)len, (uint8_t *)data);  /* sciSend does not modify data, lacks const */
}

bool uartHw_readByte(uint8_t * const byte)
{
    if (byte == NULL) {
        return false;
    }
    if (sciIsRxReady(UART_REG) == 0U) {
        return false;
    }
    *byte = (uint8_t)sciReceiveByte(UART_REG);
    return true;
}

#elif BOARD == BOARD_STM32_HW
  #error "STM32 UART stubs not implemented"
#elif BOARD == BOARD_SIL
  #error "SIL UART stubs not implemented"
#else
  #error "Unknown BOARD"
#endif
