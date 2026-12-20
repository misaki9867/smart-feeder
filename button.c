// ===== button.c =====
// On-board keys: SW1 (PF4) and SW2 (PF0), both active low (pressed = 0).
//
// Each key is debounced independently (20 ms). A press is reported when the
// keys are released:
//   - SW1 alone            -> KEY_EV_FEED  (gate open/close)
//   - SW2 alone            -> KEY_EV_WATER
//   - both held together   -> KEY_EV_MODE  (switch manual/auto)
#include "button.h"
#include "pins.h"
#include "lab_types.h"
#include "inc/hw_types.h"
#include "inc/hw_gpio.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "clock_time.h"
#include "esp_uart.h"

typedef struct {
    uint8_t  pin;
    uint32_t lastRaw;
    uint32_t stableSince;
    bool     down;
} Key_t;

static Key_t s_feed;
static Key_t s_water;

// One press-cycle latch, reset once every key is released.
static bool    s_cycleActive;
static bool    s_saw1;
static bool    s_saw2;
static bool    s_both;
static uint8_t s_pending;

static uint8_t key_level(const Key_t *k)
{
    return GPIOPinRead(KEY_PORT, k->pin) ? 1u : 0u;
}

static void key_setup(Key_t *k, uint8_t pin)
{
    k->pin         = pin;
    k->lastRaw     = 0xFFu;
    k->stableSince = 0;
    k->down        = false;
}

void Button_Init(void)
{
    SysCtlPeripheralEnable(KEY_PERIPH);
    while (!SysCtlPeripheralReady(KEY_PERIPH)) { }

    // PF0 is the NMI pin and is locked after reset: unlock the commit register
    // before it can be used as a GPIO input.
    HWREG(KEY_PORT + GPIO_O_LOCK) = GPIO_LOCK_KEY;
    HWREG(KEY_PORT + GPIO_O_CR)  |= KEY_WATER_PIN;
    HWREG(KEY_PORT + GPIO_O_LOCK) = 0;

    GPIOPinTypeGPIOInput(KEY_PORT, KEY_FEED_PIN | KEY_WATER_PIN);

    // PF4 has a usable internal pull-up. PF0 pull-up is weak/absent on this
    // part, so if SW2 reads as permanently pressed, add a 10k resistor from
    // PF0 to 3V3 - the code below still requests a pull-up where available.
    GPIOPadConfigSet(KEY_PORT, KEY_FEED_PIN, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);
    GPIOPadConfigSet(KEY_PORT, KEY_WATER_PIN, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);

    key_setup(&s_feed,  KEY_FEED_PIN);
    key_setup(&s_water, KEY_WATER_PIN);

    s_cycleActive = false;
    s_saw1 = false;
    s_saw2 = false;
    s_both = false;
    s_pending = 0;
}

// Debounce one key; updates its clean 'down' state.
static void key_scan(Key_t *k, uint32_t now)
{
    uint8_t level = key_level(k);

    if (level != k->lastRaw) {              // level changed, restart the timer
        k->lastRaw     = level;
        k->stableSince = now;
        return;
    }
    if (now - k->stableSince < KEY_DEBOUNCE_MS) {
        return;                             // still bouncing
    }

    k->down = (level == 0);                 // 0 = pressed
}

uint8_t Button_Events(void)
{
    uint32_t now = ClockTime_GetMs();

    key_scan(&s_feed,  now);
    key_scan(&s_water, now);

    bool d1 = s_feed.down;
    bool d2 = s_water.down;

    if (!s_cycleActive && (d1 || d2)) {
        // Start of a new press cycle.
        s_cycleActive = true;
        s_saw1 = false;
        s_saw2 = false;
        s_both = false;
    }

    if (s_cycleActive) {
        if (d1) s_saw1 = true;
        if (d2) s_saw2 = true;
        if (d1 && d2) s_both = true;
    }

    if (s_cycleActive && !d1 && !d2) {
        // Everything released: dispatch exactly one event for this cycle.
        if (s_both) {
            s_pending |= KEY_EV_MODE;
        } else if (s_saw1) {
            s_pending |= KEY_EV_FEED;
        } else if (s_saw2) {
            s_pending |= KEY_EV_WATER;
        }
        s_cycleActive = false;
    }

    uint8_t ev = s_pending;
    s_pending = 0;
    return ev;
}

