// ===== voice.c =====
// JQ8900-16P voice module driven over UART3 (PC7 = U3TX, 9600 8N1).
// Only the TX line is used: the MCU sends command frames, no reply is read.
// The module is powered from an external 5 V rail; its ground is shared with
// the LaunchPad GND.
#include <stdint.h>
#include "lab_types.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/uart.h"
#include "voice.h"

// Send one command frame byte by byte (blocking, but frames are short).
static void Voice_SendCmd(const uint8_t *cmd, uint8_t len)
{
    uint8_t i;
    for (i = 0; i < len; i++) {
        UARTCharPut(UART3_BASE, cmd[i]);
    }
}

void Voice_Init(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART3);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOC);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_UART3)) { }
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOC)) { }

    GPIOPinConfigure(GPIO_PC7_U3TX);
    GPIOPinTypeUART(GPIO_PORTC_BASE, GPIO_PIN_7);

    UARTConfigSetExpClk(UART3_BASE, SysCtlClockGet(), 9600,
                        UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE |
                        UART_CONFIG_PAR_NONE);
    UARTEnable(UART3_BASE);

    // Wait for the module to settle after power-up (~300 ms).
    SysCtlDelay(SysCtlClockGet() / 10);
    Voice_SetVolume(24);                 // default level, max is 30
}

// Volume frame: AA 13 01 [vol] [checksum]
void Voice_SetVolume(uint8_t vol)
{
    uint8_t cmd[5] = {0xAA, 0x13, 0x01, 0, 0x00};
    if (vol > 30) vol = 30;
    cmd[3] = vol;
    cmd[4] = (uint8_t)(0xAA + 0x13 + 0x01 + vol);   // low byte of the sum
    Voice_SendCmd(cmd, 5);
}

// Play frame: AA 07 02 [track high] [track low] [checksum]
void Voice_PlayTrack(uint16_t num)
{
    uint8_t high = (uint8_t)(num >> 8);
    uint8_t low  = (uint8_t)(num & 0xFF);
    uint8_t cmd[6] = {0xAA, 0x07, 0x02, high, low, 0x00};
    cmd[5] = (uint8_t)(0xAA + 0x07 + 0x02 + high + low);
    Voice_SendCmd(cmd, 6);
}
