/*
 * BatteryVoltage.h - owns the pack voltage sample.
 */
#ifndef PHANTOM_DRIVERS_INCLUDE_BATTERYVOLTAGE_H_
#define PHANTOM_DRIVERS_INCLUDE_BATTERYVOLTAGE_H_

#include <stdint.h>
#include <stdbool.h>
#include "Phantom_samples.h"

// 0 = sum of slave-board SC voltages (current hardware)
// 1 = HV board, ADS7044 over SPI (future). Can be set from the build flags.
#ifndef USE_HV_BOARD
#define USE_HV_BOARD            0
#endif

// Fault limits, in 0.01 V units: 410 V and 260 V
#define HV_OVER_VOLT_FLAG       41000
#define HV_UNDER_VOLT_FLAG      26000

#if USE_HV_BOARD
// ADS7044 frame (16 clocks, MSB first): [15:14]=0  [13:2]=12-bit twos-complement code  [1:0]=0
#define HV_ADQ_TIME_ns          200
#define ADS7044_CODE_SHIFT      2u
#define ADS7044_CODE_MASK       0x0FFFu
#define ADS7044_SIGN_BIT        0x0800u
#define ADS7044_FRAME_ZERO_MASK 0xC003u     // bits that must read 0 in a valid frame

// volts = code * SCALE + OFFSET
#define HV_ADC2VOLTS_SCALE      3.3f        // TODO: placeholder, volts per count is not known yet
#define HV_ADC2VOLTS_OFFSET     3.3f        // TODO: placeholder, not known yet
#endif

// Compressed: uint16, volts * SCALE_PACK_VOLT. Keep the scale the same in uart_receiver.py
#define SCALE_PACK_VOLT                 100.0f
#define PACK_VOLTAGE_COMPRESSED_BYTES   (sizeof(uint16_t))

void     BatteryVoltage_Init(void);
bool     BatteryVoltage_Measure(void);      // stores a new sample. false (sample untouched) if the reading is invalid
float    BatteryVoltage_Get(void);
ticks_t  BatteryVoltage_GetTicks(void);
size_t   BatteryVoltage_Compress(uint8_t * const buf, const size_t cap);

#endif /* PHANTOM_DRIVERS_INCLUDE_BATTERYVOLTAGE_H_ */
