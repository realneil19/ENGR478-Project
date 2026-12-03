#include "stm32n657xx.h"
#include <stdbool.h>
#include <math.h>

#include "BoardID.h"

#include "Audio_Common.h"
#include "Button.h"
#include "Ethernet.h"
#include "HeartBeat.h"
#include "LCD.h"
#include "LEDs.h"
#include "Microphone.h"
#include "Speaker.h"

#include "Building.h"
#include "Tenant.h"

#include "System.h"

// =====================================================================

#include "Ethernet_Test.h"
#include "Microphone_Test.h"
#include "Speaker_Tests.h"
#include "Tests.h"

// =====================================================================

int nID = BOARDID_NOTSET;

extern uint32_t g_pfnVectors[]; // Standard ST startup symbol for the vector table

static int nTest = 0;
/*
 * 1 .. board ID test
 * 2 .. button test
 * 3 .. LCD test
 * 4 .. speaker test - plays a sine wave
 * 5 .. microphone test - capture / play back audio
 * 6 .. ethernet test 1 - MD IO state query
 * 7 .. ethernet test 2 - led toggle test
 * 8 .. ethernet test 3 - audio capture / play back test
 */

// =====================================================================

void System_Init (void)
{
    // get the vector table
    SCB->VTOR = (uint32_t)g_pfnVectors;
    __DSB(); // disable 
    __ISB(); // enable 

	// Power up VDDIO2/3/4/5 rails for Port F (ETH) and Port G (Speaker/LEDs)
    RCC->AHB4ENR |= RCC_AHB4ENR_PWREN;
    (void)RCC->AHB4ENR;
    PWR->SVMCR1 |= PWR_SVMCR1_VDDIO4SV;
    PWR->SVMCR2 |= PWR_SVMCR2_VDDIO5SV;
    PWR->SVMCR3 |= PWR_SVMCR3_VDDIO2SV | PWR_SVMCR3_VDDIO3SV;

	// Initialize components 
    BoardID_Init ();
    if (nTest == 1) BoardID_Test ();

    LEDs_Init ();
    Heartbeat_Init (64000000U);

    Button_Init ();
    if (nTest == 2) Button_Test ();

    LCD_Init ();
    if (nTest == 3) LCD_Test ();

    Speaker_Init ();
    if (nTest == 4) Speaker_Test ();

    Microphone_Init ();
    if (nTest == 5) Microphone_Test ();

	if (!Ethernet_Init())
	{
        HeartBeat_setError();
        __WFI ();
	}
	if (nTest == 6) Ethernet_Test_1 ();
	if (nTest == 7) Ethernet_Test_2 ();
	if (nTest == 8) Ethernet_Test_3 ();

	// enable IRQs
    __enable_irq();
    
    // Determine the Board Type
	nID = get_BoardID ();

    switch (nID)
    {
		case BOARDID_FRONT_DOOR:
			Building_Init (nID);
			break;
			
		case BOARDID_TENANT_A:
		case BOARDID_TENANT_B:
		case BOARDID_TENANT_C:
			Tenant_Init (nID);
			break;
			
		default:
			HeartBeat_setError ();
	}
}

void System_Run(void)
{
    switch (nID)
    {
        case BOARDID_FRONT_DOOR:
            Building_Run ();
            break;

        case BOARDID_TENANT_A:
        case BOARDID_TENANT_B:
        case BOARDID_TENANT_C:
            Tenant_Run ();
            break;

        default:
            HeartBeat_setError ();
            while (true)
				__WFI ();
				
            break;
    }
}
