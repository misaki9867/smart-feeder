// ===== voice.h =====
// JQ8900-16P voice module, UART control on UART3 TX (PC7), 9600 baud.
// One mp3 file per track on the TF card; track 1 plays 00001.mp3.
#ifndef VOICE_H
#define VOICE_H

#include <stdint.h>

void Voice_Init(void);                    // UART3 + module power-up, default volume
void Voice_SetVolume(uint8_t vol);        // 0..30, clamped to 30
void Voice_PlayTrack(uint16_t num);       // play the given track number

#endif
