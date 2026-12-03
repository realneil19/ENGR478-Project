#include "LEDs.h"
#include "stm32n657xx.h"
#include <stdbool.h>

// =====================================================================

bool bInitialized = false;

// =====================================================================
// Toggle LED
// PG00 .. LED 0 .. On Board LED

void configure_LED (void)
{
	// 1. Enable the clock to GPIO Port A
	RCC->AHB4ENR |= RCC_AHB4ENR_GPIOGEN;

    // 2. Configure GPIO Mode to 'Output': 
    // Input(00)
    // Output(01)
    // AlterFunc(10) 
    // Analog(11)
	GPIOG->MODER &= ~GPIO_MODER_MODE0; // set bits 10, 11 to 0
	GPIOG->MODER |= GPIO_MODER_MODE0_0; // set bit 10 to 1

    // 3. Configure GPIO Output Type to 'Push-Pull': 
    // Output push-pull (0), 
    // Output open drain (1)
	GPIOG->OTYPER &= ~GPIO_OTYPER_OT0;

    // 4. Configure GPIO Pull-Up/Pull-Down to 
    // 'No Pull-up or Pull-down': 
    // No pull-up, pull-down (00), 
    // Pull-up (01), 
    // Pull-down (10), 
    // Reserved (11)
	GPIOG->PUPDR &= ~GPIO_PUPDR_PUPD0;
}

// Modular function to turn on the LD2 LED.
void turn_on_LED ()
{ GPIOG->ODR |= GPIO_ODR_OD0; }

// Modular function to turn off the LD2 LED.
void turn_off_LED ()
{ GPIOG->ODR &= ~GPIO_ODR_OD0; }

// Modular function to toggle the LD2 LED.
void toggle_LED ()
{ GPIOG->ODR ^= GPIO_ODR_OD0; }

//======================================================================
// Configure  as General-Purpose Outputs (01)
// PG00 (Green)
// PG08 (Blue) 
// PG10 (Red)

void LEDs_Init(void)
{
 	if (bInitialized)
		return;
		
 	// 1. Enable the clock to GPIO Port A
   RCC->AHB4ENR |= RCC_AHB4ENR_GPIOGEN;
    (void)RCC->AHB4ENR;

	// 1. Clear target LED ports
    GPIOG->MODER &= ~(GPIO_MODER_MODE0 | GPIO_MODER_MODE8 
			| GPIO_MODER_MODE10);

    // 2. Configure GPIO Mode to 'Output': 
    // Input(00)
    // Output(01) <<
    // AlterFunc(10) 
    // Analog(11)
    GPIOG->MODER |= (GPIO_MODER_MODE0_0 | GPIO_MODER_MODE8_0   
			| GPIO_MODER_MODE10_0);

    // 3. Configure GPIO Output Type to 'Push-Pull': 
    // Output push-pull (0) <<
    // Output open drain (1)
    GPIOG->OTYPER &= ~(GPIO_OTYPER_OT0 | GPIO_OTYPER_OT8 
			| GPIO_OTYPER_OT10);

    // 4. Configure GPIO Pull-Up/Pull-Down to 
    // 'No Pull-up or Pull-down': 
    // No pull-up, pull-down (00) <<
    // Pull-up (01)
    // Pull-down (10) 
    // Reserved (11)
    GPIOG->PUPDR &= ~(GPIO_PUPDR_PUPD0 | GPIO_PUPDR_PUPD8
			| GPIO_PUPDR_PUPD10_Msk);

    // Start all LEDs OFF atomically
    GPIOG->ODR |= (GPIO_ODR_OD0 | GPIO_ODR_OD8 
			| GPIO_ODR_OD10 );
	
	bInitialized = true;
}

// --- Green LED (PG00) ---
void Green_Off(void)     { GPIOG->ODR |= GPIO_ODR_OD0; }
void Green_On(void)    { GPIOG->ODR &= ~GPIO_ODR_OD0; }
void Green_Toggle(void) { GPIOG->ODR ^= GPIO_ODR_OD0; }

// --- Blue LED (PG08) ---
void Blue_Off(void)      { GPIOG->ODR |= GPIO_ODR_OD8; }
void Blue_On(void)     { GPIOG->ODR &= ~GPIO_ODR_OD8; }
void Blue_Toggle(void)  { GPIOG->ODR ^= GPIO_ODR_OD8; }

// --- Red LED (PG10) ---
void Red_Off(void)       { GPIOG->ODR |= GPIO_ODR_OD10; }
void Red_On(void)      { GPIOG->ODR &= ~GPIO_ODR_OD10; }
void Red_Toggle(void)   { GPIOG->ODR ^= GPIO_ODR_OD10; }
