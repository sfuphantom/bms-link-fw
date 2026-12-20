/*
 * LogData.c
 *
 *  A section copies the compressed buffers of LogInputs_t into the frame with Put_Bytes.
 *  It has to write exactly the len in the sections[] table. The Python side has a decoder
 *  for each section, with the same sizes and scales (the scales are in the module headers).
 */

#include <string.h>

#include "PhantomAlgorithms.h"
#include "LogData.h"

#define SECTION_HEADER_LEN  3           // id, length (2)

#define LEN_CELL_VOLT       CELL_VOLTAGE_COMPRESSED_BYTES
#define LEN_CELL_TEMP       CELL_TEMP_COMPRESSED_BYTES
#define LEN_CELL_RES        CELL_RESISTANCE_COMPRESSED_BYTES
#define LEN_CELL_SOC        CELL_SOC_COMPRESSED_BYTES
#define LEN_PACK            (PACK_VOLTAGE_COMPRESSED_BYTES + PACK_CURRENT_COMPRESSED_BYTES + PACK_SOC_COMPRESSED_BYTES + PACK_RESISTANCE_COMPRESSED_BYTES)
#define LEN_IMD             IMD_COMPRESSED_BYTES
#define LEN_CHARGER         CHARGER_COMPRESSED_BYTES
#define LEN_SLAVE_STATE     SLAVE_STATE_COMPRESSED_BYTES
#define LEN_FANS            FANS_COMPRESSED_BYTES
#define LEN_PWM             BALANCE_COMPRESSED_BYTES
#define LEN_BMS_STATE       (BMS_STATE_COMPRESSED_BYTES + CONTACTORS_COMPRESSED_BYTES + FAULT_FLAGS_COMPRESSED_BYTES)

#define CHECK_LEN(name)     STATIC_ASSERT(LEN_##name <= SERIAL_SECTION_MAX, section_##name##_is_longer_than_SERIAL_SECTION_MAX)
CHECK_LEN(CELL_VOLT);
CHECK_LEN(CELL_TEMP);
CHECK_LEN(CELL_RES);
CHECK_LEN(CELL_SOC);
CHECK_LEN(PACK);
CHECK_LEN(IMD);
CHECK_LEN(CHARGER);
CHECK_LEN(SLAVE_STATE);
CHECK_LEN(FANS);
CHECK_LEN(PWM);
CHECK_LEN(BMS_STATE);

static SerialStats_t stats;

//------------------------------------------------------------------------------------
// Writer. Put_Bytes adds to buf. A write that does not fit is skipped and sets overflow.
//------------------------------------------------------------------------------------
typedef struct {
    uint8_t * const buf;
    const uint16_t  cap;
    uint16_t        len;
    bool            overflow;
} ByteWriter_t;

static void Put_Bytes(ByteWriter_t * const w, const uint8_t * const src, const size_t n){
    if (w->overflow || (w->len + n) > w->cap) {
        w->overflow = true;
        return;
    }
    memcpy(&w->buf[w->len], src, n);
    w->len += (uint16_t)n;
}

#define PUT(w, member)  Put_Bytes((w), (member), sizeof(member))

//------------------------------------------------------------------------------------
// Sections
//------------------------------------------------------------------------------------
static void Section_CellVolt(ByteWriter_t * const w, const LogInputs_t * const in){   PUT(w, in->cellVolt); }
static void Section_CellTemp(ByteWriter_t * const w, const LogInputs_t * const in){   PUT(w, in->cellTemp); }
static void Section_CellRes(ByteWriter_t * const w, const LogInputs_t * const in){    PUT(w, in->cellRes); }
static void Section_CellSOC(ByteWriter_t * const w, const LogInputs_t * const in){    PUT(w, in->cellSOC); }

static void Section_Pack(ByteWriter_t * const w, const LogInputs_t * const in){
    PUT(w, in->packVolt);
    PUT(w, in->packCurrent);
    PUT(w, in->packSOC);
    PUT(w, in->packRes);
}

