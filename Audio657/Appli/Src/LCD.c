#include "stm32n657xx.h"
#include "LCD.h"

// Pin Assignments: 
// PH04 .. RS 
// PC10 .. E 
// PF06 .. D7
// PA02 .. D6 
// PC12 .. D5 
// PH02 .. D4 

// =============================================================================

static void LCD_GPIO_Init(void)
{
    // Enable GPIO clocks for Ports A, C, F, and H
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOAEN | RCC_AHB4ENR_GPIOCEN |
                    RCC_AHB4ENR_GPIOFEN | RCC_AHB4ENR_GPIOHEN;
    (void)RCC->AHB4ENR;

    // Configure Output Mode (01) on 
    // PA02 PC10, PC12, PF06, PH02, PH04
    GPIOA->MODER &= ~GPIO_MODER_MODE2;
    GPIOC->MODER &= ~(GPIO_MODER_MODE10 | GPIO_MODER_MODE12);
    GPIOF->MODER &= ~GPIO_MODER_MODE6;
    GPIOH->MODER &= ~(GPIO_MODER_MODE2 | GPIO_MODER_MODE4);

    GPIOA->MODER |= GPIO_MODER_MODE2_0;
    GPIOC->MODER |= (GPIO_MODER_MODE10_0 | GPIO_MODER_MODE12_0);
    GPIOF->MODER |= GPIO_MODER_MODE6_0;
    GPIOH->MODER |= (GPIO_MODER_MODE2_0 | GPIO_MODER_MODE4_0);


    // Push-Pull (0) on all 6 pins
    GPIOA->OTYPER &= ~GPIO_OTYPER_OT2;
    GPIOC->OTYPER &= ~(GPIO_OTYPER_OT10 | GPIO_OTYPER_OT12);
    GPIOF->OTYPER &= ~GPIO_OTYPER_OT6;
    GPIOH->OTYPER &= ~(GPIO_OTYPER_OT2 | GPIO_OTYPER_OT4);

    // No Pull-Up / Pull-Down (00) on all 6 pins
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD2;
    GPIOC->PUPDR &= ~(GPIO_PUPDR_PUPD10 | GPIO_PUPDR_PUPD12);
    GPIOF->PUPDR &= ~GPIO_PUPDR_PUPD6;
    GPIOH->PUPDR &= ~(GPIO_PUPDR_PUPD2 | GPIO_PUPDR_PUPD4);

    // Drive all 6 pins LOW initially via ODR
    GPIOA->ODR &= ~GPIO_ODR_OD2;
    GPIOC->ODR &= ~(GPIO_ODR_OD10 | GPIO_ODR_OD12);
    GPIOF->ODR &= ~GPIO_ODR_OD6;
    GPIOH->ODR &= ~(GPIO_ODR_OD2 | GPIO_ODR_OD4);
}

// =============================================================================
// Spin-delay that preserves SysTick for HeartBeat.c

static void LCD_Delay_us (uint32_t us)
{
    for (volatile uint32_t d = 0U; d < (us * 16U); d++) {}
}

static void LCD_Delay_ms (uint32_t ms)
{
    for (uint32_t i = 0U; i < ms; i++)
        LCD_Delay_us (1000U);
}

// =============================================================================

static void LCD_Set_RS(uint8_t high)
{
    if (high) GPIOH->ODR |=  GPIO_ODR_OD4;
    else      GPIOH->ODR &= ~GPIO_ODR_OD4;
}

static void LCD_Pulse_E(void)
{
    LCD_Delay_us(2U);
    GPIOC->ODR |=  GPIO_ODR_OD10;   // E = HIGH
    LCD_Delay_us(2U);
    GPIOC->ODR &= ~GPIO_ODR_OD10;   // E = LOW
    LCD_Delay_us(50U);
}

// =====================================================================

static void LCD_WriteNibble (uint8_t nibble)
{
    if (nibble & 0x01U) GPIOH->ODR |= GPIO_ODR_OD2;  
    else GPIOH->ODR &= ~GPIO_ODR_OD2;   // D4 = PH02
    
    if (nibble & 0x02U) GPIOC->ODR |= GPIO_ODR_OD12; 
    else GPIOC->ODR &= ~GPIO_ODR_OD12;  // D5 = PC12
    
    if (nibble & 0x04U) GPIOA->ODR |= GPIO_ODR_OD2;  
    else GPIOA->ODR &= ~GPIO_ODR_OD2;   // D6 = PA02
    
    if (nibble & 0x08U) GPIOF->ODR |= GPIO_ODR_OD6;  
    else GPIOF->ODR &= ~GPIO_ODR_OD6;   // D7 = PF06

    LCD_Pulse_E();
}

// =====================================================================

static void LCD_WriteByte (uint8_t value, uint8_t is_data)
{
    LCD_Set_RS (is_data); // RS = 0 (command) or 1 (character)
    LCD_WriteNibble ((uint8_t) (value >> 4U));
    LCD_WriteNibble ((uint8_t) (value & 0x0FU));

    // Clear Display (0x01) 
    // Return Home (0x02) 
    // Each command requires > 1.52 ms execution time
    if ((is_data == 0U) && ((value == 0x01U) || (value == 0x02U)))
        LCD_Delay_ms (3U);
}

// =====================================================================

void LCD_Init(void)
{
	LCD_GPIO_Init ();

    // HD44780 4-bit initialization & warm-reset recovery sequence
    LCD_Delay_ms (50U);
    LCD_WriteNibble (0x03U);
    LCD_Delay_ms (5U);
    LCD_WriteNibble (0x03U);
    LCD_Delay_ms (1U);
    LCD_WriteNibble (0x03U);
    LCD_Delay_ms (1U);
    LCD_WriteNibble (0x02U);     // Switch to 4-bit interface

    LCD_WriteByte (0x28U, 0U);   // Function Set: 4-bit bus, 2 lines, 5x8 font
    LCD_WriteByte (0x08U, 0U);   // Display OFF
    LCD_WriteByte (0x01U, 0U);   // Clear Display
    LCD_WriteByte (0x06U, 0U);   // Entry Mode: increment cursor, no display shift
    LCD_WriteByte (0x0CU, 0U);   // Display ON, Cursor OFF, Blink OFF
}

// =============================================================================

void LCD_Clear (void)
{
    LCD_WriteByte (0x01U, 0U);
}

void LCD_SetCursor (uint8_t row, uint8_t col)
{
    if ((row < 2U) && (col < 16U))
    {
        uint8_t addr = (uint8_t)(0x80U | ((row != 0U) ? 0x40U : 0x00U) | col);
        LCD_WriteByte(addr, 0U);
    }
}

void LCD_Print (const char *text)
{
    if (text == 0) return;

    for (uint8_t i = 0U; (i < 16U) && (text[i] != '\0'); i++)
    {
        LCD_WriteByte ((uint8_t)text[i], 1U);
    }
}

void LCD_PrintLine (uint8_t row, const char *text)
{
    if (row >= 2U) return;

    LCD_SetCursor (row, 0U);
    uint8_t i = 0U;
    if (text != 0)
    {
        for (; (i < 16U) && (text[i] != '\0'); i++)
        {
            LCD_WriteByte((uint8_t)text[i], 1U);
        }
    }
    // Pad remaining characters on the 16-char line 
    // with spaces so old text never lingers
    for (; i < 16U; i++)
    {
        LCD_WriteByte ((uint8_t)' ', 1U);
    }
}

