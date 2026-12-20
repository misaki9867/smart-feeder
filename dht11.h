// ===== dht11.h =====
#ifndef DHT11_H
#define DHT11_H

#include "lab_types.h"

void DHT11_Init(void);
// Read once. Returns true on success and fills temp (C) / rh (%RH), both integers.
bool DHT11_Read(uint8_t *temp, uint8_t *rh);

#endif
