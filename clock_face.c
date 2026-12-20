// ===== clock_face.c =====
#include <math.h>
#include "clock_face.h"
#include "st7735.h"

#define CX  64           // 圆心 x
#define CY  60           // 圆心 y
#define R   50           // 表盘半径 (小于屏幕一半, 留边)
#define TICK_LEN 4       // 刻度长度
#define PI  3.14159265f

// 画表框 + 12 个刻度
void ClockFace_Draw(void)
{
    int k;
    st7735_draw_circle(CX, CY, R, COLOR_WHITE);

    for (k = 1; k <= 12; k++) {
        float a = k * 30.0f * PI / 180.0f;             // 每格 30 度
        int xo = CX + (int)(R * sinf(a));              // 刻度外端点
        int yo = CY - (int)(R * cosf(a));
        int xi = CX + (int)((R - TICK_LEN) * sinf(a)); // 内端点
        int yi = CY - (int)((R - TICK_LEN) * cosf(a));
        st7735_draw_line(xi, yi, xo, yo, COLOR_WHITE);
    }

    // 表盘内侧加数字 1~12 (半径向内缩 12 像素, 字符居中)
    for (k = 1; k <= 12; k++) {
        float a = k * 30.0f * PI / 180.0f;
        int x = CX + (int)((R - 12) * sinf(a));
        int y = CY - (int)((R - 12) * cosf(a));
        char s[3];
        if (k < 10) {
            s[0] = (char)('0' + k);  s[1] = '\0';
            st7735_draw_string(x - 3, y - 4, s, COLOR_YELLOW, COLOR_BLACK);
        } else {
            s[0] = (char)('0' + k / 10);  s[1] = (char)('0' + k % 10);  s[2] = '\0';
            st7735_draw_string(x - 6, y - 4, s, COLOR_YELLOW, COLOR_BLACK);
        }
    }
}
