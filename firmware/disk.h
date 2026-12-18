#pragma once
#include "recorder.h"
/* FAT16 snapshot. A transport must freeze the backing log while mounted. */
#ifdef TS_FLASH
#define FAT_N 81u
#define TS_CLUSTERS 20480u
void ts_datetime(unsigned utc,unsigned *dr,unsigned *tr);
#else
#define FAT_N 17u
#define TS_CLUSTERS 4096u
#endif
#define ROOT_LBA (2*FAT_N+1)
#define TS_SECTORS (ROOT_LBA+2+TS_CLUSTERS)
typedef struct {
    const ts_recorder *source;
    const uint8_t *html;
    uint32_t html_size, config_size, status_size, csv_size;
#ifdef TS_FLASH
    unsigned diag[14],relative;
    uint8_t sep,dot;
#endif
    char config[768], status[512];
} ts_disk;
bool ts_mount(ts_disk *,const ts_recorder *,const uint8_t *html,uint32_t size);
bool ts_sector(const ts_disk *,unsigned sector,uint8_t *dest);
