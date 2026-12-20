// ===== us_timer.h =====
// Microsecond time base on WTIMER0A (32-bit up counter at 80 MHz).
// It is independent of SysTick, which Lab4 already uses for the 1 ms tick.
// DHT11 bit timing and HX711 clock pulses rely on this.
#ifndef US_TIMER_H
#define US_TIMER_H

#include <stdint.h>

void     UsTimer_Init(void);      // call after SysCtlClockSet
uint32_t UsTimer_Now(void);       // current microseconds (wraps ~53 s, use differences)
void     UsDelay(uint32_t us);    // busy-wait microseconds
void     UsWaitMs(uint32_t ms);   // busy-wait milliseconds (no SysTick dependency)

#endif
