#pragma once
#include "inbox.h"

/* Single LUN, full-speed bulk-only transport. One packet per call.
   A USB controller must perform endpoint halt and reset recovery. */
enum ts_phase { WAIT_CBW, DATA_IN, DATA_OUT, SHORT_IN, SEND_CSW, NEED_RESET };
typedef struct {
    ts_inbox *media;
    ts_recorder *recorder;
    enum ts_phase phase;
    uint32_t tag,residue,lba,left,clock_request;
    unsigned cursor;
    uint8_t status,sense,asc;
    ts_error detail;
    enum ts_import imported;
    bool ejected,prevent;
    uint8_t buffer[512];
} ts_msc;
void ts_msc_init(ts_msc *,ts_inbox *,ts_recorder *);
void ts_msc_reset(ts_msc *);
bool ts_msc_out(ts_msc *,const uint8_t *,unsigned);
int ts_msc_in(ts_msc *,uint8_t *);
