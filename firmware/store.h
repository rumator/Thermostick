#pragma once
#include "config.h"
#include <stdbool.h>

/* Capacity in bytes. Each backend must support aligned word writes with readback.
   EEPROM writes replace a word. FLASH erasure is handled by the log layer. */
typedef struct {
    void *context;
    const uint8_t *bytes;
    size_t size;
    bool (*write)(void *, uint32_t offset, uint32_t value);
    bool (*erase)(void *, uint32_t offset);
} ts_memory;

/* Preserve the 0.5 layout. Skip the 0x1400-byte gap before bank two. */
static inline const uint8_t *ts_at(const ts_memory *m,unsigned offset){
#ifdef TS_FLASH
    if((uintptr_t)m->bytes==0x0800fe00u && offset>=0x6e00u)offset+=0x1400u;
#endif
    return m->bytes+offset;
}
typedef enum { SETTINGS, TRIM, SESSION, EVENTS, REGION_COUNT } ts_region;
typedef enum { EMPTY, VALID, DAMAGED, IO_FAILED, UNCHANGED } ts_result;

uint32_t ts_crc32(const void *, size_t);
uint32_t ts_read32(const uint8_t *);
void ts_put32(uint8_t *, uint32_t);
bool ts_word(ts_memory *, uint32_t, uint32_t);
ts_result ts_fetch(const ts_memory *, ts_region, unsigned age, uint8_t *, size_t, uint32_t *);
ts_result ts_commit(ts_memory *, ts_region, const uint8_t *, size_t, uint32_t *);
ts_result ts_load_settings(const ts_memory *, ts_config *, uint32_t *);
ts_result ts_save_settings(ts_memory *, const ts_config *, uint32_t *);
void ts_defaults(ts_config *);
bool ts_config_valid(const ts_config *);
size_t ts_format_config(const ts_config *, char *, size_t);
