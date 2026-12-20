// ===== actuators.h =====
// Output: the 5 V pump, driven by an H-bridge module on PE4 / PE5.
// Only on/off is used here; there is no buzzer and no alarm any more.
#ifndef ACTUATORS_H
#define ACTUATORS_H

#include "lab_types.h"

void Act_Init(void);

void Pump_On(void);
void Pump_Off(void);
bool Pump_IsOn(void);

// MG90S gate servo, hardware 50 Hz PWM on PB5 (M0PWM3).
void    Servo_Init(void);
void    Servo_SetAngle(uint8_t deg);    // clamped to 0..180
uint8_t Servo_GetAngle(void);           // currently commanded angle

#endif