static void Section_Imd(ByteWriter_t * const w, const LogInputs_t * const in){        PUT(w, in->imd); }
static void Section_Charger(ByteWriter_t * const w, const LogInputs_t * const in){    PUT(w, in->charger); }
static void Section_SlaveState(ByteWriter_t * const w, const LogInputs_t * const in){ PUT(w, in->slaveState); }
static void Section_Fans(ByteWriter_t * const w, const LogInputs_t * const in){       PUT(w, in->fans); }
static void Section_Pwm(ByteWriter_t * const w, const LogInputs_t * const in){        PUT(w, in->balance); }

static void Section_BmsState(ByteWriter_t * const w, const LogInputs_t * const in){
    PUT(w, in->bmsState);
    PUT(w, in->contactors);
    PUT(w, in->faultFlags);
}

//------------------------------------------------------------------------------------
// Order here = order on the wire. enabled is the start up value, Serial_EnableSection() changes it.
// A new section needs: an id in SectionId_t, a LEN_ macro, a member in LogInputs_t, a Section_ function,
// a line here and a Section(...) in uart_receiver.py.
//------------------------------------------------------------------------------------
typedef struct {
    const SectionId_t id;
    volatile bool     enabled;
    const uint16_t    len;                              // bytes the section writes
    void            (*const write)(ByteWriter_t * const w, const LogInputs_t * const in);
} Section_t;

static Section_t sections[] = {
    { SEC_CELL_VOLT,   true,  LEN_CELL_VOLT,   Section_CellVolt   },
    { SEC_CELL_TEMP,   false, LEN_CELL_TEMP,   Section_CellTemp   },
    { SEC_CELL_RES,    false, LEN_CELL_RES,    Section_CellRes    },
    { SEC_CELL_SOC,    false, LEN_CELL_SOC,    Section_CellSOC    },
    { SEC_PACK,        false, LEN_PACK,        Section_Pack       },
    { SEC_IMD,         false, LEN_IMD,         Section_Imd        },
    { SEC_CHARGER,     false, LEN_CHARGER,     Section_Charger    },
    { SEC_SLAVE_STATE, true,  LEN_SLAVE_STATE, Section_SlaveState },
    { SEC_FANS,        false, LEN_FANS,        Section_Fans       },
    { SEC_PWM,         true,  LEN_PWM,         Section_Pwm        },
    { SEC_BMS_STATE,   false, LEN_BMS_STATE,   Section_BmsState   },
};

// Puts [id][len][data] in buf. Returns the number of bytes in buf.
static uint16_t Section_Build(const Section_t * const s, const LogInputs_t * const in, uint8_t * const buf){
    uint8_t * const data = &buf[SECTION_HEADER_LEN];
    ByteWriter_t w = { data, s->len, 0, false };

    buf[0] = (uint8_t)s->id;
    write_u16_BE(&buf[1], s->len);
    s->write(&w, in);

    if (w.overflow || w.len != s->len) {        // the frame length was already sent, so keep the size and zero it
        memset(data, 0, s->len);
        stats.sizeMismatch++;
        stats.badSection = (uint8_t)s->id;
    }
    return (uint16_t)(SECTION_HEADER_LEN + s->len);
}

void SendDataRoutine_Serial(const LogInputs_t * const in){
    bool     send[ARRAY_LEN(sections)];         // one copy, so the length and the sections agree
    uint8_t  buf[SECTION_HEADER_LEN + SERIAL_SECTION_MAX];
    uint16_t bodyLen = 0;
    size_t   i;

    for (i = 0; i < ARRAY_LEN(sections); i++) {
        send[i] = sections[i].enabled;
        if (send[i]) bodyLen += SECTION_HEADER_LEN + sections[i].len;
    }

    if (!Serial_FrameStart(MSG_DATA, bodyLen)) return;
    for (i = 0; i < ARRAY_LEN(sections); i++) {
        if (send[i]) Serial_FrameSend(buf, Section_Build(&sections[i], in, buf));
    }
    Serial_FrameEnd();
}

void Serial_EnableSection(const SectionId_t id, const bool enable){
    size_t i;

    for (i = 0; i < ARRAY_LEN(sections); i++) {
        if (sections[i].id == id) sections[i].enabled = enable;
    }
}

const SerialStats_t * Serial_GetStats(void){
    stats.framesDropped = Serial_GetDroppedFrames();
    return &stats;
}
