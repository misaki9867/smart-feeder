// ===== us_timer.c =====
#include "lab_types.h"
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/timer.h"
#include "us_timer.h"

static uint32_t g_cycles_per_us = 80u;   // 80 at 80 MHz

void UsTimer_Init(void)
{
    g_cycles_per_us = SysCtlClockGet() / 1000000u;

    SysCtlPeripheralEnable(SYSCTL_PERIPH_WTIMER0);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_WTIMER0)) { }

    // 32-bit free-running up counter: 0 -> 0xFFFFFFFF, about 53.7 s per wrap
    TimerConfigure(WTIMER0_BASE, TIMER_CFG_PERIODIC_UP);
    TimerLoadSet(WTIMER0_BASE, TIMER_A, 0xFFFFFFFFu);
    TimerEnable(WTIMER0_BASE, TIMER_A);
}

uint32_t UsTimer_Now(void)
{
    return TimerValueGet(WTIMER0_BASE, TIMER_A) / g_cycles_per_us;
}

void UsDelay(uint32_t us)
{
    uint32_t start = TimerValueGet(WTIMER0_BASE, TIMER_A);
    uint32_t need  = us * g_cycles_per_us;

    // Unsigned subtraction handles the wrap; keep each call below ~50 s
    while ((TimerValueGet(WTIMER0_BASE, TIMER_A) - start) < need) { }
}

void UsWaitMs(uint32_t ms)
{
    while (ms > 0) {
        uint32_t chunk = (ms > 20u) ? 20u : ms;   // chunks of 20 ms
        UsDelay(chunk * 1000u);
        ms -= chunk;
    }
}
