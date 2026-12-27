#ifndef KEYPAD_H
#define KEYPAD_H

#include "types.h"       // Includes user-defined data types

// Initializes the keypad GPIO pins
// Configures keypad rows as outputs and columns as inputs
void init_keypad(void);

// Scans the keypad and returns the pressed key
// Returns the corresponding key value when a key is pressed
u8 keypad_Getkey(void);

#endif