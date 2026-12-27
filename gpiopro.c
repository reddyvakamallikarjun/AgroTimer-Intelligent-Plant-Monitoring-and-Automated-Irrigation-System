
#include <LPC21xx.h>       // Header file containing LPC2148 hardware registers
#include "types.h"         // Header file containing user-defined data types (u8, u32, s8)
#include "delay.h"         // Header file containing delay functions
#include "gpiopro.h"       // Header file containing GPIO pin definitions and function prototypes
#include "lcdpro.h"        // Header file containing LCD functions

//============================================================
//                    GLOBAL VARIABLE
//============================================================

// Static variable stores the current pump status.
// 0 = Pump OFF.
// 1 = Pump ON.
// static means this variable can only be accessed within this C file.
static u8 pump_state = 0;


//============================================================
//                  GPIO INITIALIZATION FUNCTION
//============================================================

void init_GPIO(void)
{
    // Configure P0.4 as GPIO pin.
    // P0.4 is connected to the water pump control circuit.
    // PINSEL0 bits 9:8 control P0.4.
    // 00 selects GPIO functionality.
    PINSEL0 &= ~(3<<8);

    // Configure P0.18 and P0.19 as GPIO pins.
    // PINSEL1 bits 5:4 control P0.18.
    // PINSEL1 bits 7:6 control P0.19.
    // 00 selects GPIO functionality for both pins.
    PINSEL1 &= ~((3<<4)|(3u<<6));

    // Configure pump pin as OUTPUT.
    // IODIR0 controls the direction of Port 0 pins.
    // 1 = Output.
    // 0 = Input.
    // PUMP_PIN represents the pump control pin number.
    IODIR0 |= (1<<PUMP_PIN);

    // Configure SW1 and SW2 pins as INPUT.
    // Switches are used to provide user input.
    // Clearing the corresponding bits makes them inputs.
    IODIR0 &= ~((1<<SW1_PIN)|(1<<SW2_PIN));

    // Initially turn OFF the pump.
    // This ensures the pump remains OFF during initialization.
    pump_OFF();
}


//============================================================
//                    PUMP ON FUNCTION
//============================================================

void pump_ON(void)
{
    // Set the pump output pin HIGH.
    // IOSET0 is used to set the selected Port 0 output bit.
    // Other GPIO output bits remain unchanged.
    // PUMP_PIN represents the pump control pin.
    IOSET0 = (1u<<PUMP_PIN);

    // Update software pump status.
    // 1 indicates that the pump is ON.
    pump_state = 1;
}


//============================================================
//                    PUMP OFF FUNCTION
//============================================================

void pump_OFF(void)
{
    // Clear the pump output pin.
    // IOCLR0 is used to make the selected Port 0 output LOW.
    // Other GPIO output bits remain unchanged.
    IOCLR0 = (1u<<PUMP_PIN);

    // Update software pump status.
    // 0 indicates that the pump is OFF.
    pump_state = 0;
}


//============================================================
//                   PUMP STATUS FUNCTION
//============================================================

u8 pump_status(void)
{
    // Return the current pump status.
    // Returns 1 when pump is ON.
    // Returns 0 when pump is OFF.
    return pump_state;
}


//============================================================
//                 SW1 MODE SWITCH READING FUNCTION
//============================================================

u8 read_SW1_mode(void)
{
    // SW1 is an active-low switch.
    // Active-low means:
    // HIGH = Switch not pressed.
    // LOW  = Switch pressed.

    // Read SW1 input pin using IOPIN0 register.
    // If the selected bit is 0, the switch is pressed.
    if((IOPIN0 & (1 << SW1_PIN)) == 0)
    {
        // Wait for 20 milliseconds.
        // This removes unwanted signal changes caused by switch bouncing.
        delay_ms(20);

        // Check the switch again after debounce delay.
        // If it is still LOW, consider it a valid press.
        if((IOPIN0 & (1 << SW1_PIN)) == 0)
        {
            // Wait until the switch is released.
            // The loop continues while the switch remains LOW.
            while((IOPIN0 & (1 << SW1_PIN)) == 0);

            // Wait for 20 milliseconds to debounce switch release.
            delay_ms(20);

            // Check again to ensure the switch is stably released.
            while((IOPIN0 & (1 << SW1_PIN)) == 0);

            // Return 1 to indicate one valid SW1 press event.
            return 1;
        }
    }

    // Return 0 when no valid switch press is detected.
    return 0;
}


//============================================================
//                 SW2 SWITCH READING FUNCTION
//============================================================

u8 read_SW2_pressed(void)
{
    // SW2 is also an active-low switch.
    // HIGH = Switch released.
    // LOW  = Switch pressed.

    // Check whether SW2 is pressed.
    // IOPIN0 reads the current input status of Port 0.
    // & masks the required switch bit.
    if((IOPIN0 & (1 << SW2_PIN)) == 0)
    {
        // Wait for 20 milliseconds to eliminate switch bouncing.
        delay_ms(20);

        // Check whether the switch is still pressed.
        if((IOPIN0 & (1 << SW2_PIN)) == 0)
        {
            // Wait until the user releases SW2.
            // The loop exits when the input becomes HIGH.
            while((IOPIN0 & (1 << SW2_PIN)) == 0);

            // Wait for 20 milliseconds to confirm stable release.
            delay_ms(20);

            // Verify that the switch remains released.
            while((IOPIN0 & (1 << SW2_PIN)) == 0);

            // Return 1 to indicate one valid SW2 press event.
            return 1;
        }
    }

    // Return 0 when SW2 is not pressed.
    return 0;
}
