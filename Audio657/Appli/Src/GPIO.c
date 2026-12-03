#include <stddef.h>
#include "stm32n657xx.h"
#include "GPIO.h"

// ================================================================================
/*
 	// Enable the clock to GPIO Port A
	RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN;

    // Configure GPIO Mode to 'Output':
		// Input(00) <-- set to input
		// Output(01)
		// AlterFunc(10)
		// Analog(11)
	GPIOC->MODER &= ~GPIO_MODER_MODE13; // set bits 13 to 0

    // Configure Pin Speed
    GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED3_Msk;
    GPIOG->OSPEEDR |= GPIO_OSPEEDR_OSPEED1_Msk | GPIO_OSPEEDR_OSPEED2_Msk;

    // Configure GPIO Output Type to 'Push-Pull':
		// Output push-pull (0) <-- set to push pull
		// Output open drain (1)
	GPIOC->OTYPER &= ~GPIO_OTYPER_OT13;

	// Configure GPIO Pull-Up/Pull-Down to 'No Pull-up or Pull-down':
		// No pull-up, pull-down (00) <-- set to no pull up / down
		// Pull-up (01)
		// Pull-down (10)
		// Reserved (11)
	GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD13;
	GPIOC->PUPDR |= GPIO_PUPDR_PUPD13_1;

	// Alternate Function
    GPIOA->AFR[0] &= ~GPIO_AFRL_AFSEL3_Msk;
    GPIOA->AFR[0] |=  (SAI1_B_GPIO_AF << GPIO_AFRL_AFSEL3_Pos);

    GPIOG->AFR[0] &= ~(GPIO_AFRL_AFSEL1_Msk | GPIO_AFRL_AFSEL2_Msk);
    GPIOG->AFR[0] |=  (SAI1_B_GPIO_AF << GPIO_AFRL_AFSEL1_Pos)
                   |  (SAI1_B_GPIO_AF << GPIO_AFRL_AFSEL2_Pos);

 */

// ================================================================================

void test_GPIO_Pin (GPIO_PortId portID, uint32_t pin)
{
	GPIO_TypeDef * port = NULL;
	uint32_t pin_mask  = 1U << pin;
    uint32_t mode_mask = 3U << (pin * 2U); // binary 11: clear both bits
    uint32_t output_mode = 1U << (pin * 2U); // binary 01: output mode
    uint32_t pupr_mask = 3U << (pin * 2U);
    
	switch (portID)	
    {
        case GPIO_PORT_A: 
			port = GPIOA;
			RCC->AHB4ENR |= RCC_AHB4ENR_GPIOAEN; 
			break;
        
        case GPIO_PORT_B: 
			port = GPIOB;
			RCC->AHB4ENR |= RCC_AHB4ENR_GPIOBEN; 
			break;
        
        case GPIO_PORT_C: 
			port = GPIOC;
			RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN; 
			break;
        
        case GPIO_PORT_E: 
			port = GPIOE;
			RCC->AHB4ENR |= RCC_AHB4ENR_GPIOEEN; 
			break;
        
        case GPIO_PORT_G: 
			port = GPIOG;
			RCC->AHB4ENR |= RCC_AHB4ENR_GPIOGEN; 
			break;
        
        default:
            return;
    }

    // Configure the selected pin as a general-purpose output
    port->MODER &= ~mode_mask;
    port->MODER |= output_mode;

    // Push-pull output, no pull-up or pull-down
    port->OTYPER &= ~pin_mask;
    port->PUPDR &= ~pupr_mask;

    while (1)
    {
        port->ODR ^= pin_mask;

        for (volatile uint32_t i = 0; i < 100000; i++);
    }
}

// ================================================================================


