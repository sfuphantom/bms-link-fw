/*
 * SlaveCommunication_Functions.c
 *
 *  Created on: Jun 7, 2026
 *      Author: tanjo
 */

#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include "string.h"
#include "ltc6811_commands.h"
#include "SlaveCommunication_Hardware.h"
#include "SPI_helpers.h"
#include "SlaveCommunication_Drivers.h"
#include "SlaveCommunication_Functions.h"
#include "PhantomAlgorithms.h"

// The 2nd reference comes from the AUX registers. SlaveState keeps its own copy.
static uint16_t Ref2ndData[NUMBER_OF_SLAVE_BOARDS_TOTAL];

//---------------------------------------------------------------------------------------------------------
// ADC value -> real units
//---------------------------------------------------------------------------------------------------------
float Slave_ADC2Volt(const uint16_t ADC){
    return (ADC == ADC_NO_DATA) ? NAN : SLAVE_ADC2VOLTS(ADC);
}
void Slave_ADC2Volts_arr(const uint16_t ADC_in[], float Volts_out[], const size_t count){
    for(size_t i = 0; i < count; i++){
        Volts_out[i] = Slave_ADC2Volt(ADC_in[i]);
    }
}
float Slave_ADC2Celsius(const uint16_t ADC){
    return (ADC == ADC_NO_DATA) ? NAN : SLAVE_ADC2TEMP(ADC);
}
float Slave_SC_ADC2Volt(const uint16_t ADC_Word){
    return Slave_ADC2Volt(ADC_Word) * 20;
}

//---------------------------------------------------------------------------------------------------------
// Commands
//---------------------------------------------------------------------------------------------------------
SlaveStatus_t KeepAlive(void){
    return SendCmd(DUMMY_CMD);
}

static SlaveStatus_t ClearCellsCMD(void){ return SendCmd(LTC6811_CLRCELL); }
SlaveStatus_t ClearAUXCMD(void){   return SendCmd(LTC6811_CLRAUX); }
static SlaveStatus_t ClearStatCMD(void){  return SendCmd(LTC6811_CLRSTAT); }
static SlaveStatus_t ClearSCtrlCMD(void){ return SendCmd(LTC6811_CLRSCTRL); }

static SlaveStatus_t ClearSlaveRegs(void){
    SlaveStatus_t status = ClearCellsCMD();

    if(status == SLAVE_OK){ status = ClearAUXCMD(); }
    if(status == SLAVE_OK){ status = ClearStatCMD(); }
    if(status == SLAVE_OK){ status = ClearSCtrlCMD(); }
    return status;
}

static uint16_t adcCmd(const uint16_t base, const uint8_t MD, const uint16_t extraBits){
    return (uint16_t)(base | (((uint16_t)MD & 0x03U) << 7U) | extraBits);
}

// Clear the registers first, then start the conversion (it waits until the ADC is done).
// CHG / CHST 0 = all channels. DCP 0 = discharge not permitted while measuring.
SlaveStatus_t MeasureSTATCmd_All(const uint8_t MD){
    const SlaveStatus_t status = ClearStatCMD();

    return (status == SLAVE_OK) ? ConvertADC(adcCmd(LTC6811_ADSTAT, MD, 0)) : status;
}
SlaveStatus_t MeasureCellsCmd_All_NoDis(const uint8_t MD){
    const SlaveStatus_t status = ClearCellsCMD();

    return (status == SLAVE_OK) ? ConvertADC(adcCmd(LTC6811_ADCV, MD, 0)) : status;
}
SlaveStatus_t MeasureAUXCmd(const uint8_t MD, const uint8_t CHG){
    return ConvertADC(adcCmd(LTC6811_ADAX, MD, CHG & 0x07U));
}
SlaveStatus_t MeasureAUXCmd_All(const uint8_t MD){
    const SlaveStatus_t status = ClearAUXCMD();

    return (status == SLAVE_OK) ? MeasureAUXCmd(MD, 0) : status;
}

