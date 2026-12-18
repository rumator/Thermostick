#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef struct { uint16_t com[4]; } ts_frame;
void ts_digits(ts_frame *,unsigned value);
bool ts_temperature(ts_frame *,int16_t tenths,bool fahrenheit,bool run,bool alarm);


void ts_label(ts_frame *,unsigned);
