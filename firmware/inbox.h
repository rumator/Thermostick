#pragma once
#include "disk.h"

/* A constrained copy-on-write overlay. Disconnect without eject discards it.
   Metadata and transient writes only. File data never triggers commands. */
#ifdef TS_FLASH
#define TS_CACHE 17
#else
#define TS_CACHE 18
#endif
typedef struct {
    const ts_disk *disk;
    uint8_t root[1024];
    uint16_t cluster[TS_CACHE];
    uint8_t buffer[TS_CACHE][512];
    struct {uint16_t index,value;} delta[128];
    unsigned changes;
    bool failed,closed;
    uint8_t flags;
} ts_inbox;

enum ts_import { ACCEPTED, NO_CHANGE, BAD_MEDIA, BAD_CONFIG, BAD_TIME, STORE_FAILURE };
bool ts_inbox_begin(ts_inbox *,const ts_disk *);
bool ts_read(ts_inbox *,unsigned,uint8_t *);
bool ts_write(ts_inbox *,unsigned,const uint8_t *);
enum ts_import ts_eject(ts_inbox *,ts_recorder *,uint32_t *clock_request,ts_error *);
