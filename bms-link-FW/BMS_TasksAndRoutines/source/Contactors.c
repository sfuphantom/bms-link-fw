/*
 * Contactors.c
 */
#include "Contactors.h"

static ContactorState_t contactors = CONTACTORS_OPEN;

void Contactors_Init(void){
    contactors = CONTACTORS_OPEN;
}

#warning Contactors have no driver: Contactors_SetState only records the state, no output pin is switched. Nothing calls it yet (BMS_PRECHARGE / BMS_RUNNING are TODO).
void Contactors_SetState(const ContactorState_t state){
    contactors = state;
}

ContactorState_t Contactors_GetState(void){
    return contactors;
}

size_t Contactors_Compress(uint8_t * const buf, const size_t cap){
    if(cap < CONTACTORS_COMPRESSED_BYTES){
        return 0;
    }
    buf[0] = (uint8_t)contactors;
    return CONTACTORS_COMPRESSED_BYTES;
}