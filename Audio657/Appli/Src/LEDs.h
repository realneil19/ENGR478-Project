#pragma once
#include <stdint.h>

// NUCLEO-N657X0-Q Onboard LEDs:
// LD1 (Green) = PG00
// LD2 (Blue)  = PG08
// LD3 (Red)   = PG10

// void configure_LED (void);
// void turn_on_LED (void);
// void turn_off_LED (void);
// void toggle_LED (void);

void LEDs_Init(void);

void Green_On(void);
void Green_Off(void);
void Green_Toggle(void);

void Blue_On(void);
void Blue_Off(void);
void Blue_Toggle(void);

void Red_On(void);
void Red_Off(void);
void Red_Toggle(void);

