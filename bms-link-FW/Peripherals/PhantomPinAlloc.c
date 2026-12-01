/*
 * PhantomPinAlloc.c
 *
 * Board and product pin mappings with compile-time assertions and runtime checks.
 */

#include <stddef.h>
#include "Hardware_Select.h"
#include "PhantomPinAlloc.h"
#include "Stub_Pins.h"

_Static_assert(ADC_NAME_COUNT == ADC_COUNT, "ADC_COUNT mismatch");
_Static_assert(DAC_NAME_COUNT == DAC_COUNT, "DAC_COUNT mismatch");

#if BOARD == BOARD_TMS570_HW

#include "can.h"
#include "het.h"

/* ------------------------------------------------------------------------- */
/* Pin Capability and Package Info Table (TMS570)                            */
/* ------------------------------------------------------------------------- */
typedef struct {
    GioPin_t  pin;
    PinInfo_t info;
} BoardPinEntry_t;

static const BoardPinEntry_t pinTable[] = {
    { PIN_A2,        { 0 /* TODO */, F_GIO | F_BROKEN_OUT } },
    { PIN_A6,        { 0 /* TODO */, F_GIO | F_IRQ | F_BROKEN_OUT } },
    { PIN_A7,        { 0 /* TODO */, F_GIO | F_MOSFET } },
    { PIN_SPI3_CS0,  { 0 /* TODO */, F_GIO } },
    { PIN_SPI3_CS5,  { 0 /* TODO */, F_GIO } },
    { PIN_HET1_4,    { 0 /* TODO */, F_PWM_WRITE } },
    { PIN_HET1_5,    { 0 /* TODO */, F_PWM_WRITE } },
};

const PinInfo_t * pin_getInfo(const GioPin_t pin)
{
    size_t i;
    for (i = 0; i < (sizeof(pinTable) / sizeof(pinTable[0])); i++) {
        if (pinTable[i].pin == pin) {
            return &pinTable[i].info;
        }
    }
    return NULL;
}

/* ------------------------------------------------------------------------- */
/* Product Pin Allocation Tables                                             */
/* ------------------------------------------------------------------------- */
#if PRODUCT == PRODUCT_BMS

static const GioPin_t gioReadRows[GIO_READ_COUNT] = {
    [GIO_READ_IMD_FAULT]  = PIN_A6,
};
_Static_assert((sizeof(gioReadRows) / sizeof(gioReadRows[0])) == GIO_READ_COUNT, "gioReadRows count mismatch");

static const GioPin_t gioWriteRows[GIO_WRITE_COUNT] = {
    [GIO_WRITE_DEBUG]     = PIN_A2,
    [GIO_WRITE_BMS_FAULT] = PIN_A7,
    [GIO_WRITE_IMD_FAULT] = PIN_A6,
    [GIO_WRITE_SLAVE_CS]  = PIN_SPI3_CS0,
    [GIO_WRITE_HV_CS]     = PIN_SPI3_CS5,
};
_Static_assert((sizeof(gioWriteRows) / sizeof(gioWriteRows[0])) == GIO_WRITE_COUNT, "gioWriteRows count mismatch");

GioPin_t alloc_gioReadPin(const GioReadName_t name)
{
    if ((size_t)name >= (size_t)GIO_READ_COUNT) {
        return GIO_PIN_NONE;
    }
    return gioReadRows[name];
}

GioPin_t alloc_gioWritePin(const GioWriteName_t name)
{
    if ((size_t)name >= (size_t)GIO_WRITE_COUNT) {
        return GIO_PIN_NONE;
    }
    return gioWriteRows[name];
}

GioReadName_t alloc_gioReadName(const GioPin_t pin)
{
    size_t i;
    for (i = 0; i < (size_t)GIO_READ_COUNT; i++) {
        if (gioReadRows[i] == pin) {
            return (GioReadName_t)i;
        }
    }
    return GIO_READ_NONE;
}

