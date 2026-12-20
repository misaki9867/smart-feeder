// ===== ui.c =====
// Draws the five status lines on the ST7735 LCD. The font is 5x7, one
// character is 6 px wide, so 21 characters fit across 128 px.
// Each row is padded with spaces to a fixed width, so a shorter new value
// never leaves pieces of the previous one behind.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "lab_types.h"
#include "st7735.h"
#include "clock_time.h"
#include "fsm_feed.h"
#include "ir_sensor.h"
#include "actuators.h"
#include "ui.h"

#define ROW_CHARS   20
#define X0          2
#define ROW1_Y      10
#define ROW2_Y      36
#define ROW3_Y      62
#define ROW4_Y      88
#define ROW5_Y      114

static uint8_t  s_temp = 0;
static uint8_t  s_hum  = 0;
static bool     s_envOk = false;
static uint32_t s_lastDraw = 0;
static bool     s_firstDraw = true;

static void draw_row(int y, const char *s, uint16_t color)
{
    char out[ROW_CHARS + 2];
    int  n = (int)strlen(s);
    int  i;

    if (n > ROW_CHARS) n = ROW_CHARS;
    memcpy(out, s, (size_t)n);
    for (i = n; i < ROW_CHARS; i++) out[i] = ' ';
    out[ROW_CHARS] = '\0';

    st7735_draw_string(X0, y, out, color, COLOR_BLACK);
}

// "45.2" without touching %f, the runtime library may not support it
static void fmt_grams(char *buf, size_t len, float w)
{
    int32_t whole = (int32_t)w;
    int32_t tenth = (int32_t)((w - (float)whole) * 10.0f);

    if (tenth < 0) tenth = -tenth;
    if (tenth > 9) tenth = 9;
    snprintf(buf, len, "%ld.%ld", (long)whole, (long)tenth);
}

void Ui_Init(void)
{
    st7735_init();
    st7735_fill_screen(COLOR_BLACK);
    s_firstDraw = true;
}

void Ui_SetEnv(uint8_t temp_c, uint8_t hum_pct, bool valid)
{
    s_temp  = temp_c;
    s_hum   = hum_pct;
    s_envOk = valid;
}

void Ui_Task(void)
{
    char     buf[24];
    char     wtxt[10];
    uint32_t now = ClockTime_GetMs();
    uint16_t modeColor = (Fsm_GetMode() == MODE_AUTO) ? COLOR_GREEN : COLOR_WHITE;
    uint16_t stateColor;

    if (!s_firstDraw && (now - s_lastDraw) < UI_REFRESH_MS) return;
    s_lastDraw  = now;
    s_firstDraw = false;

    // row 1: temperature and humidity
    if (s_envOk) {
        snprintf(buf, sizeof(buf), "T:%dC H:%d%%", (int)s_temp, (int)s_hum);
    } else {
        snprintf(buf, sizeof(buf), "T:--  H:--");
    }
    draw_row(ROW1_Y, buf, COLOR_CYAN);

    // row 2: working mode
    snprintf(buf, sizeof(buf), "MODE: %s", Fsm_ModeName());
    draw_row(ROW2_Y, buf, modeColor);

    // row 3: weight and target
    fmt_grams(wtxt, sizeof(wtxt), Fsm_GetWeight());
    snprintf(buf, sizeof(buf), "W:%sg T:%ug", wtxt, (int)TARGET_FEED_G);
    draw_row(ROW3_Y, buf, COLOR_YELLOW);

    // row 4: water and pump states
    snprintf(buf, sizeof(buf), "WTR:%s  P:%s",
             Ir_WaterIsLow() ? "LOW" : "OK",
             Pump_IsOn() ? "ON" : "OFF");
    draw_row(ROW4_Y, buf, COLOR_WHITE);

    // row 5: state
    switch (Fsm_GetState()) {
    case FSM_FEEDING:   stateColor = COLOR_YELLOW;  break;
    case FSM_ADD_WATER: stateColor = COLOR_CYAN;    break;
    default:            stateColor = COLOR_GREEN;   break;
    }
    snprintf(buf, sizeof(buf), "[%s]", Fsm_StateName());
    draw_row(ROW5_Y, buf, stateColor);
}
