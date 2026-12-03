#pragma once
#include <stdint.h>

// ============================================================================
// Elegoo LCD1602 (HD44780 8-Bit Parallel Mode, R/W tied to GND)
// GPIOE Pin Map (leaves PE05/06 UART1, PE08 DoorLock, PE11..13 Mic untouched):
//   PE00 -> RS
//   PE01 -> E
//   PE02 -> D0, PE03 -> D1, PE04 -> D2, PE07 -> D3
//   PE09 -> D4, PE10 -> D5, PE14 -> D6, PE15 -> D7
// ============================================================================

void LCD8_Init(void);
void LCD8_Clear(void);
void LCD8_SetCursor(uint8_t row, uint8_t col);
void LCD8_Print(const char *text);
void LCD8_PrintLine(uint8_t row, const char *text);
void LCD8_Test(void);


