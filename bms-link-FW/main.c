#include "sys_common.h"
#include "system.h"

#include "BMS_Routines.h"
#include "BMS_Tasks.h"

#include "PhantomAlgorithms.h"
#include "PhantomTimers.h"

#include "Fault_handler.h"

#include "BatteryVoltage.h"
#include "SlaveState.h"
#include "Balance.h"
#include "CellVoltages.h"

bool clearFault = true;

typedef struct {
    float MaxCellVolt_f; 
    float AvgCellVolt_f; 
    float MinCellVolt_f;

    float VoltCells[NUMBER_OF_CELLS_SERIES];
    bool Cell_DCC[NUMBER_OF_CELLS_SERIES];

    float tempChip[NUMBER_OF_SLAVE_BOARDS_TOTAL];
    float BatVolt;
    // ticks_t tic, 
    // ticks_t toc,
    
} main_debugging_t;
main_debugging_t main_debugging;

void main(void)
{
    init_BMS_system();
//    restart_BMS_system();

//    hetREG1->DIR &= ~(1 << GIO_START_CHARGING_BIT);
//    hetREG1->DIR &= ~(1 << GIO_DEGUBING_BIT1);
//    hetREG1->DIR |=  (1 << GIO_BMS_FAULT_BIT);
//
//    hetREG1->PULDIS &= ~(1 << GIO_START_CHARGING_BIT);  // enable pull
//    hetREG1->PULDIS &= ~(1 << GIO_DEGUBING_BIT1);  // enable pull
//    hetREG1->PULDIS &= ~(1 << GIO_BMS_FAULT_BIT);  // enable pull
//
//    hetREG1->PSL    &= ~(1 << GIO_START_CHARGING_BIT);  // pull-down (0), pick based on your circuit
//    hetREG1->PSL    &= ~(1 << GIO_DEGUBING_BIT1);  // pull-down (0), pick based on your circuit
//    hetREG1->PSL    |=  (1 << GIO_BMS_FAULT_BIT);  // pull-up (1) or

//    hetREG1->PSL    &= ~(1 << GIO_BMS_FAULT_BIT);  // pull-down (0), pick based on your circuit

//    gioSetDirection(hetPORT1, 1U<<GIO_START_CHARGING_BIT);

    
    Periodic_t debug_tick = { ticks_make(0,2.9,0,0,0), 0};
    volatile TimingStats_t MeasureCellVoltageStats, CheckSlaveFlagsStats, SetBalanceRateStats;
    
    restart_BMS_system();
    // while(1){
    for(volatile int i = 0; true; i++){
        Do_BMS_Tasks();

        if(periodic_due(&debug_tick)){
            main_debugging.MaxCellVolt_f = CellVoltages_GetMax();  
            main_debugging.AvgCellVolt_f = CellVoltages_GetAvg();
            main_debugging.MinCellVolt_f = CellVoltages_GetMin();

            CellVoltages_Get(main_debugging.VoltCells);
            Balance_GetDrain(main_debugging.Cell_DCC);

            SlaveState_GetBoardTempC(main_debugging.tempChip);
            main_debugging.BatVolt = BatteryVoltage_Get();

            MeasureCellVoltageStats = BMSTask_GetStats(TASK_CELL_VOLTAGE);
            SetBalanceRateStats     = BMSTask_GetStats(TASK_BALANCE);
            CheckSlaveFlagsStats    = BMSTask_GetStats(TASK_SLAVE_FLAGS);
            i=0;
        }
    }    
}
