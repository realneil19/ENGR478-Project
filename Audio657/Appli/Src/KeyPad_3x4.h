#pragma once
#include <stdint.h>

void KeyPad_3x4_Init ();
unsigned char get_KeyPad_3x4_state ();
void KeyPad_3x4_Init ();
void KeyPad_3x4_test ();

void KeyPad_3x4_callback (void * cb);
void KeyPad_3x4_Interrupt (void);

void KeyPad_3x4_Test (void);
