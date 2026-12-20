// ===== fsm_feed.c =====
// Closed loop:
//   feeding stops when HX711 says the pan gained the target weight
//   pumping stops when the water sensor reports the level is back
// Two modes pick who starts the action: the keys (manual) or the sensor
// supervisor (auto). In AUTO the supervisor polls the sensors on a fixed
// monitor tick, so the timing is predictable and independent of past actions.
#include "lab_types.h"
#include "inc/hw_types.h"
#include "clock_time.h"
#include "hx711.h"
#include "ir_sensor.h"
#include "pins.h"
#include "actuators.h"
#include "stepper.h"
#include "fsm_feed.h"
#include "esp_uart.h"      // TEMP: auto-supervisor diagnostics

// The gate is a flap driven by a 28BYJ-48 stepper through a ULN2003 board.
// Open = run GATE_STEPS one way, close = run the same count the other way.
// Each move is a blocking run; a request that would not change the state is
// ignored so the gate never makes a redundant rotation.
static bool s_gateOpen = false;

static void gate_open(void)
{
    if (s_gateOpen) return;                 // already open: do not re-run
    s_gateOpen = true;
    Stepper_Start(GATE_STEPS, true);
}

static void gate_close(void)
{
    if (!s_gateOpen) return;                // already closed: do not re-run
    s_gateOpen = false;
    Stepper_Start(GATE_STEPS, false);
}

void Fsm_GateOpen(void)
{
    gate_open();
}

void Fsm_GateClose(void)
{
    gate_close();
}

bool Fsm_GateIsOpen(void)
{
    return s_gateOpen;
}

static FsmState  s_state   = FSM_IDLE;
static FsmMode   s_mode    = MODE_MANUAL;
static uint32_t  s_t0      = 0;
static uint16_t  s_target  = 0;
static float     s_weight  = 0.0f;
static uint32_t  s_lastCheck    = 0;    // last periodic monitor tick
static uint32_t  s_lastWaterEnd = 0;
static uint32_t  s_fullSince    = 0;    // first "full" reading while pumping
static bool      s_fullArmed    = false;
static uint32_t  s_reachSince   = 0;    // first "at target" reading while feeding
static bool      s_reachArmed   = false;
static uint32_t  s_wDbg         = 0;    // in-water diagnostic pacing

static void enter(FsmState st)
{
    s_state = st;
    s_t0    = ClockTime_GetMs();
}

void Fsm_Init(void)
{
    s_state    = FSM_IDLE;
    s_mode     = MODE_MANUAL;
    s_gateOpen = false;
    s_target   = 0;
    s_weight = 0.0f;
    s_lastCheck    = 0;
    s_lastWaterEnd = 0;
    s_fullSince    = 0;
    s_fullArmed    = false;
    s_reachSince   = 0;
    s_reachArmed   = false;
}

// Refresh the weight every pass. ReadAvg waits for a fresh conversion itself,
// so the FSM always acts on a current reading rather than a stale one.
static void refresh_weight(void)
{
    int32_t raw;
    if (HX711_ReadAvg(2, &raw)) {
        s_weight = HX711_RawToGram(raw);
    }
}

// The pan needs food: below the low mark, but within the sane range. A small
// negative drift on the empty tared pan is normal and still counts as low.
static bool pan_needs_food(void)
{
    if (HX711_GetScale() <= 0.0f) return false; // not calibrated: weight is 0
    if (s_weight < WEIGHT_SANE_MIN_G) return false;  // broken / unplugged
    if (s_weight > WEIGHT_SANE_MAX_G) return false;
    return (s_weight < (float)AUTO_LOW_WEIGHT_G);
}

// Auto supervisor: only runs in AUTO mode and only when nothing is moving.
// It polls the sensors once per AUTO_MONITOR_PERIOD_MS on a fixed monitor tick.
static void auto_supervisor(uint32_t now)
{
    static uint32_t s_hb = 0;

    if (s_mode != MODE_AUTO) return;

    // One heartbeat per second shows exactly why a feed is or is not starting.
    if ((now - s_hb) >= 1000u) {
        s_hb = now;
        DBG_Print("[hb] st=%s gate=%d need=%d w=%d sinceTick=%lu\r\n",
                  Fsm_StateName(),
                  (int)s_gateOpen,
                  (int)pan_needs_food(),
                  (int)s_weight,
                  (unsigned long)(now - s_lastCheck));
    }

    if (s_state != FSM_IDLE)  return;
    if (Stepper_IsBusy())     return;       // wait for a gate move to finish

    // Wait until the next monitor tick.
    if ((now - s_lastCheck) < AUTO_MONITOR_PERIOD_MS) {
        return;
    }
    s_lastCheck = now;                      // arm the next poll

    // TEMP diagnostics: one line at every monitor tick.
    DBG_Print("[dbg] tick needFood=%d waterLow=%d w=%d\r\n",
              (int)pan_needs_food(),
              (int)Ir_WaterIsLow(),
              (int)s_weight);

    // Food first, water second, never both at once.
    if (pan_needs_food()) {
        Fsm_StartFeed(TARGET_FEED_G);
        return;
    }

    if (Ir_WaterIsLow() &&
        ((now - s_lastWaterEnd) >= AUTO_WATER_COOLDOWN_MS)) {
        Fsm_StartWater();
    }
}

