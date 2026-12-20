// ===== stepper.c =====
// 28BYJ-48 stepper through a ULN2003 board: IN1/IN2/IN3/IN4 on PE0..PE3.
//
// Blocking half-step drive: Stepper_Start runs the whole phase sequence using a
// hardware cycle busy-wait (SysCtlDelay), which is independent of SysTick and
// gives a steady, accurate per-step interval. A gate move takes about a second,
// then the main loop resumes.
#include "lab_types.h"
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "pins.h"
#include "stepper.h"

// Half-step sequence: a 1 means that coil is energized.
static const uint8_t kPhase8[8] = {
    0x01,   // A
    0x03,   // AB
    0x02,   // B
    0x06,   // BC
    0x04,   // C
    0x0C,   // CD
    0x08,   // D
    0x09    // DA
};

static uint16_t s_interval = STEP_DEFAULT_MS;   // ms per step, settable
static uint8_t  s_idx      = 0;

// Hardware cycle busy-wait, accurate and unaffected by SysTick or the main loop.
static void wait_ms(uint32_t ms)
{
    while (ms--) {
        SysCtlDelay(SysCtlClockGet() / 3000u);     // about 1 ms at 80 MHz
    }
}

void Stepper_Init(void)
{
    // PE0..PE3 as outputs, all low (coils off).
    SysCtlPeripheralEnable(STEP_PERIPH);
    while (!SysCtlPeripheralReady(STEP_PERIPH)) { }
    GPIOPinTypeGPIOOutput(STEP_PORT, STEP_MASK);
    GPIOPinWrite(STEP_PORT, STEP_MASK, 0);

    s_idx = 0;
}

void Stepper_SetIntervalMs(uint16_t ms)
{
    if (ms < 1u)   ms = 1u;
    if (ms > 500u) ms = 500u;
    s_interval = ms;
}

// Blocking run of 'steps' half-steps in the requested direction, then de-energize.
void Stepper_Start(int32_t steps, bool forward)
{
    if (steps <= 0) return;

    while (steps--) {
        if (forward) {
            s_idx = (uint8_t)((s_idx + 1) & 0x07);
        } else {
            s_idx = (uint8_t)((s_idx + 7) & 0x07);
        }
        GPIOPinWrite(STEP_PORT, STEP_MASK, kPhase8[s_idx]);
        wait_ms(s_interval);
    }

    GPIOPinWrite(STEP_PORT, STEP_MASK, 0);          // coils off, stays cool
}

// The drive is blocking, so there is no background work to do.
void Stepper_Task(void)
{
}

void Stepper_Stop(void)
{
    GPIOPinWrite(STEP_PORT, STEP_MASK, 0);
}

// By the time a blocking call returns, the move has finished.
bool Stepper_IsBusy(void)
{
    return false;
}

int32_t Stepper_Remaining(void)
{
    return 0;
}
