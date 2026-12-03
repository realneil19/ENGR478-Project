#pragma once
#include <stdint.h>
#include <stdbool.h>

// Door Lock MOSFET Driver (Adafruit #5648) on PE08 (Active-HIGH)
void DoorLock_Init (void);
void DoorLock_Open (void);          // Energizes solenoid & starts 3-second auto-lock timer
void DoorLock_Close (void);         // Immediately de-energizes solenoid
void DoorLock_Service (uint32_t now_ms); // Call in main loop to auto-lock after 3000 ms
bool DoorLock_IsOpen (void);

void DoorLock_Toggle (void);
