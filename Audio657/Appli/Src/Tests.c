#include <stdint.h>
#include "stm32n657xx.h"  // Direct CMSIS Register Definitions
#include <stdbool.h>
#include <stddef.h>
#include "Button.h"
#include "BoardID.h"
#include "DoorLock.h"
#include "LCD.h"
#include "KeyPad_1x4.h"
#include "KeyPad_3x4.h"

// ================================================================================

void BoardID_Test (void)
{
	int nID = get_BoardID ();
}

// ================================================================================

void ButtonLED_Test (void)
{
	for(int i=0; i<10000; i++);		// 1. Implement a simple delay to control the LED blinking speed

	if (get_Button_state ())	// check button state
	{
		Green_Toggle ();           //2. Toggle the LED
		for(int t=0; t<100000; t++);
	}

	if (get_Button_state ())	// check button state
	{
		Green_Toggle ();           //2. Toggle the LED
		for(int t=0; t<100000; t++);
	}
}

// =============================================================================

int Button_Test (void)
{
	// test_GPIO_Pin (GPIO_PORT_A, 10U);
	// test_GPIO_Pin (GPIO_PORT_A, 15U);

	LEDs_Init ();
	Button_Init ();
	// __enable_irq (); // Enable global interrupts

    for (int i = 0; i < 10; i++)
	{
		Green_Toggle ();           //2. Toggle the LED
		for(int t=0; t<1000000; t++);
	}

    while (1)
    {
		ButtonLED_Test ();

        int a = 1;
        // __WFI(); // un-comment when in production
    }
}

// ================================================================================

void LCD_Test (void)
{
    LCD_Init();
    LCD_PrintLine (0U, "Building Intercom");
    LCD_PrintLine (1U, "Press * UP # DN");
}

// =============================================================================

void KeyPad_1x4_Test (void)
{

    // Initialize the LEDs and KeyPad
    LEDs_Init ();
    KeyPad_1x4_Init ();

    unsigned char szKey, szPrevKey;
    int nCount = 0;

    // Infinite loop to toggle the LED, making it blink at a specified frequency.
    while(1)
    {
    	// Implement a simple delay to control the LED blinking speed
    	if (nCount == 0)
    		for (int i=0; i<(1 << 20); i++);

		for(int t=0; t<(1 << 17); t++);

        szKey = get_KeyPad_1x4_state ();
        if (szKey == 0xFF)	// check button state
        {
        	szPrevKey = '0xFF';
        	continue;
        }

        if (szKey != szPrevKey)
        switch (szKey)
        {
        	case '1': nCount = 2; break;
        	case '2': nCount = 4; break;
        	case '3': nCount = 6; break;
        	case '4': nCount = 8; break;
        }

        szPrevKey = szKey;

        if (nCount > 0)
        {
        	nCount--;
        	Red_Toggle();
        }

    }
}

// =============================================================================

void KeyPad_3x4_Test ()
{
    int i;
    //1. Invoke configure_LED_pin() to initialize PA5 as an output pin, interfacing with the LD2 LED.
    LEDs_Init ();
    KeyPad_3x4_Init ();

    unsigned char szKey;

    LCD_PrintLine (0U, "Press any key");
    LCD_PrintLine (1U, "on the 3x4 KeyPad");

    // Infinite loop to toggle the LED, making it blink at a specified frequency.
    while(1)
    {
        for(i=0; i<10000; i++);	// 1. Implement a simple delay to control the LED blinking speed

        szKey = get_KeyPad_3x4_state ();
        if (szKey != 0xFF)	// check button state
        {
        	Red_Toggle();           //2. Toggle the LED
        	for(i=0; i<100000; i++);
        }
    }
}

// =====================================================================
// test the door lock with the blue button

void DoorLock_Test (void)
{
	Button_Init ();
    LCD_Init ();
    KeyPad_3x4_Init ();
    DoorLock_Init ();

	LCD_PrintLine (0U, "Press the * key");
    LCD_PrintLine (1U, "on the 3x4 KeyPad");

    unsigned char szKey;

	while (true)
	{
		szKey = get_KeyPad_3x4_state ();
        if (szKey == '*')
        {
        	Red_Toggle ();
        	DoorLock_Toggle ();
        }

		if (get_Button_state ())
		{
			Red_Toggle ();
			DoorLock_Toggle ();
		}
	}
}


// =====================================================================

void KeyPad_LCD_Test (void)
{
    int i;
    //1. Invoke configure_LED_pin() to initialize PA5 as an output pin, interfacing with the LD2 LED.
    LCD_Init ();
    KeyPad_3x4_Init ();

    unsigned char szKey;


    // Infinite loop to toggle the LED, making it blink at a specified frequency.
    while(1)
    {
        for(i=0; i<10000; i++);	// 1. Implement a simple delay to control the LED blinking speed

        szKey = get_KeyPad_3x4_state ();
        if (szKey != 0xFF)	// check button state
        {
        	char * szLine2 = "                  ";
        	szLine2 [0] = szKey;

            LCD_PrintLine (0U, "Press Any Key");
            LCD_PrintLine (1U, szLine2);
        }

        if (szKey == '*')
        {
        	Red_Toggle ();
        	DoorLock_Toggle ();
        }
    }
}
