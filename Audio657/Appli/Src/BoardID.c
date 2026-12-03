#include "stm32n657xx.h"
#include <stdbool.h>
#include "BoardID.h"

// ================================================================================
/*

Board Assignment - 4 GPIO pins used to assign a boards ID and role
Jumper to ground 
 - PC04 - Pin 0 - Door Interlock
 - PC05 - Pin 1 - Tenant A
 - PC00 - Pin 2 - Tenant B
 - PC03 - Pin 3 - Tenant C

 */
 
static volatile BoardIDState nBoardID = BOARDID_NOTSET;
static volatile bool bBoard_Inited = false;
static bool bInited = false;

// ================================================================================

void BoardID_Init (void)
{
 	// 1. Enable the clock to GPIO Port A
	RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN;
	(void) RCC->AHB4ENR;

    // 2. Configure GPIO Mode to 'Output':
		// Input(00) <-- set to input
		// Output(01)
		// AlterFunc(10)
		// Analog(11)
	GPIOC->MODER &= 
		~( GPIO_MODER_MODE0
		 |  GPIO_MODER_MODE3
		 |  GPIO_MODER_MODE4
		 |  GPIO_MODER_MODE5
		 );

    // 3. Configure GPIO Output Type to 'Push-Pull':
		// Output push-pull (0) <-- set to push pull
		// Output open drain (1)
	GPIOC->OTYPER &=
		~( GPIO_OTYPER_OT0
		 |  GPIO_OTYPER_OT3
		 |  GPIO_OTYPER_OT4
		 |  GPIO_OTYPER_OT5
		 );

	// 4. Configure GPIO Pull-Up/Pull-Down to 'No Pull-up or Pull-down':
		// No pull-up, pull-down (00) <-- set to no pull up down / Jumper to GND
		// Pull-up (01)
		// Pull-down (10) 
		// Reserved (11)
	GPIOC->PUPDR &=
		~( GPIO_PUPDR_PUPD0
		 |  GPIO_PUPDR_PUPD3
		 |  GPIO_PUPDR_PUPD4
		 |  GPIO_PUPDR_PUPD5
		 );

	GPIOC->PUPDR |=
		( GPIO_PUPDR_PUPD0_0
		 |  GPIO_PUPDR_PUPD3_0
		 |  GPIO_PUPDR_PUPD4_0
		 |  GPIO_PUPDR_PUPD5_0
		 );
}

int get_BoardID (void)
{
	if (bBoard_Inited)
		return (nBoardID);
		
	BoardID_Init ();
	
	// when a pin is jumpered to GND, IDR reads 0
	bool pin3 = (GPIOC->IDR & GPIO_IDR_ID0) == 0U;
	bool pin4 = (GPIOC->IDR & GPIO_IDR_ID3) == 0U;
	bool pin1 = (GPIOC->IDR & GPIO_IDR_ID4) == 0U;
	bool pin2 = (GPIOC->IDR & GPIO_IDR_ID5) == 0U;
	
	nBoardID 
		= (pin1 * BOARDID_FRONT_DOOR)
		+ (pin2 * BOARDID_TENANT_A)
		+ (pin3 * BOARDID_TENANT_B)
		+ (pin4 * BOARDID_TENANT_C);
		
	bBoard_Inited = true;
	
	return (nBoardID);
}