static SlaveStatus_t SetAllPWM_Regs(const uint8_t nibble){
    uint8_t nibbles[NUMBER_OF_REG_BYTES_PER_CMD];
    const uint8_t both = (uint8_t)((nibble & 0x0FU) | ((nibble & 0x0FU) << 4U));

    arr_u8_fill(nibbles, NUMBER_OF_REG_BYTES_PER_CMD, both);
    return WriteThenReadRegGroup(LTC6811_WRPWM, LTC6811_RDPWM, nibbles);
}

SlaveStatus_t initLink(void){
    pec15_init();

    arr_u16_fill(Ref2ndData, NUMBER_OF_SLAVE_BOARDS_TOTAL, ADC_NO_DATA);

    SlaveStatus_t status = wakeup_sleep();
    if(status == SLAVE_OK){ status = ClearSlaveRegs(); }
    if(status == SLAVE_OK){ status = SetAllPWM_Regs(0x0); }
    return status;
}

//---------------------------------------------------------------------------------------------------------
// Readings
//---------------------------------------------------------------------------------------------------------
SlaveStatus_t GetVoltageReadings(uint16_t * const data){
    const uint16_t cmds[NUMBER_OF_CELL_VOLTAGE_REG_GROUPS_PER_BOARD] = {LTC6811_RDCVA, LTC6811_RDCVB, LTC6811_RDCVC, LTC6811_RDCVD};

    return ReadMultiRegGroups_u16(cmds, NUMBER_OF_CELL_VOLTAGE_REG_GROUPS_PER_BOARD, data);
}
static SlaveStatus_t GetGPIOReadings_Analog(uint16_t * const data){
    const uint16_t cmds[NUMBER_OF_GPIO_VOLTAGE_REG_GROUPS_PER_BOARD] = {LTC6811_RDAUXA, LTC6811_RDAUXB};

    return ReadMultiRegGroups_u16(cmds, NUMBER_OF_GPIO_VOLTAGE_REG_GROUPS_PER_BOARD, data);
}

// AUX data is G1..G5, REF for every chip
static void splitAUX(const uint16_t * const AUXData, uint16_t * const GPIO_Data, uint16_t * const RefVolt2nd){
    uint8_t board, gpio;
    size_t idx = 0;

    for(board=0; board<NUMBER_OF_SLAVE_BOARDS_TOTAL; board++){
        for(gpio=0; gpio<GPIOS_PER_SLAVE_BOARD; gpio++){
            GPIO_Data[board * GPIOS_PER_SLAVE_BOARD + gpio] = AUXData[idx++];
        }
        RefVolt2nd[board] = AUXData[idx++];
    }
}

SlaveStatus_t GetAUXReadings(uint16_t * const GPIO_Data){
    uint16_t AUXDataOut[NUMBER_OF_AUCILIARY_SLAVES];
    uint16_t GPIO_data_buf[NUMBER_OF_GPIOS_SLAVES];
    uint16_t RefVolt2nd_Data[NUMBER_OF_REF_2ND_SLAVES];

    const SlaveStatus_t status = GetGPIOReadings_Analog(AUXDataOut);
    if(status != SLAVE_OK){ return status; }

    splitAUX(AUXDataOut, GPIO_data_buf, RefVolt2nd_Data);

    if(arr_u16_any(RefVolt2nd_Data, NUMBER_OF_REF_2ND_SLAVES, isEqual, ADC_NO_DATA)){
        return Slave_NoteError(SLAVE_ERR_NO_DATA);
    }
    memcpy(Ref2ndData, RefVolt2nd_Data, sizeof(Ref2ndData));
    if(GPIO_Data != NULL){
        memcpy(GPIO_Data, GPIO_data_buf, sizeof(GPIO_data_buf));
    }
    return SLAVE_OK;
}

void GetRef2ndRaw(uint16_t * const ref2nd){
    memcpy(ref2nd, Ref2ndData, sizeof(Ref2ndData));
}
