// ===== fsm_feed.h =====
// Feed / water state machine with two modes (manual keys / auto sensors)
#ifndef FSM_FEED_H
#define FSM_FEED_H

#include "lab_types.h"

typedef enum {
    FSM_IDLE = 0,        // standby
    FSM_FEEDING,         // dispensing, stops at the target weight
    FSM_ADD_WATER        // pumping, stops when the water level recovers
} FsmState;

typedef enum {
    MODE_MANUAL = 0,     // keys decide
    MODE_AUTO            // sensors decide
} FsmMode;

// ---- tunables: change here, everything follows ----
#define TARGET_FEED_G              50u      // close the gate once the pan reaches 50 g
#define AUTO_LOW_WEIGHT_G          50u      // open the gate whenever the pan is below 50 g
#define AUTO_MONITOR_PERIOD_MS     2000u    // AUTO polls the scale once every 2 s
#define AUTO_WATER_COOLDOWN_MS     30000u   // at most one auto water per 30 s
#define FSM_WATER_TIMEOUT_MS       60000u   // pump runs longer than 60 s = stuck
#define WATER_FULL_CONFIRM_MS      1000u    // hold "full" this long before stop
#define FEED_TARGET_CONFIRM_MS     1000u    // hold >= target this long before close
#define WEIGHT_SANE_MIN_G          -10.0f   // small empty-pan drift is still valid
#define WEIGHT_SANE_MAX_G          2000.0f  // above this the reading is garbage

void      Fsm_Init(void);
void      Fsm_Task(void);                        // call repeatedly, non-blocking
bool      Fsm_StartFeed(uint16_t target_g);      // 0 = use TARGET_FEED_G
void      Fsm_StartWater(void);
void      Fsm_Abort(void);                       // stop everything, back to idle

void      Fsm_SetMode(FsmMode mode);
FsmMode   Fsm_GetMode(void);
void      Fsm_ToggleMode(void);                  // MANUAL <-> AUTO, stops outputs

FsmState  Fsm_GetState(void);
const char* Fsm_StateName(void);
const char* Fsm_ModeName(void);
float     Fsm_GetWeight(void);                   // last weight in grams
uint16_t  Fsm_GetTarget(void);

// Gate flap (28BYJ-48 stepper): manual open/close and current state.
void      Fsm_GateOpen(void);
void      Fsm_GateClose(void);
bool      Fsm_GateIsOpen(void);

#endif
