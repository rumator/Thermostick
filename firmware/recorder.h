#pragma once
#include "log.h"

#define TS_POST_SAMPLES 12u
enum ts_alarm {NORMAL, LOW, HIGH};
enum ts_event {START=1, STOP, BELOW, ABOVE, RECOVERY, FULL, SENSOR_ERROR, TRIGGER_END, RESTART};
enum ts_step {IDLE, RECORDED, FINISHED, FAULT};

#ifdef TS_FLASH
#define TS_NOTICES 96u
typedef struct {uint32_t utc;int16_t t;uint16_t type;} ts_notice;
#endif
typedef struct {
    ts_config config;
    ts_memory eeprom;
    ts_log log;
    uint32_t generation, since, next, start, alarms, post, time, total;
    int16_t current, minimum, maximum, trim;
    uint8_t active, pending, latched;
    bool running, ready;
#ifdef TS_FLASH
    unsigned clock_result,notice_count;
    const ts_notice *notices;
    bool finished;
    int16_t run_min,run_max;
    bool running_snapshot;
#endif
} ts_recorder;

bool ts_boot(ts_recorder *,ts_memory,ts_memory);
bool ts_configure(ts_recorder *,const uint8_t *,size_t,ts_error *);
bool ts_start(ts_recorder *,uint32_t);
bool ts_stop(ts_recorder *,uint32_t);
enum ts_step ts_tick(ts_recorder *,uint32_t,int16_t,bool,bool);
bool ts_calendar(const int *,uint32_t *);
bool ts_clock(const uint8_t *, size_t, uint32_t *);
bool ts_calibrate(ts_recorder *,int16_t);
bool ts_ack(ts_recorder *);


#ifdef TS_FLASH
void ts_alarm_reading(ts_recorder *,uint32_t,int16_t);
#endif
