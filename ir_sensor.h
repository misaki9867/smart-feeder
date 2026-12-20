// ===== ir_sensor.h =====
// One reflective IR sensor on PB4, mounted at the low-water mark.
#ifndef IR_SENSOR_H
#define IR_SENSOR_H

#include "lab_types.h"

void Ir_Init(void);
bool Ir_WaterIsLow(void);    // true = not enough water

#endif