// Raw pin readout for wiring checks: send 'b' on the console.
// PF4 = SW1 (gate), PF0 = SW2 (water). A pressed key reads 0.
void Button_DumpPins(void)
{
    DBG_Print("[pin] PF4=%d PF0=%d  (0 = pressed)\r\n",
              (int)key_level(&s_feed), (int)key_level(&s_water));
}

// Pad probe, console command 'p': read both keys with no pull, then pull-down,
// then back to pull-up. Tells a dead switch from an active-high wiring.
static void probe_one(uint32_t type, const char *tag)
{
    uint32_t i;
    GPIOPadConfigSet(KEY_PORT, KEY_FEED_PIN | KEY_WATER_PIN, GPIO_STRENGTH_2MA, type);
    for (i = 0; i < 20000u; i++) { }
    DBG_Print("[probe %s] PF4=%d PF0=%d\r\n", tag,
              (int)key_level(&s_feed), (int)key_level(&s_water));
}

void Button_ProbePads(void)
{
    probe_one(GPIO_PIN_TYPE_STD,       "float ");
    probe_one(GPIO_PIN_TYPE_STD_WPD,   "pulldn");
    probe_one(GPIO_PIN_TYPE_STD_WPU,   "pullup");
}

// ---- console command 's': watch all spare pins for 30 s ----
// If an on-board key is wired to some other pin than we think, it shows up here.
typedef struct { uint32_t port; uint32_t pin; const char *name; } WatchPin_t;

static const WatchPin_t s_watch[] = {
    { GPIO_PORTA_BASE, GPIO_PIN_4, "PA4" },
    { GPIO_PORTA_BASE, GPIO_PIN_6, "PA6" },
    { GPIO_PORTA_BASE, GPIO_PIN_7, "PA7" },
    { GPIO_PORTB_BASE, GPIO_PIN_2, "PB2" },
    { GPIO_PORTB_BASE, GPIO_PIN_3, "PB3" },
    { GPIO_PORTB_BASE, GPIO_PIN_5, "PB5" },
    { GPIO_PORTC_BASE, GPIO_PIN_7, "PC7" },
    { GPIO_PORTD_BASE, GPIO_PIN_6, "PD6" },
    { GPIO_PORTD_BASE, GPIO_PIN_7, "PD7" },
    { GPIO_PORTF_BASE, GPIO_PIN_0, "PF0" },
    { GPIO_PORTF_BASE, GPIO_PIN_1, "PF1" },
    { GPIO_PORTF_BASE, GPIO_PIN_2, "PF2" },
    { GPIO_PORTF_BASE, GPIO_PIN_3, "PF3" },
    { GPIO_PORTF_BASE, GPIO_PIN_4, "PF4" },
};

void Button_Watch(uint32_t seconds)
{
    uint32_t i, elapsed, last[14], stable[14], cnt[14];
    uint32_t n = sizeof(s_watch) / sizeof(s_watch[0]);

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOC);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOD);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);

    HWREG(GPIO_PORTD_BASE + GPIO_O_LOCK) = GPIO_LOCK_KEY;
    HWREG(GPIO_PORTD_BASE + GPIO_O_CR)  |= GPIO_PIN_7;
    HWREG(GPIO_PORTD_BASE + GPIO_O_LOCK) = 0;

    for (i = 0; i < n; i++) {
        GPIOPinTypeGPIOInput(s_watch[i].port, s_watch[i].pin);
        GPIOPadConfigSet(s_watch[i].port, s_watch[i].pin,
                         GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);
        last[i]   = GPIOPinRead(s_watch[i].port, s_watch[i].pin) ? 1u : 0u;
        stable[i] = last[i];
        cnt[i]    = 0;
    }

    DBG_Print("[watch] %u s, press the key now\r\n", (unsigned)seconds);

    for (elapsed = 0; elapsed < seconds * 1000u; elapsed += 20u) {
        SysCtlDelay(200000);          // ~20 ms
        for (i = 0; i < n; i++) {
            uint32_t v = GPIOPinRead(s_watch[i].port, s_watch[i].pin) ? 1u : 0u;
            if (v != last[i]) {
                last[i] = v;
                cnt[i]  = 0;
            } else if (v != stable[i]) {
                if (++cnt[i] >= 3u) {
                    stable[i] = v;
                    cnt[i]    = 0;
                    DBG_Print("[chg] %s -> %d\r\n", s_watch[i].name, (int)v);
                }
            }
        }
    }
    DBG_Print("[watch] done\r\n");
}
