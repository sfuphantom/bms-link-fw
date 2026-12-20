/*
 * Contactors.h - owns the contactor state. Separate from the fault state (Fault_handler).
 */
#ifndef PHANTOM_DRIVERS_INCLUDE_CONTACTORS_H_
#define PHANTOM_DRIVERS_INCLUDE_CONTACTORS_H_

#include <stdint.h>
#include <stddef.h>

typedef enum {
    CONTACTORS_OPEN = 0,    // main and precharge both open
    CONTACTORS_PRECHARGE,   // precharge closed, main open - bus voltage ramping
    CONTACTORS_CLOSED       // main closed, precharge open - normal running
} ContactorState_t;

#define CONTACTORS_COMPRESSED_BYTES     (sizeof(uint8_t))       // the ContactorState_t

void             Contactors_Init(void);
void             Contactors_SetState(const ContactorState_t state);     // records the state only, see the warning in the .c
ContactorState_t Contactors_GetState(void);
size_t           Contactors_Compress(uint8_t * const buf, const size_t cap);

#endif /* PHANTOM_DRIVERS_INCLUDE_CONTACTORS_H_ */
