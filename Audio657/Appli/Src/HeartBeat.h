#pragma once
#include <stdint.h>

// Heart beat is dependent on LEDs to be initialized

void Heartbeat_Init (uint32_t cpu_freq_hz);
void HeartBeat_setError (void);
void HeartBeat_clearError (void);
void SysTick_Handler (void);

uint32_t Heartbeat_GetTickMs (void);
