#include <LPC21xx.h>
#include "types.h"
#include "delay.h"
#include "lcdpro.h"
#include "gpiopro.h"
#include "interruptpro.h"

// VIC interrupt channel numbers
#define EINT1_VIC_CHNO 15
#define EINT2_VIC_CHNO 16

// External interrupt numbers
#define EXT_INT1 1
#define EXT_INT2 2

// Global interrupt flags
// 0 = No configuration request, 1 = Configuration requested
volatile unsigned char config_request = 0;

// 0 = Emergency inactive, 1 = Emergency stop activated
volatile unsigned char emergency_latched = 0;


// Initializes EINT1 and EINT2 external interrupts
void interrupt_init(void)
{
    // Configure P0.3 as EINT1 and P0.7 as EINT2
    // PINSEL0 selects the alternate function of GPIO pins
    PINSEL0 &= ~((3 << 6) | (3 << 14));

    // Select external interrupt function for P0.3 and P0.7
    PINSEL0 |= ((3 << 6) | (3 << 14));

    // Configure EINT1 and EINT2 as edge-sensitive interrupts
    // EXTMODE bit = 1 means edge-sensitive mode
    EXTMODE = ((1 << EXT_INT1) | (1 << EXT_INT2));

    // Configure both interrupts for falling-edge detection
    // EXTPOLAR bit = 0 means falling-edge triggered
    EXTPOLAR &= ~((1 << EXT_INT1) | (1 << EXT_INT2));

    // Clear any pending external interrupt flags
    // Writing 1 to the corresponding bit clears the flag
    EXTINT = (1 << EXT_INT1) | (1 << EXT_INT2);

    // Configure EINT2 (VIC channel 16) as FIQ interrupt
    // VICIntSelect bit = 1 selects FIQ
    VICIntSelect = (1 << EINT2_VIC_CHNO);

    // Configure EINT1 as IRQ interrupt
    // Assign EINT1 ISR address to VIC vector slot 0
    VICVectAddr0 = (unsigned)eint1_irq_isr;

    // Enable the EINT1 vector slot and select VIC channel 15
    VICVectCntl0 = (1 << 5) | EINT1_VIC_CHNO;

    // Enable EINT1 and EINT2 interrupts in the VIC
    VICIntEnable |= (1 << EINT1_VIC_CHNO) |
                    (1 << EINT2_VIC_CHNO);
}


// EINT1 Interrupt Service Routine (IRQ)
// Called when the configuration switch is pressed
void eint1_irq_isr(void)__irq
{
    // Set configuration request flag
    // Main program checks this flag and opens the configuration menu
    config_request = 1;

    // Clear the EINT1 interrupt flag
    EXTINT = (1 << EXT_INT1);

    // Inform the VIC that IRQ servicing is completed
    VICVectAddr = 0;
}


// EINT2 Fast Interrupt Service Routine (FIQ)
// Called when the emergency switch is pressed
void eint2_fiq_isr(void)__irq
{
    // Immediately turn OFF the pump by making P0.4 LOW
    IOCLR0 = (1 << PUMP_PIN);

    // Set emergency latch flag
    // Emergency remains active until it is cleared by the confirmation procedure
    emergency_latched = 1;

    // Clear the EINT2 interrupt flag
    EXTINT = (1 << EXT_INT2);
}