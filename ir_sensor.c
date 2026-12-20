// ===== ir_sensor.c =====
#include "lab_types.h"
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "pins.h"
#include "ir_sensor.h"

void Ir_Init(void)
{
    SysCtlPeripheralEnable(IR_PERIPH);
    while (!SysCtlPeripheralReady(IR_PERIPH)) { }

    GPIOPinTypeGPIOInput(IR_PORT, IR_WATER_PIN);
    GPIOPadConfigSet(IR_PORT, IR_WATER_PIN,
                    GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);
}

// true when the sensor sees a reflection (object present)
static bool ir_detected(uint32_t pin)
{
    uint32_t level = GPIOPinRead(IR_PORT, pin) & pin;
#if IR_ACTIVE_LOW
    return level == 0;
#else
    return level != 0;
#endif
}

bool Ir_WaterIsLow(void)
{
    // Mounted at the low mark: the float reflects IR, no reflection means low
    return !ir_detected(IR_WATER_PIN);
}
