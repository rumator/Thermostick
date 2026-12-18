#pragma once
#include "store.h"

#define TS_PAGE 128u
#define TS_PER_PAGE 26u
typedef struct {
    ts_memory mem;
    uint32_t first, pages, sequence, samples;
    uint32_t last_time, interval;
    unsigned used;
    bool closed;
#ifdef TS_FLASH
    const uint16_t *starts;
    uint32_t last_utc,low_page,high_page;
    unsigned session,writing,split,words,buffer,pending;
    bool compact,new_run,damaged;

#endif
} ts_log;
typedef struct { uint32_t time; int16_t tenths;
#ifdef TS_FLASH
    uint16_t session;
#endif
} ts_sample;
enum ts_log_result { LOG_OK, LOG_FULL, LOG_ERROR };

#ifdef TS_FLASH
bool ts_flush(ts_log *);
bool ts_extrema(ts_log *,int16_t *,int16_t *);
bool ts_update_bounds(ts_log *,unsigned,int16_t,int16_t *,int16_t *);
typedef struct {const uint8_t *page;unsigned count;} ts_read_cache;
bool ts_cached_sample(const ts_log *,uint32_t,ts_sample *,ts_read_cache *);
bool ts_index(ts_log *,uint16_t *,unsigned);
#endif
bool ts_log_open(ts_log *, ts_memory);
enum ts_log_result ts_append(ts_log *, uint32_t utc, int16_t tenths, uint32_t interval, bool circular);
bool ts_sample_at(const ts_log *, uint32_t index, ts_sample *);
