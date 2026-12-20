/*
 * BatteryVoltage.c
 */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "BatteryVoltage.h"     // must come before the #if USE_HV_BOARD checks below
#include "FullBattery_Hardware.h"
#include "PhantomAlgorithms.h"

#if USE_HV_BOARD
#include "SPI_helpers.h"
#else
#include "SlaveState.h"
#endif

#warning HV_OVER_VOLT_FLAG / HV_UNDER_VOLT_FLAG are defined but nothing checks the pack voltage against them.

static Sample_t packVolt;

void BatteryVoltage_Init(void){
    Sample_Init(&packVolt);
}

#if USE_HV_BOARD
#warning HV board path: scale/offset are placeholders and the hardware had a known problem. Verify before use.

// One 16-clock read. Returns false if the frame is clearly not a valid ADS7044 frame.
static bool ReadHvCode(int16_t * const code_out){
    setCS(LOW, HV_CS_PIN_ID);
    const uint16_t frame = SPI_SR2Link_WORD_FAST(SPI_DUMMY_DATA_WORD);
    setCS(HIGH, HV_CS_PIN_ID);

    if(frame == SPI_DUMMY_DATA_WORD)        return false;   // nothing came back
    if(frame & ADS7044_FRAME_ZERO_MASK)     return false;   // padding bits should be 0

    const uint16_t code = (frame >> ADS7044_CODE_SHIFT) & ADS7044_CODE_MASK;
    *code_out = (int16_t)((code ^ ADS7044_SIGN_BIT) - ADS7044_SIGN_BIT);    // sign extend 12 -> 16
    return true;
}
#endif

bool BatteryVoltage_Measure(void){
#if USE_HV_BOARD
    int16_t code;
    if(!ReadHvCode(&code)) return false;
    Sample_Set(&packVolt, (code * HV_ADC2VOLTS_SCALE) + HV_ADC2VOLTS_OFFSET);
    return true;
#else
    float SC[NUMBER_OF_SLAVE_BOARDS_TOTAL];

    SlaveState_GetSC(SC);
    if(arr_f_anyNaN(SC, ARRAY_LEN(SC))) return false;       // a board has not been read yet
    Sample_Set(&packVolt, (float)arr_f_sum(SC, ARRAY_LEN(SC)));
    return true;
#endif
}

float   BatteryVoltage_Get(void){      return Sample_Get(&packVolt); }

#warning BatteryVoltage_Compress: float -> uint16 scale (SCALE_PACK_VOLT) not checked
size_t BatteryVoltage_Compress(uint8_t * const buf, const size_t cap){
    return Compress_ScaledU16(&packVolt.value, 1, SCALE_PACK_VOLT, buf, cap);
}
ticks_t BatteryVoltage_GetTicks(void){ return Sample_GetTicks(&packVolt); }
