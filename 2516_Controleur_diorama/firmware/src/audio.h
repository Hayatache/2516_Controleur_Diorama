#ifndef AUDIO_H
#define AUDIO_H

#include <stdint.h>
#include <stdbool.h>

bool AUDIO_Init(const char *filename);
void AUDIO_Task(void);
void AUDIO_ISR(void);
bool AUDIO_IsPlaying(void);

#endif