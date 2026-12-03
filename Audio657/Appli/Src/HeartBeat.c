#include "stm32n657xx.h"
#include <stdbool.h>
#include "HeartBeat.h"
#include "LEDs.h"

// =====================================================================
// Heartbeat LED (PG08 .. Blue LED LD2 on NUCLEO-N657X0-Q)

static volatile uint32_t systick_ms = 0U;
static volatile bool bSystem_Error = false;

void Heartbeat_Init (uint32_t cpu_freq_hz)
{
    LEDs_Init ();
    SysTick_Config (cpu_freq_hz / 1000U); // 1 ms tick interrupt
}

void SysTick_Handler (void)
{
    systick_ms++;
    if ((systick_ms % 500U) == 0U)
    {
		// Toggle Blue LED every 500 ms (1 Hz)
        Blue_Toggle(); 
        
        // Toggle Red LED when an error occures
        if (bSystem_Error) 
			Red_Toggle (); // 
    }
}

void HeartBeat_setError (void)
{ bSystem_Error = true; }

uint32_t Heartbeat_GetTickMs(void)
{  return systick_ms; }

void HeartBeat_clearError (void)
{ bSystem_Error = false; }
