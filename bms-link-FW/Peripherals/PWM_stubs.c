/*
 * PWM_stubs.c
 *
 * Hardware-specific PWM implementation (HET out, eCAP in).
 * The ONLY PWM file including HALCoGen headers.
 */

#include <stddef.h>
#include "Hardware_Select.h"
#include "PWM_stubs.h"
#include "Stub_Pins.h"

#if BOARD == BOARD_TMS570_HW

#include "het.h"
#include "ecap.h"
#include "system.h"

#define ECAP_COUNTS_PER_SEC     ((float)(VCLK4_FREQ * 1000000.0F))

static bool     s_pwmStarted[PWM_WRITE_COUNT];
static uint32_t s_pwmFreqHz[PWM_WRITE_COUNT];

static hetRAMBASE_t *hetRamForInstance(const uint8_t instance)
{
    if (instance == 1U) { return hetRAM1; }
    if (instance == 2U) { return hetRAM2; }
    return NULL;
}

static ecapBASE_t *ecapRegForInstance(const uint8_t instance)
{
    static ecapBASE_t * const regs[6U] = {
        ecapREG1, ecapREG2, ecapREG3, ecapREG4, ecapREG5, ecapREG6
    };
    if ((instance < 1U) || (instance > 6U)) {
        return NULL;
    }
    return regs[instance - 1U];
}

static bool ecapReadRaw(const PwmReadName_t name, uint32_t * const highOut, uint32_t * const periodOut)
{
    const PwmReadHw_t * const hw = alloc_pwmReadHw(name);
    if (hw == NULL) {
        return false;
    }

    ecapBASE_t * const reg = ecapRegForInstance(hw->ecapInstance);
    if (reg == NULL) {
        return false;
    }

    const uint32_t c1 = ecapGetCAP1(reg);
    const uint32_t c2 = ecapGetCAP2(reg);
    const uint32_t c3 = ecapGetCAP3(reg);

    /* Unsigned subtraction handles counter wrap */
    const uint32_t high   = c2 - c1;
    const uint32_t period = c3 - c1;

    if ((high == 0U) || (high >= period)) {
        return false;
    }

    *highOut   = high;
    *periodOut = period;
    return true;
}

void pwmHw_init(void)
{
    size_t i;
    for (i = 0U; i < (size_t)PWM_WRITE_COUNT; i++) {
        s_pwmStarted[i] = false;
        s_pwmFreqHz[i]  = 0U;
    }
    hetInit();
    ecapInit();
}

void pwmHw_write(const PwmWriteName_t name, const uint8_t dutyPct, const uint32_t freqHz)
{
    const PwmWriteHw_t * const hw = alloc_pwmWriteHw(name);
    if (hw == NULL) {
        return;
    }

    hetRAMBASE_t * const ram = hetRamForInstance(hw->hetInstance);
    if (ram == NULL) {
        return;
    }

    const uint8_t safeDuty = (dutyPct > 100U) ? 100U : dutyPct;

    if (!s_pwmStarted[name] || ((freqHz != 0U) && (freqHz != s_pwmFreqHz[name]))) {
        if (freqHz == 0U) {
            return;
        }
        hetSIGNAL_t signal;
        signal.duty   = (uint32)safeDuty;
        signal.period = 1000000.0 / (double)freqHz;

        pwmSetSignal(ram, (uint32)hw->channel, signal);
        if (!s_pwmStarted[name]) {
            pwmStart(ram, (uint32)hw->channel);
            s_pwmStarted[name] = true;
        }
        s_pwmFreqHz[name] = freqHz;
    } else {
        pwmSetDuty(ram, (uint32)hw->channel, (uint32)safeDuty);
    }
}

bool pwmHw_readDuty(const PwmReadName_t name, float * const duty)
{
    uint32_t high;
    uint32_t period;

    if (!ecapReadRaw(name, &high, &period)) {
        return false;
    }
    if (duty != NULL) {
        *duty = 100.0f * (float)high / (float)period;
    }
    return true;
}

bool pwmHw_readFreq(const PwmReadName_t name, float * const freq)
{
    uint32_t high;
    uint32_t period;

    if (!ecapReadRaw(name, &high, &period)) {
        return false;
    }
    if (freq != NULL) {
        *freq = ECAP_COUNTS_PER_SEC / (float)period;
    }
    return true;
}

#elif BOARD == BOARD_STM32_HW
  #error "STM32 PWM stubs not implemented"
#elif BOARD == BOARD_SIL
  #error "SIL PWM stubs not implemented"
#else
  #error "Unknown BOARD"
#endif
