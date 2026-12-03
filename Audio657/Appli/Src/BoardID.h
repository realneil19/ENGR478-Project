#pragma once
#include <stdint.h>

// ============================================================================
// Shared System State & Track Buffer
// ============================================================================
typedef enum
{
    BOARDID_NOTSET = 0,
    BOARDID_FRONT_DOOR = (1 << 0U),
    BOARDID_TENANT_A = (1 << 1U),
    BOARDID_TENANT_B = (1 << 2U),
    BOARDID_TENANT_C = (1 << 3U)
} BoardIDState;

extern BoardIDState;

void BoardID_Init (void);
int get_BoardID (void);

