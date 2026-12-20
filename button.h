// ===== button.h =====
// Two on-board keys of the EK-TM4C123GXL:
//   SW1 = PF4   gate open/close
//   SW2 = PF0   water  (PF0 is the NMI pin, unlocked in Button_Init)
//
// A single key press does its own action. Pressing and holding BOTH keys at the
// same time switches the manual/auto mode, so there is no short/long press to
// get wrong.
#ifndef BUTTON_H
#define BUTTON_H

#include "lab_types.h"

#define KEY_EV_FEED     0x01u    // SW1 pressed alone
#define KEY_EV_WATER    0x02u    // SW2 pressed alone
#define KEY_EV_MODE     0x04u    // both keys held together

#define KEY_DEBOUNCE_MS     10u

void    Button_Init(void);
uint8_t Button_Events(void);     // returns the event bits collected since the last call
void    Button_DumpPins(void);   // console command 'b': print the raw PF4/PF0 levels
void    Button_ProbePads(void);  // console command 'p': same, with float / pull-down / pull-up
void    Button_Watch(uint32_t seconds);  // console command 's': log a level change on any spare pin

#endif
