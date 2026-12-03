#ifndef ETHERNET_TEST_H
#define ETHERNET_TEST_H

#include "stm32n657xx.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "CallState.h"


// ========================================================================
/* Diagnostics & Standalone Bench Tests */

void get_Ethernet_Diags (void);
void Ethernet_Test_1 (void); // MDIO Test
void Ethernet_Test_2 (void); // Toggle Test
void Ethernet_Test_3( void); // Telephone Test

#endif /* ETHERNET_TEST_H */
