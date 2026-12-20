// ===== clock_render.h =====
#ifndef CLOCK_RENDER_H
#define CLOCK_RENDER_H
#include "clock.h"
void Clock_DrawHands(const Time_t *t);  // 画三根新指针（秒针最后=最上层）
void Clock_Refresh(const Time_t *t);    // 擦旧针 + 重绘表盘 + 画新针
#endif
