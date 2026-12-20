/*
 * IMD.h
 *
 *  Created on: May 21, 2020
 *      Author: Sumreen Rattan
 */
#ifndef SOURCE_IMD_H_
#define SOURCE_IMD_H_

#include "sys_common.h"
#include "ecap.h"
#include "system.h"
#include "IMD_hardware.h"       // IMD limits, windows and datasheet values live here
#include "PhantomTimers.h"

//---------------------------------------------------------------------------------------------------------
#define IMD_ECAP_REG            ecapREG6
#define ECAP_COUNTS_PER_SEC     ((float)(VCLK4_FREQ * 1E6))
#define VALID_FLAG_MASK         0x00FF
#define VALID_FLAG_VAL          0x000E
//---------------------------------------------------------------------------------------------------------
bool readIMDSignal(float * freq, float * duty);     // false if there is no valid signal

// Latest IMD reading. Floats are NAN and state is Undefined_Fault until the first valid reading.
typedef struct {
    float duty;
    float freq;
    float isolation;
    float resistance;
    IMDStateEnum state;
    bool imdPinActive;
    ticks_t ticks;
} IMDData_t;

// typedef struct {
//     uint8_t duty;
//     uint8_t freq;
//     bool    fault;
// }IMDData_Compressed_field_t;

// typedef union {
//     IMDData_Compressed_field_t f;
//     uint8_t buf[sizeof(IMDData_Compressed_field_t)];
// }

#define IMD_COMPRESSED_BYTES    (4 * sizeof(float))     // duty, freq, isolation, resistance, sent as they are

void      IMD_Init(void);                       // data, and a look at the IMD fault pin
void      IMD_FAULT_GIO_Notification(void);     // GIO interrupt callback: the IMD fault pin changed
bool      IMD_Update(bool * const fault);       // reads and stores. false (nothing stored) if there is no valid signal, *fault = IMD says fault
IMDData_t IMD_GetData(void);
size_t    IMD_Compress(uint8_t * const buf, const size_t cap);
//---------------------------------------------------------------------------------------------------------
IMDStateEnum IMD_CalcState(const float duty, const float freq);
uint8_t      IMD_CalcIsolation(const float duty);   // percent, ISOLATION_UNKNOWN if duty is out of range
float        IMD_CalcResistance(const float duty);  // kOhm
bool         IMD_HasFault(const float duty, const float freq, const float resistance, const float isolation, const IMDStateEnum state);
//---------------------------------------------------------------------------------------------------------
#endif /* SOURCE_IMD_H_ */
