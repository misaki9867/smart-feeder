// ===== main.c =====
// Smart pet feeder, local closed-loop version (no WiFi, no voice).
//
// Board: EK-TM4C123GXL (TM4C123GH6PM) at 80 MHz, CCS + TivaWare
// Keys:  SW1 (PF4) short = feed,  SW2 (PF0) short = water,
//        SW1 held 1.5 s = switch MANUAL <-> AUTO
// LCD:   ST7735 128x160, five status rows
// Console: UART0 (PA0/PA1) 115200 8N1, debug only
//
// Console commands:
//   f / f30   feed once (default TARGET_FEED_G)
//   w         water once
//   t         status line
//   o         toggle mode
//   a         toggle 1 Hz printing
//   z         tare (pan empty)
//   c / c200  calibrate with a known weight
//   g         dump 10 raw HX711 readings
//   d         read DHT11 once
//   m         spin the stepper 512 steps
//   r         stop everything
#include <stdint.h>
#include "lab_types.h"
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "driverlib/gpio.h"
#include "esp_uart.h"          // debug UART0 only, no WiFi any more
#include "delay.h"             // used by st7735_init before SysTick takes over
#include "clock_time.h"
#include "us_timer.h"
#include "button.h"
#include "dht11.h"
#include "hx711.h"
#include "ir_sensor.h"
#include "pins.h"
#include "stepper.h"
#include "actuators.h"
#include "fsm_feed.h"
#include "voice.h"
#include "ui.h"

#define CMD_BUF_LEN   16
#define DHT_PERIOD_MS 5000u
#define STATUS_MS     1000u

static char    s_cmdBuf[CMD_BUF_LEN];
static uint8_t s_cmdLen    = 0;
static bool    s_autoPrint = true;

static void print_weight(void)
{
    float   w = Fsm_GetWeight();
    int32_t i = (int32_t)w;
    int32_t f = (int32_t)((w - (float)i) * 10.0f);
    if (f < 0) f = -f;
    DBG_Print("w=%d.%dg", (int)i, (int)f);
}

static void print_status(void)
{
    DBG_Print("[%s/%s @%lu] ", Fsm_StateName(), Fsm_ModeName(),
              (unsigned long)ClockTime_GetMs());
    print_weight();
    DBG_Print(" target=%ug water=%s pump=%s gate=%s\r\n",
              (int)TARGET_FEED_G,
              Ir_WaterIsLow() ? "LOW" : "OK",
              Pump_IsOn() ? "ON" : "OFF",
              Fsm_GateIsOpen() ? "OPEN" : "SHUT");
}

static void print_help(void)
{
    DBG_Print("\r\n======= Pet feeder (member B) / local closed loop =======\r\n");
    DBG_Print("DHT11=PC6  HX711(SCK=PC4,DOUT=PC5)  IR water=PB4\r\n");
    DBG_Print("GATE stepper IN1-4=PE0-PE3  PUMP H-bridge(IN:A=PE4,IN:B=PE5)\r\n");
    DBG_Print("KEY: SW1=gate open/close  SW2=water  hold BOTH keys=mode\r\n");
    DBG_Print("cmd: f[n] w t o a z c[n] g d m(gate) i[ms] r b\r\n");
    DBG_Print("=========================================================\r\n");
}

static uint32_t parse_num(const char *s)
{
    uint32_t v = 0;
    while (*s >= '0' && *s <= '9') {
        v = v * 10u + (uint32_t)(*s - '0');
        s++;
    }
    return v;
}

static void do_command(const char *line)
{
    uint32_t n = parse_num(line + 1);

    switch (line[0]) {

    case 'f': case 'F':
        if (Fsm_StartFeed((uint16_t)(n ? n : TARGET_FEED_G))) {
            DBG_Print("[cmd] feeding, target %u g\r\n", (int)(n ? n : TARGET_FEED_G));
        } else {
            DBG_Print("[cmd] busy, ignored\r\n");
        }
        break;

    case 'w': case 'W':
        Fsm_StartWater();
        DBG_Print("[cmd] water refill\r\n");
        break;

    case 't': case 'T':
        print_status();
        break;

    case 'o': case 'O':
        Fsm_ToggleMode();
        DBG_Print("[cmd] mode = %s\r\n", Fsm_ModeName());
        break;

    case 'a': case 'A':
        s_autoPrint = !s_autoPrint;
        DBG_Print("[cmd] auto print %s\r\n", s_autoPrint ? "ON" : "OFF");
        break;

    case 'z': case 'Z':
        HX711_Tare(16);
        DBG_Print("[cmd] tared\r\n");
        break;

    case 'c': case 'C': {
        float g = (float)(n ? n : 100u);
        HX711_CalibrateWithWeight(g);
        DBG_Print("[cmd] calibrated, scale=%d counts/g\r\n", (int)HX711_GetScale());
        break;
    }

    case 'g': case 'G': {
        int i;
        int32_t raw;
        DBG_Print("[raw] ");
        for (i = 0; i < 10; i++) {
            if (HX711_ReadRaw(&raw)) {
                DBG_Print("%ld ", (long)raw);
            } else {
                DBG_Print("timeout ");
            }
        }
        DBG_Print("\r\n");
        break;
    }

    case 'd': case 'D': {
        uint8_t t = 0, h = 0;
        if (DHT11_Read(&t, &h)) {
            DBG_Print("[dht11] %d C, %d %%RH\r\n", (int)t, (int)h);
        } else {
            DBG_Print("[dht11] read failed\r\n");
        }
        break;
    }

    case 'm': case 'M': {
        if (Stepper_IsBusy()) {
            DBG_Print("[cmd] gate moving, wait\r\n");
        } else if (Fsm_GateIsOpen()) {
            Fsm_GateClose();
            DBG_Print("[cmd] gate -> close\r\n");
        } else {
            Fsm_GateOpen();
            DBG_Print("[cmd] gate -> open\r\n");
        }
        break;
    }

    case 'i': case 'I': {
        uint16_t ms = (uint16_t)(n ? n : 4u);
        Stepper_SetIntervalMs(ms);
        DBG_Print("[cmd] step interval -> %u ms\r\n", (int)ms);
        break;
    }

    case 'r': case 'R':
        Fsm_Abort();
        DBG_Print("[cmd] reset to idle\r\n");
        break;

    case 'b': case 'B':
        Button_DumpPins();
        break;

    case 'p': case 'P':
        Button_ProbePads();
        break;

    case 's': case 'S':
        Button_Watch(30u);
        break;

    case 'k': case 'K': {
        unsigned long a = (unsigned long)ClockTime_GetMs();
        SysCtlDelay(SysCtlClockGet() / 30u);      // about 100 ms
        unsigned long b = (unsigned long)ClockTime_GetMs();
        DBG_Print("[clock] ms a=%lu b=%lu delta=%lu (expect ~100)\r\n",
                  a, b, b - a);
        break;
    }

    case 'v': case 'V': {
        uint16_t track = (uint16_t)(n ? n : 1u);
        Voice_PlayTrack(track);
        DBG_Print("[cmd] voice play track %u\r\n", (int)track);
        break;
    }

    default:
        DBG_Print("[cmd] unknown '%c'\r\n", line[0]);
        break;
    }
}