static const uint32_t canRxHwBoxes[CAN_RX_COUNT] = {
    [CAN_RX_VCU2BMS_DATA]     = canMESSAGE_BOX4,
    [CAN_RX_CHARGER2BMS_DATA] = canMESSAGE_BOX7,
};
_Static_assert((sizeof(canRxHwBoxes) / sizeof(canRxHwBoxes[0])) == CAN_RX_COUNT, "canRxHwBoxes count mismatch");

static const uint32_t canTxHwBoxes[CAN_TX_COUNT] = {
    [CAN_TX_BMS2ALL_FAULT]    = canMESSAGE_BOX1,
    [CAN_TX_BMS2VCU_DATA]     = canMESSAGE_BOX3,
    [CAN_TX_BMS2CHARGER_DATA] = canMESSAGE_BOX6,
};
_Static_assert((sizeof(canTxHwBoxes) / sizeof(canTxHwBoxes[0])) == CAN_TX_COUNT, "canTxHwBoxes count mismatch");

uint32_t alloc_canRxHwBox(const CanRxBox_t box)
{
    if ((size_t)box >= (size_t)CAN_RX_COUNT) {
        return 0U;
    }
    return canRxHwBoxes[box];
}

uint32_t alloc_canTxHwBox(const CanTxBox_t box)
{
    if ((size_t)box >= (size_t)CAN_TX_COUNT) {
        return 0U;
    }
    return canTxHwBoxes[box];
}

CanRxBox_t alloc_canRxBox(const uint32_t hwBox)
{
    size_t i;
    for (i = 0; i < (size_t)CAN_RX_COUNT; i++) {
        if (canRxHwBoxes[i] == hwBox) {
            return (CanRxBox_t)i;
        }
    }
    return CAN_RX_NONE;
}

CanTxBox_t alloc_canTxBox(const uint32_t hwBox)
{
    size_t i;
    for (i = 0; i < (size_t)CAN_TX_COUNT; i++) {
        if (canTxHwBoxes[i] == hwBox) {
            return (CanTxBox_t)i;
        }
    }
    return CAN_TX_NONE;
}

static const PwmWriteHw_t pwmWriteRows[PWM_WRITE_COUNT] = {
    [PWM_WRITE_FAN_0] = { 1U, pwm0, PIN_HET1_4 },
    [PWM_WRITE_FAN_1] = { 1U, pwm1, PIN_HET1_5 },
};
_Static_assert((sizeof(pwmWriteRows) / sizeof(pwmWriteRows[0])) == PWM_WRITE_COUNT, "pwmWriteRows count mismatch");

static const PwmReadHw_t pwmReadRows[PWM_READ_COUNT] = {
    [PWM_READ_IMD_IN] = { 6U, GIO_PIN_NONE },
};
_Static_assert((sizeof(pwmReadRows) / sizeof(pwmReadRows[0])) == PWM_READ_COUNT, "pwmReadRows count mismatch");

const PwmWriteHw_t *alloc_pwmWriteHw(const PwmWriteName_t name)
{
    if ((size_t)name >= (size_t)PWM_WRITE_COUNT) {
        return NULL;
    }
    return &pwmWriteRows[name];
}

const PwmReadHw_t *alloc_pwmReadHw(const PwmReadName_t name)
{
    if ((size_t)name >= (size_t)PWM_READ_COUNT) {
        return NULL;
    }
    return &pwmReadRows[name];
}

#elif PRODUCT == PRODUCT_VCU
  #error "VCU pin allocation not implemented"
#elif PRODUCT == PRODUCT_OTHER
  #error "OTHER pin allocation not implemented"
#else
  #error "Unknown PRODUCT"
#endif

