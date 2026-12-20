// ===== dht11.c =====
// DHT11 1-wire driver, bit-banged.
// One read takes about 4 ms. Interrupts are masked for that window, otherwise a
// timer tick stretches the 26 us / 70 us high pulses and the data gets corrupted.
#include "lab_types.h"
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/interrupt.h"
#include "pins.h"
#include "us_timer.h"
#include "dht11.h"

static void dht_out_low(void)
{
    GPIOPinTypeGPIOOutput(DHT_PORT, DHT_PIN);
    GPIOPinWrite(DHT_PORT, DHT_PIN, 0);
}

static void dht_in_pullup(void)
{
    GPIOPinTypeGPIOInput(DHT_PORT, DHT_PIN);
    GPIOPadConfigSet(DHT_PORT, DHT_PIN, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);
}

static bool dht_is_high(void)
{
    return (GPIOPinRead(DHT_PORT, DHT_PIN) & DHT_PIN) != 0;
}

// Wait until the line goes high; false on timeout
static bool wait_high(uint32_t timeout_us)
{
    uint32_t t0 = UsTimer_Now();
    while (!dht_is_high()) {
        if ((UsTimer_Now() - t0) > timeout_us) return false;
    }
    return true;
}

// Wait until the line goes low; false on timeout
static bool wait_low(uint32_t timeout_us)
{
    uint32_t t0 = UsTimer_Now();
    while (dht_is_high()) {
        if ((UsTimer_Now() - t0) > timeout_us) return false;
    }
    return true;
}

void DHT11_Init(void)
{
    SysCtlPeripheralEnable(DHT_PERIPH);
    while (!SysCtlPeripheralReady(DHT_PERIPH)) { }
    dht_in_pullup();
}

bool DHT11_Read(uint8_t *temp, uint8_t *rh)
{
    uint8_t data[5] = {0, 0, 0, 0, 0};
    int i;
    bool ok = false;
    bool intsWereOn = false;

    // 1) Start signal: hold low for >= 18 ms, then release the bus
    dht_out_low();
    UsWaitMs(20);
    dht_in_pullup();
    UsDelay(30);                       // pull-up holds it high for 20-40 us

    // 2) mask interrupts for the next ~4 ms. IntMasterDisable() returns true
    //    when interrupts were ALREADY off, so the flag must be inverted.
    intsWereOn = !IntMasterDisable();

    // 3) Sensor response: 80 us low, then 80 us high
    if (wait_low(300)) {
        if (wait_high(300)) {
            if (wait_low(300)) {
                // 4) 40 bits: 50 us low, then 26-28 us high (=0) or 70 us (=1)
                for (i = 0; i < 40; i++) {
                    uint32_t t0;
                    uint32_t dur;
                    uint8_t  bit;

                    if (!wait_high(300)) break;   // end of the 50 us low
                    t0 = UsTimer_Now();
                    if (!wait_low(300))  break;   // end of the high pulse
                    dur = UsTimer_Now() - t0;
                    bit = (dur > 48u) ? 1u : 0u;  // high longer than 48 us = 1

                    data[i / 8] = (uint8_t)((data[i / 8] << 1) | bit);
                }
                if (i == 40) ok = true;
            }
        }
    }

    if (intsWereOn) IntMasterEnable();

    if (!ok) return false;

    // 5) Checksum
    if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4]) return false;

    *rh   = data[0];
    *temp = data[2];
    return true;
}
