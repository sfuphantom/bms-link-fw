/*
 * SlaveState.c
 */
#include <string.h>
#include "SlaveState.h"
#include "SlaveCommunication_Functions.h"
#include "SPI_helpers.h"
#include "PhantomAlgorithms.h"

#define CFG_BYTES       BYTES_PER_REG_GROUP                                             // CFGR0..CFGR5
#define STAT_BYTES      (NUMBER_OF_STAT_REG_GROUPS_PER_BOARD * BYTES_PER_REG_GROUP)     // STATA + STATB

// CFGR0: GPIO5..1 in bits 7:3, REFON bit 2, DTEN bit 1 (read only), ADCOPT bit 0
// CFGR1: VUV[7:0]   CFGR2: VOV[3:0] in 7:4, VUV[11:8] in 3:0   CFGR3: VOV[11:4]
// CFGR4: DCC8..1    CFGR5: DCTO in 7:4 (read = time left), DCC12..9 in 3:0
#define CFGR0_GPIO_OFF  0xF8U       // 1 = pull-down off
#define CFGR0_REFON     0x04U
#define CFGR0_DTEN      0x02U
#define CFGR5_DCTO      0xF0U

// STATA: SC, ITMP, VA (words, little endian)  STATB: VD, C1UV..C12OV (3 bytes, UV = even bit, OV = odd bit), flags
#define STAT_SC         0U
#define STAT_ITMP       2U
#define STAT_VA         4U
#define STAT_VD         6U
#define STAT_UVOV       8U
#define STAT_FLAGS      11U         // THSD bit 0, MUXFAIL bit 1
#define FLAG_THSD       0x01U
#define FLAG_MUXFAIL    0x02U

typedef char CfgRaw[(NUMBER_OF_CONFIG_BYTES_SLAVES == NUMBER_OF_SLAVE_BOARDS_TOTAL * CFG_BYTES) ? 1 : -1];
typedef char StatRaw[(NUMBER_OF_STAT_BYTES_SLAVES == NUMBER_OF_SLAVE_BOARDS_TOTAL * STAT_BYTES) ? 1 : -1];
typedef char DccFits[(CELLS_PER_SLAVE_BOARD <= 12) ? 1 : -1];

static uint8_t  cfg[NUMBER_OF_SLAVE_BOARDS_TOTAL][CFG_BYTES];       // what is written next
static uint8_t  stat[NUMBER_OF_SLAVE_BOARDS_TOTAL][STAT_BYTES];
static uint16_t ref2nd[NUMBER_OF_SLAVE_BOARDS_TOTAL];               // raw ADC, own copy of the one in SlaveCommunication_Functions

void SlaveState_Init(void){
    memset(cfg, 0, sizeof(cfg));
    memset(stat, SPI_DUMMY_BYTE, sizeof(stat));                     // reads as "no data" (NAN) until the first read
    arr_u16_fill(ref2nd, NUMBER_OF_SLAVE_BOARDS_TOTAL, ADC_NO_DATA);
}

//---------------------------------------------------------------------------------------------------------
// Config
//---------------------------------------------------------------------------------------------------------
static void setVUV(uint8_t * const c, const uint16_t v){
    c[1] = (uint8_t)(v & 0xFFU);
    c[2] = (uint8_t)((c[2] & 0xF0U) | ((v >> 8U) & 0x0FU));
}
static void setVOV(uint8_t * const c, const uint16_t v){
    c[2] = (uint8_t)((c[2] & 0x0FU) | ((v & 0x0FU) << 4U));
    c[3] = (uint8_t)((v >> 4U) & 0xFFU);
}
static void setDCC(uint8_t * const c, const uint16_t v){
    c[4] = (uint8_t)(v & 0xFFU);
    c[5] = (uint8_t)((c[5] & 0xF0U) | ((v >> 8U) & 0x0FU));
}

// A read gives back something else than what was written for DTEN (the pin), the GPIOs (the pin
// levels) and DCTO (the time that is left). Those are not compared.
static bool configMatches(const uint8_t * const wrote, const uint8_t * const read){
    uint8_t a[CFG_BYTES], b[CFG_BYTES];

    memcpy(a, wrote, CFG_BYTES);
    memcpy(b, read,  CFG_BYTES);
    a[0] &= (uint8_t)~(CFGR0_GPIO_OFF | CFGR0_DTEN);    b[0] &= (uint8_t)~(CFGR0_GPIO_OFF | CFGR0_DTEN);
    a[5] &= (uint8_t)~CFGR5_DCTO;                       b[5] &= (uint8_t)~CFGR5_DCTO;
    return arr_u8_equal(a, b, CFG_BYTES);
}

