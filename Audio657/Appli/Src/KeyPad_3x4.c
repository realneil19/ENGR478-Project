#include <stdbool.h>
#include <stddef.h>
#include "stm32n657xx.h"
#include "KeyPad_3x4.h"
#include "LEDs.h"

static const unsigned char key_map [12] =
{
	'1', '2', '3' ,
	'4', '5', '6' ,
	'7', '8', '9' ,
	'*', '0', '#'
};

// =============================================================================
// Pin Assignments for n657
// Contiguous GPIOD block (PD04..PD10):
// PD00 = Col 1, PD08 = Col 2, PD09 = Col 3 (Outputs)
// PD05 = Row 1, PE10 = Row 2, PE00 = Row 3, PE09 = Row 4 (Pull-Down Inputs)

void KeyPad_3x4_Init (void)
{
	// 1. Enable the clock to GPIO Port A
	RCC->AHB4ENR |= RCC_AHB4ENR_GPIODEN | RCC_AHB4ENR_GPIOEEN;
	(void) RCC->AHB4ENR;
	
    // 2. Configure GPIO Mode to 'Output':
		// Input(00) <--- set pins to input
		// Output(01) <--- set pins to output
		// AlterFunc(10),
		// Analog(11)
	GPIOD->MODER &= ~(GPIO_MODER_MODE0 | GPIO_MODER_MODE8 | GPIO_MODER_MODE9 |
                      GPIO_MODER_MODE5 );
                      
	GPIOE->MODER &= ~(GPIO_MODER_MODE0 | GPIO_MODER_MODE10 | GPIO_MODER_MODE9 );

    // 2. Configure GPIO Mode to 'Output': 
    // Input(00)
    // Output(01) <<
    // AlterFunc(10) 
    // Analog(11)
	// PD00, PD08, PD09 = Output (01) for Columns 1..3
    GPIOD->MODER |= (GPIO_MODER_MODE0_0 | GPIO_MODER_MODE8_0 
			| GPIO_MODER_MODE9_0 );

    // 3. Configure GPIO Output Type to 'Push-Pull':
		// Output push-pull (0),
		// Output open drain (1)
		// Push-Pull (0) on all 7 pins
    GPIOD->OTYPER &= ~(GPIO_OTYPER_OT0 | GPIO_OTYPER_OT8 | GPIO_OTYPER_OT9 |
                       GPIO_OTYPER_OT5 );
                       
    GPIOE->OTYPER &= ~(GPIO_OTYPER_OT0 | GPIO_OTYPER_OT10 | GPIO_OTYPER_OT9 );

	// 4. Configure GPIO Pull-Up/Pull-Down to 'No Pull-up or Pull-down':
		// No pull-up, pull-down (00),
		// Pull-up (01),
		// Pull-down (10),
		// Reserved (11)

	// Clear PUPDR4..10; set Pull-Down (10 = _1) on Row inputs PD07..PD10
    GPIOD->PUPDR &= ~(GPIO_PUPDR_PUPD0 | GPIO_PUPDR_PUPD8 
			| GPIO_PUPDR_PUPD9 | GPIO_PUPDR_PUPD5 );

    GPIOE->PUPDR &= ~(GPIO_PUPDR_PUPD10 | GPIO_PUPDR_PUPD0 
			| GPIO_PUPDR_PUPD9 );


    GPIOD->PUPDR |=  (GPIO_PUPDR_PUPD5_1 );

    GPIOE->PUPDR |=  (GPIO_PUPDR_PUPD10_1 | GPIO_PUPDR_PUPD9_1 |
                      GPIO_PUPDR_PUPD9_1 );
}

// =============================================================================

unsigned char get_KeyPad_3x4_state ()
{
	int nKey = -1;
	unsigned char szKey = 0xFF;
	bool pin_high;
    
    for (uint32_t col = 0U; col < 3U; col++)
    {
		switch (col) // turn on column pin
		{
			case 0:	GPIOD->ODR |= GPIO_ODR_OD0; break;
			case 1:	GPIOD->ODR |= GPIO_ODR_OD8; break;
			case 2:	GPIOD->ODR |= GPIO_ODR_OD9; break;
		}

        for (volatile int d = 0; d < 60; d++) {} // Allow line capacitance to settle

        uint32_t idr = GPIOD->IDR;
        for (uint32_t row = 0U; row < 4U; row++)
        {
			switch (row)
			{
				case 0: pin_high = ((GPIOD->IDR & GPIO_IDR_ID5) != 0U); break;
				case 1: pin_high = ((GPIOE->IDR & GPIO_IDR_ID10) != 0U); break;
				case 2: pin_high = ((GPIOE->IDR & GPIO_IDR_ID0) != 0U); break;
				case 3: pin_high = ((GPIOE->IDR & GPIO_IDR_ID9) != 0U); break;
			}

			if (pin_high)
				nKey = (row * 3) + col;
        }

		switch (col) // turn off column pins
		{
			case 0: GPIOD->ODR &= ~GPIO_ODR_OD0; break;
			case 1: GPIOD->ODR &= ~GPIO_ODR_OD8; break;
			case 2: GPIOD->ODR &= ~GPIO_ODR_OD9; break;
		}
    }

	if (nKey != -1)
		szKey = key_map [nKey];

	return (szKey);
}

