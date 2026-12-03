#include "stm32n657xx.h"
#include "LCD8.h"

// Pin table: [0]=RS, [1]=E, [2..9]=D0..D7
static const uint8_t lcd_pins[10] = { 0U, 1U, 2U, 3U, 4U, 7U, 9U, 10U, 14U, 15U };

static void LCD8_Delay_us(uint32_t us)
{
    for (volatile uint32_t d = 0U; d < (us * 16U); d++) {}
}

static void LCD8_Delay_ms(uint32_t ms)
{
    for (uint32_t i = 0U; i < ms; i++)
    {
        LCD8_Delay_us(1000U);
    }
}

static void LCD8_WritePin(uint8_t index, uint8_t high)
{
    uint8_t pin = lcd_pins[index];
    GPIOE->BSRR = (high != 0U) ? (1UL << pin) : (1UL << (pin + 16U));
}

static void LCD8_WriteByte(uint8_t value, uint8_t is_data)
{
    LCD8_WritePin(0U, is_data); // RS = 0 (command) or 1 (character)

    // Drive all 8 data lines D0..D7 in one pass
    for (uint8_t bit = 0U; bit < 8U; bit++)
    {
        LCD8_WritePin(bit + 2U, (value >> bit) & 1U);
    }

    LCD8_Delay_us(2U);
    LCD8_WritePin(1U, 1U);      // E = HIGH
    LCD8_Delay_us(2U);
    LCD8_WritePin(1U, 0U);      // E = LOW (latches full 8-bit byte)
    LCD8_Delay_us(50U);

    if ((is_data == 0U) && ((value == 0x01U) || (value == 0x02U)))
    {
        LCD8_Delay_ms(3U);
    }
}

void LCD8_Init (void)
{
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOEEN;
    (void)RCC->AHB4ENR;

    for (uint8_t i = 0U; i < 10U; i++)
    {
        uint8_t pin = lcd_pins[i];
        GPIOE->BSRR     = (1UL << (pin + 16U));
        GPIOE->OTYPER  &= ~(1UL << pin);
        GPIOE->PUPDR   &= ~(3UL << (2U * pin));
        GPIOE->OSPEEDR &= ~(3UL << (2U * pin));
        GPIOE->MODER    = (GPIOE->MODER & ~(3UL << (2U * pin)))
                        | (1UL << (2U * pin));
    }

    // HD44780 8-bit initialization & warm-reset recovery sequence (0x30 x3 -> 0x38)
    LCD8_Delay_ms(50U);
    LCD8_WriteByte(0x30U, 0U);
    LCD8_Delay_ms(5U);
    LCD8_WriteByte(0x30U, 0U);
    LCD8_Delay_ms(1U);
    LCD8_WriteByte(0x30U, 0U);
    LCD8_Delay_ms(1U);

    LCD8_WriteByte(0x38U, 0U);  // Function Set: 8-bit bus (DL=1), 2 lines, 5x8 font
    LCD8_WriteByte(0x08U, 0U);  // Display OFF
    LCD8_WriteByte(0x01U, 0U);  // Clear Display
    LCD8_WriteByte(0x06U, 0U);  // Entry Mode: increment cursor, no shift
    LCD8_WriteByte(0x0CU, 0U);  // Display ON, Cursor OFF, Blink OFF
}

void LCD8_Clear(void)
{
    LCD8_WriteByte(0x01U, 0U);
}

void LCD8_SetCursor(uint8_t row, uint8_t col)
{
    if ((row < 2U) && (col < 16U))
    {
        uint8_t addr = (uint8_t)(0x80U | ((row != 0U) ? 0x40U : 0x00U) | col);
        LCD8_WriteByte(addr, 0U);
    }
}

void LCD8_Print(const char *text)
{
    if (text == 0) return;
    for (uint8_t i = 0U; (i < 16U) && (text[i] != '\0'); i++)
    {
        LCD8_WriteByte((uint8_t)text[i], 1U);
    }
}

void LCD8_PrintLine(uint8_t row, const char *text)
{
    if (row >= 2U) return;

    LCD8_SetCursor(row, 0U);
    uint8_t i = 0U;
    if (text != 0)
    {
        for (; (i < 16U) && (text[i] != '\0'); i++)
        {
            LCD8_WriteByte((uint8_t)text[i], 1U);
        }
    }
    for (; i < 16U; i++)
    {
        LCD8_WriteByte((uint8_t)' ', 1U);
    }
}

void LCD8_Test(void)
{
    LCD8_Init();
    LCD8_PrintLine(0U, "8-Bit LCD Ready!");
    LCD8_PrintLine(1U, "Press * UP # DN");
}
