#ifndef GPIO_H
#define GPIO_H

#include "types.h"       // Includes user-defined data types

// Pin configuration
#define PUMP_PIN   4     // P0.4: Pump control pin connected to LED
#define SW1_PIN    18    // P0.18: Mode selector switch (AUTO/MANUAL)
#define SW2_PIN    19    // P0.19: Manual watering request switch

// GPIO function declarations

void init_GPIO(void);      // Configures pump pin as output and switch pins as inputs

void pump_OFF(void);       // Makes P0.4 LOW to turn OFF the pump

void pump_ON(void);        // Makes P0.4 HIGH to turn ON the pump

u8 pump_status(void);      // Returns 1 if pump is ON, otherwise returns 0

u8 read_SW1_mode(void);    // Returns 1 for MANUAL mode and 0 for AUTO mode

u8 read_SW2_pressed(void); // Returns 1 if SW2 is pressed, otherwise returns 0
                            // Includes switch debouncing to avoid false triggering

#endif