// ===== esp_uart.h =====
// UART0 debug console only (PA0 = RX, PA1 = TX, 115200 8N1).
// The WiFi module (UART2 on PD6/PD7) was removed: this project is a local
// closed-loop device and no longer talks to a network. The file name is kept
// unchanged only so that the existing CCS project still finds it.
#ifndef ESP_UART_H
#define ESP_UART_H

// ---- Debug console on UART0, shown on the ICDI virtual COM port ----
void Debug_UART_Init(void);
void DBG_Print(const char *fmt, ...);

#endif
