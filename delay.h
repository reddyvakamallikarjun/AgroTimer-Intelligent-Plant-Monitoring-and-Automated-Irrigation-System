#ifndef DELAY_H
#define DELAY_H

#include "types.h"       // Includes user-defined data types

// Generates delay in microseconds
// tdly: Delay duration in microseconds
void delay_us(u32 tdly);

// Generates delay in milliseconds
// tdly: Delay duration in milliseconds
void delay_ms(u32 tdly);

// Generates delay in seconds
// tdly: Delay duration in seconds
void delay_s(u32 tdly);

#endif