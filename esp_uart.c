// ===== esp_uart.c =====
// UART0 debug console (TivaWare DriverLib). WiFi support was removed.
#include "esp_uart.h"
#include "lab_types.h"
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/uart.h"
#include <stdarg.h>
#include <stdio.h>

//=============================================================================
// Debug console: UART0 (PA0 = RX, PA1 = TX), 115200 8N1
//=============================================================================
#define DBG_UART_BASE   UART0_BASE
#define DBG_UART_PERIPH SYSCTL_PERIPH_UART0
#define DBG_GPIO_PERIPH SYSCTL_PERIPH_GPIOA
#define DBG_GPIO_BASE   GPIO_PORTA_BASE
#define DBG_RX_PIN      GPIO_PIN_0
#define DBG_TX_PIN      GPIO_PIN_1
#define DBG_RX_MUX      GPIO_PA0_U0RX
#define DBG_TX_MUX      GPIO_PA1_U0TX

void Debug_UART_Init(void)
{
    SysCtlPeripheralEnable(DBG_UART_PERIPH);
    while (!SysCtlPeripheralReady(DBG_UART_PERIPH)) {}
    SysCtlPeripheralEnable(DBG_GPIO_PERIPH);
    while (!SysCtlPeripheralReady(DBG_GPIO_PERIPH)) {}

    GPIOPinConfigure(DBG_RX_MUX);
    GPIOPinConfigure(DBG_TX_MUX);
    GPIOPinTypeUART(DBG_GPIO_BASE, DBG_RX_PIN | DBG_TX_PIN);

    UARTConfigSetExpClk(DBG_UART_BASE, 80000000, 115200,
                        UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE |
                        UART_CONFIG_PAR_NONE);
    UARTEnable(DBG_UART_BASE);
}

void DBG_Print(const char *fmt, ...)
{
    char buf[160];
    va_list ap;
    const char *p;

    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    p = buf;
    while (*p) {
        while (!UARTSpaceAvail(DBG_UART_BASE)) {}
        UARTCharPut(DBG_UART_BASE, (unsigned char)*p++);
    }
}
