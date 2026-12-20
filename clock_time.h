// ===== clock_time.h =====
#ifndef CLOCK_TIME_H
#define CLOCK_TIME_H
#include "clock.h"

void   SysTick_Init(void);          // ��ʼ�� 1ms ����
Time_t ClockTime_GetInitial(void);  // ȡ��ʼʱ��
bool   ClockTime_Update(Time_t *t); // ÿ����ã�ʱ��仯���� true
uint32_t ClockTime_GetMs(void);     // ��ȡ��ǰ����(���� AT ��ʱ/��ʱ)��

#endif
