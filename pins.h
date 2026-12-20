// ===== pins.h =====
// Pin map for the pet feeder (local closed-loop version, no WiFi, no voice).
//
// Kept from Lab4 (a clock demo), untouched by this project:
//   PA0/PA1     = UART0 debug console
//   PA2/PA3/PA5 = ST7735 LCD SCK/CS/MOSI,  PB6/PB7 = LCD DC/RST
// Free for future use: PB5, PC7, PB2, PB3, PD6, PD7, PA4, PA6, PA7
#ifndef PINS_H
#define PINS_H

#include "lab_types.h"
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"

// ---- DHT11 temperature/humidity (1-wire) ----
// Connect to the module DATA pin. For a bare sensor add a 4.7k-10k pull-up to 3.3V.
#define DHT_PERIPH      SYSCTL_PERIPH_GPIOC
#define DHT_PORT        GPIO_PORTC_BASE
#define DHT_PIN         GPIO_PIN_6

// ---- HX711 load cell (SCK = PC4, DOUT = PC5) ----
#define HX_PERIPH       SYSCTL_PERIPH_GPIOC
#define HX_PORT         GPIO_PORTC_BASE
#define HX_SCK_PIN      GPIO_PIN_4
#define HX_DOUT_PIN     GPIO_PIN_5

// ---- One reflective IR sensor: water level (tank low mark) ----
#define IR_PERIPH       SYSCTL_PERIPH_GPIOB
#define IR_PORT         GPIO_PORTB_BASE
#define IR_WATER_PIN    GPIO_PIN_4
// 1 if the module output goes LOW when it detects an object; 0 if reversed.
#define IR_ACTIVE_LOW   1

// ---- Stepper motor: ULN2003 IN1..IN4 -> PE0..PE3 ----
#define STEP_PERIPH     SYSCTL_PERIPH_GPIOE
#define STEP_PORT       GPIO_PORTE_BASE
#define STEP_MASK       (GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3)

// ---- Pump on an H-bridge module: IN:A -> PE4, IN:B -> PE5 ----
// IN:A high + IN:B low  = run,  both low = coast (stop).
#define PUMP_PERIPH     SYSCTL_PERIPH_GPIOE
#define PUMP_PORT       GPIO_PORTE_BASE
#define PUMP_PIN_A      GPIO_PIN_4
#define PUMP_PIN_B      GPIO_PIN_5

// ---- Food gate servo: MG90S signal on PB5 ----
// PB5 is also M0PWM3, so the servo runs on hardware PWM (see actuators.c).
#define SERVO_PERIPH      SYSCTL_PERIPH_GPIOB
#define SERVO_PORT        GPIO_PORTB_BASE
#define SERVO_PIN         GPIO_PIN_5
#define SERVO_PWM_PERIPH  SYSCTL_PERIPH_PWM0
#define SERVO_PWM_PINCFG  GPIO_PB5_M0PWM3
// Gate positions in degrees: 0 = closed, 90 = fully open.
#define SERVO_CLOSED_DEG  0
#define SERVO_OPEN_DEG    90
// Safe pulse widths calibrated on this MG90S unit (microseconds).
// Anything below ~750 pushes the horn into the internal hard stop.
#define SERVO_CLOSED_PULSE_US  750
#define SERVO_OPEN_PULSE_US    1500

// ---- On-board keys ----
// SW1 = PF4, internal pull-up is enough.
// SW2 = PF0 (NMI pin, must be unlocked before use, may need an external 10k).
#define KEY_PERIPH      SYSCTL_PERIPH_GPIOF
#define KEY_PORT        GPIO_PORTF_BASE
#define KEY_FEED_PIN    GPIO_PIN_4      // SW1 -> feed
#define KEY_WATER_PIN   GPIO_PIN_0      // SW2 -> water

#endif
