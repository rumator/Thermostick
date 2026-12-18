#pragma once
#include <stdint.h>
#include <stddef.h>
#include "keys.h"

#define TS_CONFIG_LIMIT 8192u
typedef struct {
    int32_t value[TS_KEY_COUNT]; /* indices for enums, minutes for UTC, tenths for temperatures */
    char name[25];             /* TS_NAME is stored here only */
} ts_config;

enum ts_status {
    TS_OK, TS_SIZE, TS_SYNTAX, TS_UNKNOWN, TS_DUPLICATE, TS_INVALID,
    TS_MISSING, TS_LIMIT_ORDER, TS_HYSTERESIS_RANGE, TS_SEPARATOR_CONFLICT
};
typedef struct {
    uint16_t line; /* one-based, zero for errors without a line */
    uint16_t key;  /* TS_KEY_COUNT when not available */
} ts_error;

/* Non-null pointers. On failure the output remains unchanged. */
enum ts_status ts_parse(const uint8_t *input, size_t length, ts_config *output, ts_error *error);
const char *ts_key_name(unsigned key);