static void poll_console(void)
{
    while (UARTCharsAvail(UART0_BASE)) {
        int c = UARTCharGetNonBlocking(UART0_BASE);

        if (c == '\r' || c == '\n') {
            if (s_cmdLen > 0) {
                s_cmdBuf[s_cmdLen] = '\0';
                do_command(s_cmdBuf);
                s_cmdLen = 0;
            }
            continue;
        }

        if (s_cmdLen < CMD_BUF_LEN - 1) {
            s_cmdBuf[s_cmdLen++] = (char)c;
        } else {
            s_cmdLen = 0;
        }
    }
}

static void handle_keys(void)
{
    uint8_t ev = Button_Events();
    if (ev == 0) return;

    if (ev & KEY_EV_MODE) {
        Fsm_ToggleMode();
        DBG_Print("\r\n[btn] mode = %s\r\n", Fsm_ModeName());
    }

    if (ev & KEY_EV_FEED) {
        if (Fsm_GetMode() == MODE_MANUAL) {
            // Manual gate toggle: one press opens, the next press closes.
            if (Stepper_IsBusy()) {
                DBG_Print("\r\n[btn] gate moving, wait\r\n");
            } else if (Fsm_GateIsOpen()) {
                Fsm_GateClose();
                DBG_Print("\r\n[btn] gate close\r\n");
            } else {
                Fsm_GateOpen();
                DBG_Print("\r\n[btn] gate open\r\n");
            }
        } else {
            DBG_Print("\r\n[btn] key ignored in AUTO\r\n");
        }
    }

    if (ev & KEY_EV_WATER) {
        if (Fsm_GetMode() == MODE_MANUAL) {
            Fsm_StartWater();
            DBG_Print("\r\n[btn] water\r\n");
        } else {
            DBG_Print("\r\n[btn] water ignored in AUTO\r\n");
        }
    }
}

int main(void)
{
    uint32_t lastStatus = 0;
    uint32_t lastDht    = 0;
    uint8_t  temp = 0, rh = 0;
    bool     dhtOk = false;

    // 80 MHz, same as Lab4: PLL, 16 MHz crystal, SYSDIV_2_5
    SysCtlClockSet(SYSCTL_SYSDIV_2_5 | SYSCTL_USE_PLL |
                   SYSCTL_OSC_MAIN | SYSCTL_XTAL_16MHZ);

    // st7735_init uses delay_ms (SysTick free running), so it must run before
    // SysTick_Init turns SysTick into a 1 ms interrupt.
    delay_init();
    Ui_Init();               // screen up first, so the user sees something
    UsTimer_Init();          // WTIMER0A microsecond base (DHT11, HX711, keys)
    Debug_UART_Init();       // UART0 at 115200
    SysTick_Init();          // 1 ms tick, enables interrupts
    Button_Init();           // SW1 / SW2

    HX711_Init();
    DHT11_Init();
    Ir_Init();
    Stepper_Init();          // gate stepper ready, coils off at boot
    Act_Init();
    Voice_Init();            // JQ8900 on UART3 (PC7), external 5 V

    print_help();

    // Tare on boot: the pan must be empty here, otherwise use 'z' later.
    HX711_Tare(16);
    if (HX711_GetScale() <= 0.0f) {
        DBG_Print("[boot] scale not calibrated yet, run z then c100\r\n");
    }

    Fsm_Init();
    DBG_Print("[boot] ready, mode MANUAL\r\n");

    while (1) {
        Stepper_Task();          // advance the gate motor in the background
        Fsm_Task();              // sensors + state machine
        handle_keys();           // SW1 / SW2
        poll_console();          // debug commands

        // DHT11 at most every 5 s, result goes to the screen
        if (ClockTime_GetMs() - lastDht >= DHT_PERIOD_MS) {
            lastDht = ClockTime_GetMs();
            dhtOk = DHT11_Read(&temp, &rh);
            Ui_SetEnv(temp, rh, dhtOk);
        }

        Ui_Task();               // refresh the LCD when due

        if (s_autoPrint && (ClockTime_GetMs() - lastStatus >= STATUS_MS)) {
            lastStatus = ClockTime_GetMs();
            print_status();
        }
    }
}
