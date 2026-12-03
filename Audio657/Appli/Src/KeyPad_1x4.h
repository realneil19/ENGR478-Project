#pragma once
#include <stdint.h>

void KeyPad_1x4_Init ();
unsigned char get_KeyPad_1x4_state ();
void KeyPad_1x4_Init ();
void KeyPad_1x4_test ();

void KeyPad_1x4_callback (void * cb);
void KeyPad_1x4_Interrupt (void);

void KeyPad_1x4_Test (void);
