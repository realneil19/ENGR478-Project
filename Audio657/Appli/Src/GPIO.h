#pragma once
#include <stdint.h>

typedef enum
{
    GPIO_PORT_A,
    GPIO_PORT_B,
    GPIO_PORT_C,
    GPIO_PORT_E,
    GPIO_PORT_G
} GPIO_PortId;

void test_GPIO_Pin (GPIO_PortId portID, uint32_t pin);

