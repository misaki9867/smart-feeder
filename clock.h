#ifndef CLOCK_H
#define CLOCK_H
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint8_t hour;   //  ± 0-23
    uint8_t min;    // ∑÷ 0-59
    uint8_t sec;    // √Î 0-59
} Time_t;

#endif