void Fsm_Task(void)
{
    uint32_t now = ClockTime_GetMs();

    refresh_weight();
    auto_supervisor(now);
    // The supervisor may have just entered a state and stamped s_t0; re-read
    // the clock so the timeout math below can never underflow on this cycle.
    now = ClockTime_GetMs();

    switch (s_state) {

    case FSM_IDLE:
        break;

    case FSM_FEEDING:
        // Close only after the weight stays at/above the target for the whole
        // confirmation window. A single noisy spike re-arms and is ignored.
        if (s_weight >= (float)TARGET_FEED_G) {
            if (!s_reachArmed) {
                s_reachArmed = true;
                s_reachSince = now;
            } else if ((now - s_reachSince) >= FEED_TARGET_CONFIRM_MS) {
                gate_close();
                s_lastCheck  = now;         // next poll one period after the close
                s_reachArmed = false;
                enter(FSM_IDLE);
            }
        } else {
            s_reachArmed = false;            // dipped below: restart confirmation
        }
        break;

    case FSM_ADD_WATER:
        Pump_On();
        if ((now - s_wDbg) >= 500u) {          // TEMP: raw level twice a second
            s_wDbg = now;
            DBG_Print("[w] run low=%d armed=%d t=%lu\r\n",
                      (int)Ir_WaterIsLow(), (int)s_fullArmed,
                      (unsigned long)(now - s_t0));
        }
        if (!Ir_WaterIsLow()) {
            // Require the "full" level to hold for a while; a single glitch
            // from motor noise must not stop the pump.
            if (!s_fullArmed) {
                s_fullArmed = true;
                s_fullSince = now;
            } else if ((now - s_fullSince) >= WATER_FULL_CONFIRM_MS) {
                DBG_Print("[w] EXIT full confirmed\r\n");
                Pump_Off();
                s_lastWaterEnd = now;
                s_lastCheck    = now;        // next poll one period after stop
                s_fullArmed    = false;
                enter(FSM_IDLE);
                break;
            }
        } else {
            s_fullArmed = false;                // still low: restart confirmation
        }
        if (now - s_t0 > FSM_WATER_TIMEOUT_MS) {
            DBG_Print("[w] EXIT timeout\r\n");
            Pump_Off();
            s_lastWaterEnd = now;
            s_lastCheck    = now;            // next poll one period after stop
            s_fullArmed    = false;
            enter(FSM_IDLE);
        }
        break;

    default:
        enter(FSM_IDLE);
        break;
    }
}

bool Fsm_StartFeed(uint16_t target_g)
{
    if (s_state != FSM_IDLE) return false;
    if (Stepper_IsBusy())    return false;
    if (target_g == 0) target_g = TARGET_FEED_G;

    Pump_Off();
    s_target     = target_g;
    s_reachArmed = false;
    gate_open();
    enter(FSM_FEEDING);
    return true;
}

void Fsm_StartWater(void)
{
    if (s_state != FSM_IDLE) return;
    if (Stepper_IsBusy())    return;

    gate_close();
    s_fullArmed = false;
    s_fullSince = 0;
    Pump_On();
    enter(FSM_ADD_WATER);
    DBG_Print("[w] ENTER WATERING\r\n");
}

void Fsm_Abort(void)
{
    gate_close();
    Pump_Off();
    s_fullArmed    = false;
    s_lastCheck    = ClockTime_GetMs();
    s_lastWaterEnd = ClockTime_GetMs();
    enter(FSM_IDLE);
}

void Fsm_SetMode(FsmMode mode)
{
    s_mode = mode;
}

FsmMode Fsm_GetMode(void)
{
    return s_mode;
}

void Fsm_ToggleMode(void)
{
    Pump_Off();

    if (s_mode == MODE_MANUAL) {
        // Entering AUTO: home the gate shut first, then let the supervisor read
        // the scale and open it if the pan is under the target. Reset the
        // cooldown stamps so the first check is not delayed.
        s_mode = MODE_AUTO;
        gate_close();
        s_lastCheck    = 0;     // first scale poll happens right after homing
        s_lastWaterEnd = 0;
    } else {
        // Back to MANUAL: stop the outputs and close the gate.
        s_mode = MODE_MANUAL;
        gate_close();
    }

    enter(FSM_IDLE);
}

FsmState Fsm_GetState(void)
{
    return s_state;
}

const char* Fsm_StateName(void)
{
    switch (s_state) {
    case FSM_IDLE:      return "IDLE";
    case FSM_FEEDING:   return "FEEDING";
    case FSM_ADD_WATER: return "WATERING";
    default:            return "?";
    }
}

const char* Fsm_ModeName(void)
{
    return (s_mode == MODE_AUTO) ? "AUTO" : "MANUAL";
}

float Fsm_GetWeight(void)
{
    return s_weight;
}

uint16_t Fsm_GetTarget(void)
{
    return s_target;
}
