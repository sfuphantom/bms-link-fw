/*
 * IMD.c
 */
#include <math.h>
#include "IMD.h"
#include "PhantomAlgorithms.h"
#include "PhantomTimers.h"
#include "IMD_hardware.h"
#include "Phantom_samples.h"
#include "GIO_helpers.h"
#include "Fault_handler.h"


bool readIMDSignal(float * freq, float * duty){
    const uint32 C1 = ecapGetCAP1(IMD_ECAP_REG);
    const uint32 C2 = ecapGetCAP2(IMD_ECAP_REG);
    const uint32 C3 = ecapGetCAP3(IMD_ECAP_REG);

    // unsigned subtraction also works if the counter wrapped
    const uint32 high   = C2 - C1;
    const uint32 period = C3 - C1;

    if (high == 0u || high >= period){
        return false;
    };

    *duty = 100.0f * (float)high / (float)period;
    *freq = ECAP_COUNTS_PER_SEC  / (float)period;

    return true;
}
static bool IMD_Fault_Pin_active(){
    return gio_read(GIO_IMD_FAULT_PIN) == GIO_LOW;
}
//---------------------------------------------------------------------------------------------
static IMDData_t imdData;

void IMD_Init(void){
    // imdData = {
    //     .duty           = NAN,
    //     .freq           = NAN,
    //     .isolation      = NAN,
    //     .resistance     = NAN,
    //     .state          = Undefined_Fault,
    //     ticks           = SAMPLE_NEVER_TICK,
    //     .imdPinActive   = IMD_Fault_Pin_active(),
    // };
    imdData.duty            = NAN;
    imdData.freq            = NAN;
    imdData.isolation       = NAN;
    imdData.resistance      = NAN;
    imdData.state           = Undefined_Fault;
    imdData.ticks           = SAMPLE_NEVER_TICK;
    imdData.imdPinActive    = IMD_Fault_Pin_active();     // IMD pulls it low on a fault

    if (!imdData.imdPinActive){
        IMD_FAULT_GIO_Notification();
    }
}

void IMD_FAULT_GIO_Notification(void){
    Fault_SetIMDState(ISOLATION_UNKNOWN, Undefined_Fault);
}

IMDData_t IMD_GetData(void){
    return imdData;
}

// Frequency picks the state (10 Hz steps, bounds are the middle between them). The duty only
// matters for the 30/40/50 Hz states. Duty windows are the datasheet ones plus IMD_DUTY_TOL_PERCENT.
IMDStateEnum IMD_CalcState(const float duty, const float freq){
    if (freq < IMD_FREQ_UP_SHORT_HZ)  return Short_Circuit;             //  0 Hz
    if (freq < IMD_FREQ_UP_NORMAL_HZ) return Normal_Condition;          // 10 Hz
    if (freq < IMD_FREQ_UP_UNDERV_HZ) return Undervoltage_Condition;    // 20 Hz

    if (freq < IMD_FREQ_UP_SST_HZ){                                     // 30 Hz
        if (isBetween_CC(duty, IMD_DUTY_SST_GOOD_MIN, IMD_DUTY_SST_GOOD_MAX)) return Speed_Start_Measurement_Good;
        if (isBetween_CC(duty, IMD_DUTY_SST_BAD_MIN,  IMD_DUTY_SST_BAD_MAX))  return Speed_Start_Measurement_Bad;
        return Undefined_Fault;
    }
    if (freq < IMD_FREQ_UP_EARTH_HZ){                                   // 40 Hz and 50 Hz
        if (!isBetween_CC(duty, IMD_DUTY_ERR_MIN, IMD_DUTY_ERR_MAX)) return Undefined_Fault;
        return (freq < IMD_FREQ_UP_DEVICE_ERR_HZ) ? Device_Error : Connection_Fault_Earth;
    }
    return Undefined_Fault;
}

uint8_t IMD_CalcIsolation(const float duty){
    if (duty < IMD_DS_PWM_DUTY_MIN_PERCENT || duty > IMD_DS_PWM_DUTY_MAX_PERCENT){
        return ISOLATION_UNKNOWN;
    }
    return (uint8_t)roundf(IMD_ISOLATION_FIT_OFFSET - IMD_ISOLATION_FIT_SLOPE * duty);   // not a datasheet value
}

float IMD_CalcResistance(const float duty){
    if (duty <= IMD_DS_PWM_DUTY_MIN_PERCENT){
        return IMD_RESISTANCE_MAX_kOHM;
    }
    if (duty >= IMD_DS_PWM_DUTY_MAX_PERCENT){
        return 0.0f;
    }
    return fminf(IMD_DUTY_TO_RES_kOHM(duty), IMD_RESISTANCE_MAX_kOHM);   // datasheet equation
}

//IMDData_t IMD_CalcData(const float duty, const float freq){
//    IMDData_t data;
//    data.duty       = duty;
//    data.freq       = freq;
//    data.resistance = IMD_CalcResistance(duty);
//    data.isolation  = IMD_CalcIsolation(duty);
//    return data;
//}

//---------------------------------------------------------------------------------------------------------
bool IMD_HasFault(const float duty, const float freq, const float resistance, const float isolation, const IMDStateEnum state){
    // only these two states are OK, change here if undervoltage should not be a fault
    if (state != Normal_Condition && state != Speed_Start_Measurement_Good){
        return true;
    }
    return  isolation  < MIN_IMD_ISOLATION_PERCENT ||
            isolation  > MAX_IMD_ISOLATION_PERCENT ||     // also catches ISOLATION_UNKNOWN
            duty       > MAX_IMD_DUTY_PERCENT      ||
            resistance < IMD_FAULT_RESISTANCE_kOHM;    // MIN_IMD_RESISTANCE_kOHM (per volt) x max TS voltage
}

//---------------------------------------------------------------------------------------------------------

bool IMD_Update(bool * const fault){
    IMDData_t imd;

    if(!readIMDSignal(&imd.freq, &imd.duty)){
        return false;
    }
    imd.resistance   = IMD_CalcResistance(imd.duty);
    imd.isolation    = IMD_CalcIsolation(imd.duty);
    imd.state        = IMD_CalcState(imd.duty, imd.freq);
    imd.ticks        = getNow_tick();

    imd.imdPinActive = IMD_Fault_Pin_active();

    imdData          = imd;

    *fault = IMD_HasFault(imd.duty, imd.freq, imd.resistance, imd.isolation, imd.state);
    return true;
}

#warning IMD_Compress: not compressed, the 4 floats are sent as they are
size_t IMD_Compress(uint8_t * const buf, const size_t cap){
    if(cap < IMD_COMPRESSED_BYTES){
        return 0;
    }
    const uint8_t duty8 = (uint8_t) (imdData.duty * 2);
    const uint8_t freq8 = (uint8_t) (imdData.freq * 4);
    
    return IMD_COMPRESSED_BYTES;
}
