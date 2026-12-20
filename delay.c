// delay.c - SysTick 微秒计时与延时
//
// 原理: 让 SysTick 以"不中断"的方式自由倒计数 (24 位计数器),
//       now_us() 根据计数值算出已过去的微秒数,
//       延时 = 轮询等待 now_us() 到达目标值。
//       这样 DHT11 读时序时也能随时测量电平持续时间。
//       注意: SysTick 寄存器在这里直接定义 (ARM Cortex-M4 标准地址),
//       不依赖 CMSIS/编译器专属头文件, Keil 和 CCS 都能编译。
#include "delay.h"
#include "inc/hw_types.h"        // 定义 uint32_t/bool, 必须先于 driverlib 头文件
#include <stdbool.h>             // 提供 bool/true/false (需工程开启 C99)
#include "driverlib/sysctl.h"

/* ---- ARM Cortex-M4 系统定时器 SysTick (标准地址 0xE000E010) ---- */
typedef struct {
    volatile uint32_t CTRL;   /* +0x00 控制寄存器 */
    volatile uint32_t LOAD;   /* +0x04 重装载值   */
    volatile uint32_t VAL;    /* +0x08 当前计数值 */
    volatile uint32_t CALIB;  /* +0x0C 校准值     */
} SysTick_Regs;

#define SYSTICK  ((SysTick_Regs *)0xE000E010u)

static uint32_t g_cycles_per_us;   // 每微秒多少个 CPU 周期 (80MHz 时为 80)

void delay_init(void)
{
    g_cycles_per_us = SysCtlClockGet() / 1000000u;

    SYSTICK->CTRL = 0;             // 先关闭
    SYSTICK->LOAD = 0xFFFFFFu;     // 24 位计数器, 最大范围
    SYSTICK->VAL  = 0;
    SYSTICK->CTRL = 0x05u;         // 0b101: 使能 + 使用系统时钟, 不产生中断
}

// 已过去的微秒数 (计数器从 0xFFFFFF 倒计数)
uint32_t now_us(void)
{
    return (0xFFFFFFu - (SYSTICK->VAL & 0xFFFFFFu)) / g_cycles_per_us;
}

void delay_us(uint32_t us)
{
    // 分块延时: 计数器每约 0.2 秒回绕一次, 单块最长 150ms 保证差值计算正确
    while (us > 0) {
        uint32_t chunk = (us > 150000u) ? 150000u : us;
        uint32_t start = now_us();
        while ((now_us() - start) < chunk) { }
        us -= chunk;
    }
}

void delay_ms(uint32_t ms)
{
    delay_us(ms * 1000u);
}
