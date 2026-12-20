/*
 * SlaveCommunication_Functions.h
 *
 *  Created on: Jun 7, 2026
 *      Author: tanjo
 *
 * Commands and ADC measurements of the LTC6811 chain. Config and status registers are in SlaveState.
 */

#ifndef PHANTOM_DRIVERS_INCLUDE_SlaveCommunication_FUNCTIONS_H_
#define PHANTOM_DRIVERS_INCLUDE_SlaveCommunication_FUNCTIONS_H_
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "string.h"
#include "ltc6811_commands.h"
#include "SlaveCommunication_Hardware.h"
#include "FullBattery_Hardware.h"
#include "BatteryCell_Hardware.h"
#include "SlaveCommunication_Drivers.h"

//------------------------------------------------------------------------
#define DUMMY_CMD LTC6811_PLADC
#define ADC_NO_DATA 0xFFFFU                 // what a register holds until it has been converted
//------------------------------------------------------------------------
// Fault flag limits (slave ADC units), used by SlaveState
#define MAX_INTERNAL_DIE_TEMPERATURE_FLAG  Temp2SLAVE_ADC(120.0f)
#define MIN_INTERNAL_DIE_TEMPERATURE_FLAG  Temp2SLAVE_ADC(-40.0f)

#define MAX_ANALOG_POWER_SUPPLY_VOLTAGE_FLAG  VOLTS2SLAVE_ADC(5.5f)//55000
#define MIN_ANALOG_POWER_SUPPLY_VOLTAGE_FLAG  VOLTS2SLAVE_ADC(4.5f)//45000
#define MAX_DIGITAL_POWER_SUPPLY_VOLTAGE_FLAG VOLTS2SLAVE_ADC(3.6f)//36000
#define MIN_DIGITAL_POWER_SUPPLY_VOLTAGE_FLAG VOLTS2SLAVE_ADC(2.7f)//27000
#define MAX_2ND_REFERENCE_VOLTAGE_FLAG        VOLTS2SLAVE_ADC(3.01f)//30100
#define MIN_2ND_REFERENCE_VOLTAGE_FLAG        VOLTS2SLAVE_ADC(2.99f)//29900
//------------------------------------------------------------------------
// Config limits written to the chips by SlaveState
#define OVER_VOLTAGE_FLAG       VOLTS2SLAVE_ADC(CELL_VOLT_100_FULL_F)
#define UNDER_VOLTAGE_FLAG      VOLTS2SLAVE_ADC(CELL_VOLT_0_FULL_F)
#define OVER_VOLTAGE_CONFIG     (OVER_VOLTAGE_FLAG>>4)
#define UNDER_VOLTAGE_CONFIG    ((UNDER_VOLTAGE_FLAG>>4)-1)
//---------------------------------------------------------------------------------------------------------
SlaveStatus_t initLink(void);                   // pec table, wake, clear the registers, PWM 0. SlaveState_InitConfig comes after
SlaveStatus_t KeepAlive(void);                  // a valid command, resets the 2 s watchdog

// Each step is its own call: clear, start the conversion, read. The caller checks the answers.
// MD: ADC mode 0=Fast, 1=Normal, 2=Filtered. A Measure... call waits until the ADC is done.
SlaveStatus_t ClearAUXCMD(void);
SlaveStatus_t MeasureCellsCmd_All_NoDis(const uint8_t MD);      // clears the cell registers first
SlaveStatus_t MeasureAUXCmd_All(const uint8_t MD);              // clears the AUX registers first
SlaveStatus_t MeasureAUXCmd(const uint8_t MD, const uint8_t CHG);   // does not clear. CHG: 0 = all, AUX_CHG_REF2ND = only the 2nd reference
SlaveStatus_t MeasureSTATCmd_All(const uint8_t MD);             // clears the status registers first

#define AUX_CHG_REF2ND  6U

// Raw ADC words, NUMBER_OF_CELLS_SLAVES values. ADC_NO_DATA = not converted (the caller checks).
SlaveStatus_t GetVoltageReadings(uint16_t * const CellVolt);

// Reads the AUX registers. GPIO_Data = NUMBER_OF_GPIOS_SLAVES values, ADC_NO_DATA = not converted, can be NULL.
// Also updates the 2nd reference copy. SLAVE_ERR_NO_DATA if the 2nd reference was not converted (the copy stays as it was).
SlaveStatus_t GetAUXReadings(uint16_t * const GPIO_Data);
void          GetRef2ndRaw(uint16_t * const ref2nd);        // NUMBER_OF_SLAVE_BOARDS_TOTAL values, last good reading, ADC_NO_DATA before the first one

// ADC word -> real units. A word that is ADC_NO_DATA gives NAN.
float Slave_ADC2Volt(const uint16_t ADC);
void  Slave_ADC2Volts_arr(const uint16_t ADC_in[], float Volts_out[], const size_t count);
float Slave_ADC2Celsius(const uint16_t ADC);
float Slave_SC_ADC2Volt(const uint16_t ADC_Word);           // sum of cells

#endif /* PHANTOM_DRIVERS_INCLUDE_SlaveCommunication_FUNCTIONS_H_ */
