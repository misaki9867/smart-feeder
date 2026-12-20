// ===== actuators.c =====
// Pump on an H-bridge module (PE4 = IN:A, PE5 = IN:B).
// IN:A high + IN:B low = run;  both low = coast (pump stopped).
// Never drive both high: that is an electrical brake, not a stop.
#include "lab_types.h"
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/pwm.h"
#include "pins.h"
#include "actuators.h"

static bool     s_pumpOn = false;

void Act_Init(void)
{
    SysCtlPeripheralEnable(PUMP_PERIPH);
    while (!SysCtlPeripheralReady(PUMP_PERIPH)) { }

    GPIOPinTypeGPIOOutput(PUMP_PORT, PUMP_PIN_A | PUMP_PIN_B);
    GPIOPinWrite(PUMP_PORT, PUMP_PIN_A | PUMP_PIN_B, 0);   // both low = stop
    s_pumpOn = false;
}

void Pump_On(void)
{
    GPIOPinWrite(PUMP_PORT, PUMP_PIN_A, PUMP_PIN_A);       // A high
    GPIOPinWrite(PUMP_PORT, PUMP_PIN_B, 0);                // B low
    s_pumpOn = true;
}

void Pump_Off(void)
{
    GPIOPinWrite(PUMP_PORT, PUMP_PIN_A | PUMP_PIN_B, 0);
    s_pumpOn = false;
}

bool Pump_IsOn(void)
{
    return s_pumpOn;
}

// ---------------- MG90S gate servo ----------------
// Hardware PWM on PB5 (M0PWM3). PWM outputs 2 and 3 are produced by generator 1.
// PWM clock = 80 MHz / 64 = 1.25 MHz, so one tick is 0.8 us.
// Frame = 20 ms (50 Hz) = 25000 ticks. The two gate positions use the pulse
// widths calibrated on this unit: 750 us closed, 1500 us open.
// The PWM peripheral generates the frame train on its own, so the main loop
// does not have to refresh it.

#define SERVO_PWM_BASE     PWM0_BASE
// PB5 is M0PWM3. Outputs 2 and 3 are driven by generator 1, not generator 3.
#define SERVO_PWM_GEN      PWM_GEN_1
#define SERVO_PWM_OUT      PWM_OUT_3
#define SERVO_PWM_OUT_BIT  PWM_OUT_3_BIT
#define SERVO_PWM_CLOCK    PWM_SYSCLK_DIV_64
#define SERVO_FRAME_TICKS  25000u

static uint8_t s_servoDeg = SERVO_CLOSED_DEG;

// Pulse width in microseconds for a given angle, linearly interpolated between
// the calibrated closed (0 deg) and open (90 deg) points.
static uint32_t servoPulseUs(uint8_t deg)
{
    return SERVO_CLOSED_PULSE_US +
           ((uint32_t)deg * (SERVO_OPEN_PULSE_US - SERVO_CLOSED_PULSE_US)) /
           SERVO_OPEN_DEG;
}

// 1 us = 1.25 ticks, done with integer maths: ticks = us * 5 / 4
static uint32_t servoUsToTicks(uint32_t us)
{
    return (us * 5u + 2u) / 4u;
}

void Servo_Init(void)
{
    SysCtlPeripheralEnable(SERVO_PWM_PERIPH);
    SysCtlPeripheralEnable(SERVO_PERIPH);
    while (!SysCtlPeripheralReady(SERVO_PWM_PERIPH)) { }
    while (!SysCtlPeripheralReady(SERVO_PERIPH)) { }

    GPIOPinConfigure(SERVO_PWM_PINCFG);
    GPIOPinTypePWM(SERVO_PORT, SERVO_PIN);

    PWMClockSet(SERVO_PWM_BASE, SERVO_PWM_CLOCK);
    PWMGenConfigure(SERVO_PWM_BASE, SERVO_PWM_GEN,
                    PWM_GEN_MODE_DOWN | PWM_GEN_MODE_NO_SYNC);
    PWMGenPeriodSet(SERVO_PWM_BASE, SERVO_PWM_GEN, SERVO_FRAME_TICKS);

    s_servoDeg = SERVO_CLOSED_DEG;
    PWMPulseWidthSet(SERVO_PWM_BASE, SERVO_PWM_OUT,
                     servoUsToTicks(servoPulseUs(s_servoDeg)));

    PWMOutputState(SERVO_PWM_BASE, SERVO_PWM_OUT_BIT, true);
    PWMGenEnable(SERVO_PWM_BASE, SERVO_PWM_GEN);
}

void Servo_SetAngle(uint8_t deg)
{
    if (deg > 180u) deg = 180u;
    s_servoDeg = deg;
    PWMPulseWidthSet(SERVO_PWM_BASE, SERVO_PWM_OUT,
                     servoUsToTicks(servoPulseUs(deg)));
}

uint8_t Servo_GetAngle(void)
{
    return s_servoDeg;
}
