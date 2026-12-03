#include <stdint.h>
#include "stm32n657xx.h"  // Direct CMSIS Register Definitions
#include <stdbool.h>
#include <stddef.h>
#include "LEDs.h"
#include "Button.h"

// Handoff facts:
// target system STM32N657X0H3Q

static bool bInited = false;

// ================================================================================
// Button
// PC13 .. Btn 1 .. On board Button
//
// LED
// PG00 .. LED 0 .. On Board LED

// ================================================================================
// Button
// PC 13 - Btn 1 .. On board Button

void Button_Init ()
{
	// 1. Enable the clock to GPIO Port A
	RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN;

    // 2. Configure GPIO Mode to 'Output':
		// Input(00) <-- set to input
		// Output(01)
		// AlterFunc(10)
		// Analog(11)
	GPIOC->MODER &= ~GPIO_MODER_MODE13; // set bits 13 to 0

    // 3. Configure GPIO Output Type to 'Push-Pull':
		// Output push-pull (0) <-- set to push pull
		// Output open drain (1)
	GPIOC->OTYPER &= ~GPIO_OTYPER_OT13;

	// 4. Configure GPIO Pull-Up/Pull-Down to 'No Pull-up or Pull-down':
		// No pull-up, pull-down (00) <-- set to no pull up / down
		// Pull-up (01)
		// Pull-down (10)
		// Reserved (11)
	GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD13;
	GPIOC->PUPDR |= GPIO_PUPDR_PUPD13_1;
}

bool get_Button_state (void)
{
	bool rtn = (GPIOC->IDR & GPIO_IDR_ID13) == GPIO_IDR_ID13;
	return (rtn);
}

