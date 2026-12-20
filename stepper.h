// ===== stepper.h =====
// 28BYJ-48 stepper + ULN2003, driven by a blocking hardware busy-wait.
// Stepper_Start runs the whole move with a steady interval, then returns.
#ifndef STEPPER_H
#define STEPPER_H

#include "lab_types.h"

// 8-step (half-step) drive: about 4096 steps per revolution (1:64 gearbox)
#define STEP_PER_REV      4096
// Peak interval (ms per step). A move ramps up to this speed and back down.
#define STEP_DEFAULT_MS   1

// Gate flap travel: a quarter turn (90 deg) in half steps. Tune this to the
// real mechanism after the first bench test (smaller = shorter swing).
#define GATE_STEPS        1024

void    Stepper_Init(void);
void    Stepper_SetIntervalMs(uint16_t ms);
void    Stepper_Start(int32_t steps, bool forward);   // request N steps, fwd/rev
void    Stepper_Task(void);                           // call every loop, non-blocking
void    Stepper_Stop(void);                           // stop now, coils off
bool    Stepper_IsBusy(void);
int32_t Stepper_Remaining(void);

#endif
