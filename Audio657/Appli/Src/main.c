#include "stm32n657xx.h"
#include <stdint.h>
#include "System.h"

// ===========================================================================

int main (void)
{
	System_Init ();
	System_Run ();
}

__attribute__((cmse_nonsecure_entry)) int secure_add_one(int value)
{ return value + 1; }
