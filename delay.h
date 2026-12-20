// delay.h - 微秒/毫秒延时 (用 SysTick 计时)
#ifndef DELAY_H
#define DELAY_H

#include <stdint.h>

// 初始化 SysTick 作为自由运行的微秒计时器 (需在设置完系统时钟后调用)
void delay_init(void);

// 返回从初始化开始经过的微秒数 (约 0.2 秒回绕一次, 差值运算可自动处理)
uint32_t now_us(void);

// 延时指定微秒
void delay_us(uint32_t us);

// 延时指定毫秒
void delay_ms(uint32_t ms);

#endif
//（注：内容由AI生成）
