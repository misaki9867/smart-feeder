// ===== clock_time.c =====
// 头文件顺序很重要: 先定义 bool/uint32_t, 再包含精简版 driverlib
#include "lab_types.h"
#include "inc/hw_types.h"
#include "driverlib/sysctl.h"
#include "driverlib/systick.h"
#include "driverlib/interrupt.h"
#include "clock_time.h"

static volatile uint32_t g_sys_ms = 0;   // 1ms 计数, 由 SysTick 中断累加
static uint32_t last_ms = 0;

// SysTick 中断: 每 1ms 进一次
void SysTick_Handler(void)
{
    g_sys_ms++;
}

// 把 SysTick 配置为 1ms 中断 (需在系统时钟设好之后再调用)
void SysTick_Init(void)
{
    SysTickPeriodSet(80000 - 1);   // 80MHz 下 1ms 一个节拍
    SysTickIntEnable();
    SysTickEnable();
    IntMasterEnable();
}

// 读取当前毫秒计数: 供 AT 超时、按键消抖等模块使用
uint32_t ClockTime_GetMs(void)
{
    return g_sys_ms;
}

Time_t ClockTime_GetInitial(void)
{
    Time_t t = {12, 0, 0};   // 验收要改初始时间就改这里
    return t;
}

bool ClockTime_Update(Time_t *t)
{
    uint32_t ms = g_sys_ms;
    if (ms - last_ms < 1000) {
        return false;              // 还没到 1 秒
    }
    last_ms = ms;

    t->sec++;
    if (t->sec == 60) {
        t->sec = 0;
        t->min++;
        if (t->min == 60) {
            t->min = 0;
            t->hour++;
            if (t->hour == 24) {
                t->hour = 0;
            }
        }
    }
    return true;                   // 这一秒已经变化, 让上层刷新指针
}
