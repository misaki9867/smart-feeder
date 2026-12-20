// ===== hx711.c =====
// HX711 24-bit load-cell ADC.
// Timing: DOUT goes low when a conversion is ready -> 24 SCK pulses read the data
// (MSB first) -> a 25th pulse selects the gain for the next conversion (128).
// Power it from 3.3 V so DOUT stays at 3.3 V (the TM4C pins are not 5 V tolerant).
#include "lab_types.h"
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "pins.h"
#include "us_timer.h"
#include "hx711.h"

static int32_t s_offset = 0;      // tare value (raw reading of the empty pan)
static float   s_scale  = 405.0f; // raw counts per gram, measured once with 550 g of water

void HX711_Init(void)
{
    SysCtlPeripheralEnable(HX_PERIPH);
    while (!SysCtlPeripheralReady(HX_PERIPH)) { }

    // SCK: output, idle low
    GPIOPinTypeGPIOOutput(HX_PORT, HX_SCK_PIN);
    GPIOPinWrite(HX_PORT, HX_SCK_PIN, 0);

    // DOUT: input
    GPIOPinTypeGPIOInput(HX_PORT, HX_DOUT_PIN);
    GPIOPadConfigSet(HX_PORT, HX_DOUT_PIN, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD);

    UsWaitMs(50);   // let the module settle after power-up
}

bool HX711_IsReady(void)
{
    return (GPIOPinRead(HX_PORT, HX_DOUT_PIN) & HX_DOUT_PIN) == 0;
}

bool HX711_ReadRaw(int32_t *raw)
{
    int i;
    uint32_t v = 0;
    uint32_t t0;

    // 1) Wait for the conversion to finish (DOUT low), 150 ms timeout
    t0 = UsTimer_Now();
    while (!HX711_IsReady()) {
        if ((UsTimer_Now() - t0) > 150000u) return false;
    }

    // 2) 24 clock pulses read 24 bits
    for (i = 0; i < 24; i++) {
        GPIOPinWrite(HX_PORT, HX_SCK_PIN, HX_SCK_PIN);
        UsDelay(1);
        v = (v << 1);
        if (GPIOPinRead(HX_PORT, HX_DOUT_PIN) & HX_DOUT_PIN) v |= 1u;
        GPIOPinWrite(HX_PORT, HX_SCK_PIN, 0);
        UsDelay(1);
    }

    // 3) 25th pulse: select gain 128 for the next conversion
    GPIOPinWrite(HX_PORT, HX_SCK_PIN, HX_SCK_PIN);
    UsDelay(1);
    GPIOPinWrite(HX_PORT, HX_SCK_PIN, 0);
    UsDelay(1);

    // 4) Sign-extend the 24-bit two's complement value
    if (v & 0x00800000u) v |= 0xFF000000u;

    *raw = (int32_t)v;
    return true;
}

bool HX711_ReadAvg(uint8_t n, int32_t *avg)
{
    int32_t  sum = 0;
    int32_t  raw;
    uint8_t  i;

    if (n == 0) n = 1;
    for (i = 0; i < n; i++) {
        if (!HX711_ReadRaw(&raw)) return false;
        sum += raw;
    }
    *avg = sum / (int32_t)n;
    return true;
}

// Tare: call with an empty pan, the current reading becomes 0 g
void HX711_Tare(uint8_t n)
{
    int32_t avg;
    if (HX711_ReadAvg(n, &avg)) {
        s_offset = avg;
    }
}

// Calibration: place a known weight (e.g. a 100 g reference) and call this
void HX711_CalibrateWithWeight(float known_g)
{
    int32_t avg;
    if (known_g < 0.1f) return;
    if (HX711_ReadAvg(16, &avg)) {
        float delta = (float)(avg - s_offset);
        if (delta < 1.0f) delta = 1.0f;      // avoid divide-by-zero on bad readings
        s_scale = delta / known_g;
    }
}

float HX711_GetScale(void)
{
    return s_scale;
}

float HX711_RawToGram(int32_t raw)
{
    if (s_scale < 0.0001f && s_scale > -0.0001f) return 0.0f;
    return ((float)(raw - s_offset)) / s_scale;
}
