// ===== clock_render.c =====
#include <math.h>
#include "clock_render.h"
#include "clock_face.h"
#include "st7735.h"

#define CX  64
#define CY  60
#define PI  3.14159265f

#define LH  22   // 时针长度 (短)
#define LM  34   // 分针长度 (中)
#define LS  44   // 秒针长度 (最长, 但 < R=50 不出表框)

// 记录上一帧三针端点, 供"擦旧针"使用
static int old_hx, old_hy, old_mx, old_my, old_sx, old_sy;
static int first = 1;

// 由长度和角度算出端点
static void EndPoint(int len, float deg, int *x, int *y)
{
    float a = deg * PI / 180.0f;
    *x = CX + (int)(len * sinf(a));
    *y = CY - (int)(len * cosf(a));
}

// 画三根新指针 (顺序: 时针 -> 分针 -> 秒针, 秒针最后 = 最上层)
void Clock_DrawHands(const Time_t *t)
{
    float hd, md, sd;
    hd = (t->hour % 12 + t->min / 60.0f) * 30.0f;
    md = (t->min     + t->sec / 60.0f) * 6.0f;
    sd = t->sec * 6.0f;

    EndPoint(LH, hd, &old_hx, &old_hy);
    st7735_draw_line(CX, CY, old_hx, old_hy, COLOR_RED);
    EndPoint(LM, md, &old_mx, &old_my);
    st7735_draw_line(CX, CY, old_mx, old_my, COLOR_GREEN);
    EndPoint(LS, sd, &old_sx, &old_sy);
    st7735_draw_line(CX, CY, old_sx, old_sy, COLOR_BLUE);
}

// 每秒刷新: 擦旧针 -> 重绘表盘 -> 画新针
void Clock_Refresh(const Time_t *t)
{
    if (!first) {
        // 用背景色盖掉上一帧的三根针
        st7735_draw_line(CX, CY, old_hx, old_hy, COLOR_BLACK);
        st7735_draw_line(CX, CY, old_mx, old_my, COLOR_BLACK);
        st7735_draw_line(CX, CY, old_sx, old_sy, COLOR_BLACK);
    } else {
        first = 0;
    }
    ClockFace_Draw();      // 重绘表盘, 恢复可能被擦掉的刻度/表框
    Clock_DrawHands(t);    // 画新针 (秒针最后)
}