static SlaveStatus_t writeConfig(void){
    const uint16_t cmds[NUMBER_OF_CONFIG_REG_GROUPS_PER_BOARD] = {LTC6811_WRCFGA};

    return WriteMultiRegGroups(cmds, NUMBER_OF_CONFIG_REG_GROUPS_PER_BOARD, &cfg[0][0]);
}

static SlaveStatus_t writeThenReadConfig(void){
    uint8_t readBack[NUMBER_OF_SLAVE_BOARDS_TOTAL][CFG_BYTES];
    const uint16_t cmds[NUMBER_OF_CONFIG_REG_GROUPS_PER_BOARD] = {LTC6811_RDCFGA};
    SlaveStatus_t status = SLAVE_ERR_MISMATCH;

    for(uint8_t attempt = 0; attempt < SLAVE_NUMBER_OF_FAILS_ALLOWED; attempt++){
        status = writeConfig();
        if(status == SLAVE_OK){ status = ReadMultiRegGroups(cmds, NUMBER_OF_CONFIG_REG_GROUPS_PER_BOARD, &readBack[0][0]); }

        if(status == SLAVE_OK){
            for(uint8_t board = 0; board < NUMBER_OF_SLAVE_BOARDS_TOTAL; board++){
                if(!configMatches(cfg[board], readBack[board])){
                    status = Slave_NoteError(SLAVE_ERR_MISMATCH);
                    break;
                }
            }
        }

        if(status == SLAVE_OK){ return SLAVE_OK; }
        if(status != SLAVE_ERR_PEC && status != SLAVE_ERR_MISMATCH){ return status; }   // only these are worth a retry
    }
    return status;
}

SlaveStatus_t SlaveState_InitConfig(void){
    for(uint8_t i = 0; i < NUMBER_OF_SLAVE_BOARDS_TOTAL; i++){
        memset(cfg[i], 0, CFG_BYTES);
        cfg[i][0] = CFGR0_GPIO_OFF | CFGR0_REFON;       // ADCOPT 0
        setDCC(cfg[i], 0x000);
        setVUV(cfg[i], UNDER_VOLTAGE_CONFIG);
        setVOV(cfg[i], OVER_VOLTAGE_CONFIG);
    }
    return writeThenReadConfig();
}

SlaveStatus_t SlaveState_WriteDCC(const bool * const drain, const size_t count){
    for(uint8_t board = 0; board < NUMBER_OF_SLAVE_BOARDS_TOTAL; board++){
        uint16_t DCC = 0;

        for(uint8_t cell = 0; cell < CELLS_PER_SLAVE_BOARD; cell++){
            const size_t idx = (size_t)board * CELLS_PER_SLAVE_BOARD + cell;
            if(idx < count && drain[idx]){ BIT_SET(DCC, cell); }
        }
        setDCC(cfg[board], DCC);
    }
    return writeConfig();
}

//---------------------------------------------------------------------------------------------------------
// Status
//---------------------------------------------------------------------------------------------------------
static uint16_t statWord(const uint8_t board, const uint8_t offset){
    return read_u16_LE(&stat[board][offset]);
}

// Per cell the flags are UV (even bit) and OV (odd bit). offset 0 gives the UV flags, 1 the OV flags.
static uint16_t cellFlags(const uint8_t board, const uint8_t offset){
    const uint8_t * const f = &stat[board][STAT_UVOV];
    const uint32_t both = (uint32_t)f[0] | ((uint32_t)f[1] << 8U) | ((uint32_t)f[2] << 16U);
    uint16_t flags = 0;

    for(uint8_t cell = 0; cell < CELLS_PER_SLAVE_BOARD; cell++){
        flags |= (uint16_t)(((both >> (2U*cell + offset)) & 0x1U) << cell);
    }
    return flags;
}

