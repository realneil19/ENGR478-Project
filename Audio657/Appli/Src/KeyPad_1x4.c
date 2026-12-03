#include <stdbool.h>
#include <stddef.h>
#include "stm32n657xx.h"
#include "KeyPad_3x4.h"
#include "LEDs.h"

static const unsigned char key_map [4] =
{
	'1', '2', '3' , '4'
};

// =============================================================================
// Pin Assignments for n657
// PD05 = Key 4 ('4' Answer), 
// PE10 = Key 3 ('3' Cancel), 
// PE00 = Key 2 ('2' Unlock), 
// PE09 = Key 1 ('1' Spare)
// PD00 .. GND

void KeyPad_1x4_Init (void)
{
	// 1. Enable the clock to GPIO Port A
	RCC->AHB4ENR |= RCC_AHB4ENR_GPIODEN | RCC_AHB4ENR_GPIOEEN;
    (void) RCC->AHB4ENR;

	// Clear Mode Register Bits
	 GPIOD->MODER &= ~(GPIO_MODER_MODE0 | GPIO_MODER_MODE5 );
                      
	 GPIOE->MODER &= ~(GPIO_MODER_MODE10 | GPIO_MODER_MODE0 |
                      GPIO_MODER_MODE9 );

    // Configure GPIO Mode to 'Output': 
    // Input(00) << PD05, PE10, PE00, PE09
    // Output(01) << PD00
    // AlterFunc(10) 
    // Analog(11)
    GPIOD->MODER |= (GPIO_MODER_MODE0_0);

    // Configure GPIO Output Type to 'Push-Pull':
		// Output push-pull (0),
		// Output open drain (1)
		// Push-Pull (0) on all 7 pins
    GPIOD->OTYPER &= ~( GPIO_OTYPER_OT0 );

	// Configure GPIO Pull-Up/Pull-Down to 'No Pull-up or Pull-down':
		// No pull-up, pull-down (00),
		// Pull-up (01),
		// Pull-down (10),
		// Reserved (11)

	// Clear PUPDR4..10; set Pull-Down (10 = _1) on Row inputs PD07..PD10
    GPIOD->PUPDR &= ~(GPIO_PUPDR_PUPD5 | GPIO_PUPDR_PUPD0 );
    GPIOD->PUPDR |=  (GPIO_PUPDR_PUPD5_0 );

    GPIOE->PUPDR &= ~(GPIO_PUPDR_PUPD10 | GPIO_PUPDR_PUPD0 |
                      GPIO_PUPDR_PUPD9 );
    GPIOE->PUPDR |=  (GPIO_PUPDR_PUPD10_0 | GPIO_PUPDR_PUPD0_0 |
                      GPIO_PUPDR_PUPD9_0 );
}

// =============================================================================

unsigned char get_KeyPad_1x4_state ()
{
	GPIOD->ODR &= ~GPIO_ODR_OD0;
	
    if ((GPIOD->IDR & GPIO_IDR_ID5) == 0U) return '3'; // Cancel / Hang Up
    if ((GPIOE->IDR & GPIO_IDR_ID10) == 0U) return '4'; // Pick Up / Answer
    if ((GPIOE->IDR & GPIO_IDR_ID0) == 0U) return '1'; // Spare
    if ((GPIOE->IDR & GPIO_IDR_ID9) == 0U) return '2'; // Door Unlock

    return 0xFFU;
}

