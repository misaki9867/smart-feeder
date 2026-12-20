// st7735.h - ST7735 LCD (128x160) 驱动接口
#ifndef ST7735_DRIVER_H
#define ST7735_DRIVER_H

#include <stdint.h>

#define ST7735_W   128          // 屏幕宽 (像素)
#define ST7735_H   160          // 屏幕高 (像素)

// 常用颜色 (RGB565)
#define COLOR_BLACK   0x0000
#define COLOR_WHITE   0xFFFF
#define COLOR_RED     0xF800
#define COLOR_GREEN   0x07E0
#define COLOR_BLUE    0x001F
#define COLOR_YELLOW  0xFFE0
#define COLOR_CYAN    0x07FF

// 初始化屏幕 (复位 + 初始化命令序列)
void st7735_init(void);

// 整屏填充一种颜色
void st7735_fill_screen(uint16_t color);

// 在 (x0,y0) 起宽 w 高 h 的矩形里填颜色
void st7735_fill_rect(int x0, int y0, int w, int h, uint16_t color);

// 在 (x,y) 处画一个字符 (5x7 点阵), 前景色 fg, 背景色 bg
void st7735_draw_char(int x, int y, char c, uint16_t fg, uint16_t bg);

// 在 (x,y) 处画一串字符, 每字符占 6 像素宽
void st7735_draw_string(int x, int y, const char *s, uint16_t fg, uint16_t bg);

// 在 (x0,y0) 到 (x1,y1) 之间画 1 像素直线
void st7735_draw_line(int x0, int y0, int x1, int y1, uint16_t color);

// 以 (cx,cy) 为圆心画半径 r 的圆 (1 像素)
void st7735_draw_circle(int cx, int cy, int r, uint16_t color);

#endif
//（注：内容由AI生成）
