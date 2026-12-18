#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef struct { uint16_t com[4]; } ts_frame;
void ts_digits(ts_frame *,unsigned value);
enum ts_indicator { TS_NONE, TS_CROSS, TS_CHECK };
bool ts_temperature(ts_frame *,int16_t tenths,bool fahrenheit,bool run,enum ts_indicator indicator);


void ts_update_frame(ts_frame *,unsigned state,unsigned percent);
void ts_label(ts_frame *,unsigned);
