/*
 * UART_stubs.h
 *
 * Hardware-independent interface for UART/SCI hardware operations.
 */

#ifndef PERIPHERALS_UART_STUBS_H_
#define PERIPHERALS_UART_STUBS_H_

#include <stdint.h>
#include <stdbool.h>
#include "Hardware_Select.h"

/* Hardware wrapper functions */
void uartHw_init(void);
void uartHw_write(const uint8_t * const data, const uint16_t len);
bool uartHw_readByte(uint8_t * const byte);

#endif /* PERIPHERALS_UART_STUBS_H_ */
