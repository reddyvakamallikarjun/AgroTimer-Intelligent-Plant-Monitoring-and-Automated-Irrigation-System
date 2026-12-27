#ifndef TIMER_H
#define TIMER_H

// Initializes Timer0 peripheral
// Configures Timer0 to generate a time base for millisecond counting
void timer0_init(void);

// Returns the elapsed time in milliseconds
// Used to calculate pump running time and irrigation duration
unsigned int millis(void);

#endif