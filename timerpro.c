
#include <LPC21xx.h>       // Header file for LPC2148 microcontroller registers
#include "timerpro.h"      // Header file containing Timer0 function declarations

// Bit 1 of Timer Control Register (T0TCR)
// 1 = Reset Timer0 counter and prescale counter
#define T_CNT_RST (1<<1)

// Bit 0 of Timer Control Register (T0TCR)
// 1 = Enable Timer0
// 0 = Disable Timer0
#define T_CNT_EN  (1<<0)

// Function to initialize Timer0
void timer0_init(void)
{
    // Reset Timer0
    T0TCR = T_CNT_RST;

    // Configure the prescale register
    // PCLK = 15 MHz
    // PR = 14999
    // Timer counter increments once for every 1 ms
    T0PR = 14999;

    // Clear Timer0 counter register
    T0TC = 0;

    // Clear Timer0 prescale counter register
    T0PC = 0;

    // Enable Timer0
    T0TCR = T_CNT_EN;
}

// Function to return the current Timer0 count in milliseconds
unsigned int millis(void)
{
    return T0TC;             // Return the current timer counter value
}
