#pragma once
#include <stdint.h>

// ============================================================================
// Elegoo LCD1602 (HD44780 4-Bit Parallel Mode, R/W tied to GND)
// GPIOE Contiguous Block (skips PE05/PE06 ST-LINK VCP UART1):
//   PE00 -> RS
//   PE01 -> E
//   PE02 -> D4
//   PE03 -> D5
//   PE04 -> D6
//   PE07 -> D7
// ============================================================================

void LCD_Init (void);
void LCD_Clear (void);
void LCD_SetCursor (uint8_t row, uint8_t col);
void LCD_Print (const char *text);
void LCD_PrintLine (uint8_t row, const char *text); // Pads/truncates cleanly to 16 chars
