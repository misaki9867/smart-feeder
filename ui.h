// ===== ui.h =====
// Status page on the ST7735 128x160 LCD:
//   row 1  T:24C  H:55%
//   row 2  MODE: AUTO / MANUAL
//   row 3  W:45.2g T:50g
//   row 4  WTR:OK F:OK P:OFF
//   row 5  [IDLE] / [FEEDING] / [WATERING]
#ifndef UI_H
#define UI_H

#include "lab_types.h"

#define UI_REFRESH_MS   200u

void Ui_Init(void);
void Ui_SetEnv(uint8_t temp_c, uint8_t hum_pct, bool valid);
void Ui_Task(void);          // call from the main loop, redraws when due

#endif