static uint16_t boardFaults(const uint8_t board){
    const uint8_t flags = stat[board][STAT_FLAGS];
    uint16_t faults = 0;

#warning The OV, UV, THSD and MUXFAIL checks below raise a fault when the chip flag is 0 (kept from the old code). The datasheet says 1 = over / under / shutdown / failed, so they probably trip all the time in normal operation. Check this on hardware.
    if(cellFlags(board, 1U) == 0)   { BIT_SET(faults, BAD_OV_flags); }
    if(cellFlags(board, 0U) == 0)   { BIT_SET(faults, BAD_UV_flags); }
    if(!(flags & FLAG_THSD))        { BIT_SET(faults, BAD_THSD); }
    if(!(flags & FLAG_MUXFAIL))     { BIT_SET(faults, BAD_MUXFAIL); }

    if(isNotBetween_CC(statWord(board, STAT_ITMP), MIN_INTERNAL_DIE_TEMPERATURE_FLAG, MAX_INTERNAL_DIE_TEMPERATURE_FLAG)){
        BIT_SET(faults, BAD_ITMP);
    }
    if(isNotBetween_CC(statWord(board, STAT_VA), MIN_ANALOG_POWER_SUPPLY_VOLTAGE_FLAG, MAX_ANALOG_POWER_SUPPLY_VOLTAGE_FLAG)){
        BIT_SET(faults, BAD_VA);
    }
    if(isNotBetween_CC(statWord(board, STAT_VD), MIN_DIGITAL_POWER_SUPPLY_VOLTAGE_FLAG, MAX_DIGITAL_POWER_SUPPLY_VOLTAGE_FLAG)){
        BIT_SET(faults, BAD_VD);
    }
#if !USE_ANILOG_GPIO
    if(isNotBetween_CC(ref2nd[board], MIN_2ND_REFERENCE_VOLTAGE_FLAG, MAX_2ND_REFERENCE_VOLTAGE_FLAG)){
        BIT_SET(faults, BAD_REF2ND);
    }
#endif
    return faults;
}

#if !USE_ANILOG_GPIO
static SlaveStatus_t readRef2nd(void){
    SlaveStatus_t status = ClearAUXCMD();

    if(status == SLAVE_OK){ status = MeasureAUXCmd(ADC_MEASURE_MODE, AUX_CHG_REF2ND); }
    if(status == SLAVE_OK){ status = GetAUXReadings(NULL); }
    if(status == SLAVE_OK){ GetRef2ndRaw(ref2nd); }
    return status;
}
#endif

static SlaveStatus_t readStatus(void){
    uint8_t raw[NUMBER_OF_STAT_BYTES_SLAVES];
    const uint16_t cmds[NUMBER_OF_STAT_REG_GROUPS_PER_BOARD] = {LTC6811_RDSTATA, LTC6811_RDSTATB};

    const SlaveStatus_t status = ReadMultiRegGroups(cmds, NUMBER_OF_STAT_REG_GROUPS_PER_BOARD, raw);
    if(status != SLAVE_OK){ return status; }

    for(size_t i = 0; i < NUMBER_OF_STAT_BYTES_SLAVES; i += BYTES_PER_REG_GROUP){
        if(arr_u8_all(&raw[i], BYTES_PER_REG_GROUP, isEqual, SPI_DUMMY_BYTE)){
            return Slave_NoteError(SLAVE_ERR_NO_DATA);          // the old status stays
        }
    }
    memcpy(stat, raw, sizeof(raw));
    return SLAVE_OK;
}

SlaveStatus_t SlaveState_Check(uint16_t * const faults){
    SlaveStatus_t status = SLAVE_OK;

#if !USE_ANILOG_GPIO
    status = readRef2nd();                              // the 2nd reference comes with the AUX measurement
#endif
    if(status == SLAVE_OK){ status = MeasureSTATCmd_All(ADC_MEASURE_MODE); }
    if(status == SLAVE_OK){ status = readStatus(); }
    if(status != SLAVE_OK){ return status; }

    uint16_t all = 0;
    for(uint8_t board = 0; board < NUMBER_OF_SLAVE_BOARDS_TOTAL; board++){
        all |= boardFaults(board);
    }
    *faults = all;
    return SLAVE_OK;
}

void SlaveState_GetSC(float * const SC){
    for(uint8_t i = 0; i < NUMBER_OF_SLAVE_BOARDS_TOTAL; i++){
        SC[i] = Slave_SC_ADC2Volt(statWord(i, STAT_SC));
    }
}
void SlaveState_GetBoardTempC(float * const BoardTempC){
    for(uint8_t i = 0; i < NUMBER_OF_SLAVE_BOARDS_TOTAL; i++){
        BoardTempC[i] = Slave_ADC2Celsius(statWord(i, STAT_ITMP));
    }
}
size_t SlaveState_Compress(uint8_t * const buf, const size_t cap){
    if(cap < SLAVE_STATE_COMPRESSED_BYTES){
        return 0;
    }
    memcpy(buf, stat, sizeof(stat));
    return SLAVE_STATE_COMPRESSED_BYTES;
}