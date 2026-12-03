#include "DoorLock.h"
#include "stm32n657xx.h"
#include "Button.h"

#define DOORLOCK_UNLOCK_DURATION_MS  3000U

static bool     lock_is_open    = false;
static uint32_t unlock_start_ms = 0U;
static uint32_t current_tick_ms = 0U;

// ================================================================================
/*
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

 */


// =====================================================================
// Configure PE08 as General-Purpose Output (01), Push-Pull, No Pull-Up/Down

void DoorLock_Init(void)
{
 	// 1. Enable the clock to GPIO Port A
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOBEN;
    (void)RCC->AHB4ENR;

    // 2. Configure GPIO Mode to 'Output':
		// Input(00) <-- set to input
		// Output(01)
		// AlterFunc(10)
		// Analog(11)
    GPIOB->MODER   &= ~GPIO_MODER_MODE8_Msk;
    GPIOB->MODER   |=  GPIO_MODER_MODE8_0;

    // 3. Configure GPIO Output Type to 'Push-Pull':
		// Output push-pull (0) <-- set to push pull
		// Output open drain (1)
    GPIOB->OTYPER  &= ~GPIO_OTYPER_OT8;

	// 4. Configure GPIO Pull-Up/Pull-Down to 'No Pull-up or Pull-down':
		// No pull-up, pull-down (00) <-- set to no pull up / down
		// Pull-up (01)
		// Pull-down (10)
		// Reserved (11)
    GPIOB->PUPDR   &= ~GPIO_PUPDR_PUPD8_Msk;

    DoorLock_Close();
}


// =====================================================================
// Drive PE08 HIGH -> MOSFET ON -> Solenoid energized

void DoorLock_Open(void)
{
    GPIOB->BSRR     = GPIO_BSRR_BS8;   
    lock_is_open    = true;
    unlock_start_ms = current_tick_ms;
}

// =====================================================================
// Drive PE08 LOW -> MOSFET OFF -> Solenoid locked

void DoorLock_Close (void)
{
    GPIOB->BSRR  = GPIO_BSRR_BR8;      
    lock_is_open = false;
}

// =====================================================================
// A timer to lock the door after n milliseconds

void DoorLock_Service (uint32_t now_ms)
{
    current_tick_ms = now_ms;
    if (lock_is_open && ((now_ms - unlock_start_ms) >= DOORLOCK_UNLOCK_DURATION_MS))
        DoorLock_Close();
}

// =====================================================================
// Toggle Button State
void DoorLock_Toggle (void)
{
    GPIOB->ODR  ^= GPIO_ODR_OD8;
    lock_is_open = !lock_is_open;
}


// =====================================================================
// determine the state of the door lock

bool DoorLock_IsOpen (void)
{ return lock_is_open; }