/* ------------------------------------------------------------------------- */
/* Misuse Protection Check (R9)                                              */
/* ------------------------------------------------------------------------- */
bool board_selfCheck(void)
{
    bool ok = true;
    size_t i;

    /* Verify GIO read pins have F_GIO and are not reserved/power */
    for (i = 0; i < (size_t)GIO_READ_COUNT; i++) {
        const GioPin_t pin = alloc_gioReadPin((GioReadName_t)i);
        const PinInfo_t * const info = pin_getInfo(pin);
        if (info == NULL) {
            ok = false;
        } else {
            if ((info->flags & F_GIO) == 0U) { ok = false; }
            if ((info->flags & (F_RESERVED | F_GND | F_POWER)) != 0U) { ok = false; }
        }
    }

    /* Verify GIO write pins have F_GIO and are not reserved/power */
    for (i = 0; i < (size_t)GIO_WRITE_COUNT; i++) {
        const GioPin_t pin = alloc_gioWritePin((GioWriteName_t)i);
        const PinInfo_t * const info = pin_getInfo(pin);
        if (info == NULL) {
            ok = false;
        } else {
            if ((info->flags & F_GIO) == 0U) { ok = false; }
            if ((info->flags & (F_RESERVED | F_GND | F_POWER)) != 0U) { ok = false; }
        }
    }

    /* Verify PWM write pins have F_PWM_WRITE and do not collide with GIO or each other */
    {
        size_t j;
        for (i = 0; i < (size_t)PWM_WRITE_COUNT; i++) {
            const GioPin_t pin = pwmWriteRows[i].pin;
            const PinInfo_t * const info = pin_getInfo(pin);
            if (info == NULL) {
                ok = false;
            } else {
                if ((info->flags & F_PWM_WRITE) == 0U) { ok = false; }
                if ((info->flags & (F_RESERVED | F_GND | F_POWER)) != 0U) { ok = false; }
            }
            for (j = i + 1U; j < (size_t)PWM_WRITE_COUNT; j++) {
                if (pwmWriteRows[j].pin == pin) { ok = false; }
            }
            for (j = 0; j < (size_t)GIO_READ_COUNT; j++) {
                if (alloc_gioReadPin((GioReadName_t)j) == pin) { ok = false; }
            }
            for (j = 0; j < (size_t)GIO_WRITE_COUNT; j++) {
                if (alloc_gioWritePin((GioWriteName_t)j) == pin) { ok = false; }
            }
        }
        for (i = 0; i < (size_t)PWM_READ_COUNT; i++) {
            if ((pwmReadRows[i].ecapInstance < 1U) || (pwmReadRows[i].ecapInstance > 6U)) {
                ok = false;
            }
            for (j = i + 1U; j < (size_t)PWM_READ_COUNT; j++) {
                if (pwmReadRows[i].ecapInstance == pwmReadRows[j].ecapInstance) { ok = false; }
            }
        }
    }

    /* Verify CAN hardware boxes are valid and unique across RX and TX lists */
    {
        size_t j;
        for (i = 0; i < (size_t)CAN_RX_COUNT; i++) {
            if (canRxHwBoxes[i] == 0U) { ok = false; }
            for (j = i + 1U; j < (size_t)CAN_RX_COUNT; j++) {
                if (canRxHwBoxes[i] == canRxHwBoxes[j]) { ok = false; }
            }
            for (j = 0; j < (size_t)CAN_TX_COUNT; j++) {
                if (canRxHwBoxes[i] == canTxHwBoxes[j]) { ok = false; }
            }
        }
        for (i = 0; i < (size_t)CAN_TX_COUNT; i++) {
            if (canTxHwBoxes[i] == 0U) { ok = false; }
            for (j = i + 1U; j < (size_t)CAN_TX_COUNT; j++) {
                if (canTxHwBoxes[i] == canTxHwBoxes[j]) { ok = false; }
            }
        }
    }

    return ok;
}

#elif BOARD == BOARD_STM32_HW
  #error "STM32 PhantomPinAlloc not implemented"
#elif BOARD == BOARD_SIL
  #error "SIL PhantomPinAlloc not implemented"
#else
  #error "Unknown BOARD"
#endif
