/*
 * IMD.h
 *
 *  Created on: May 21, 2020
 *      Author: Sumreen Rattan
 */
#ifndef SOURCE_IMD_H_
#define SOURCE_IMD_H_

#include <stdint.h>
#include <stdbool.h>
#include "PWM_helpers.h"
#include "IMD_hardware.h"       // IMD limits, windows and datasheet values live here
#include "PhantomTimers.h"

//---------------------------------------------------------------------------------------------------------
bool readIMDSignal(float * freq, float * duty);
void IMD_init();
//---------------------------------------------------------------------------------------------------------
IMDStateEnum IMD_CalcState(const float duty, const float freq);
uint8_t      IMD_CalcIsolation(const float duty);   // percent, ISOLATION_UNKNOWN if duty is out of range
float        IMD_CalcResistance(const float duty);  // kOhm
bool         IMD_HasFault(const float duty, const float freq, const float resistance, const float isolation, const IMDStateEnum state);
//---------------------------------------------------------------------------------------------------------
#endif /* SOURCE_IMD_H_ */
