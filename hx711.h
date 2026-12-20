// ===== hx711.h =====
#ifndef HX711_H
#define HX711_H

#include "lab_types.h"

void  HX711_Init(void);
bool  HX711_IsReady(void);                       // DOUT low = new sample available
bool  HX711_ReadRaw(int32_t *raw);               // read one 24-bit raw value
bool  HX711_ReadAvg(uint8_t n, int32_t *avg);    // average n samples
void  HX711_Tare(uint8_t n);                     // zero the scale (empty pan)
void  HX711_CalibrateWithWeight(float known_g);  // put a known weight on, pass grams
float HX711_GetScale(void);                      // raw counts per gram
float HX711_RawToGram(int32_t raw);              // raw value -> grams (offset applied)

#endif
