#include<LPC21xx.h>
#include"types.h"

#include"delay.h"
#include"gpiopro.h"
#include"lcdpro.h"

static u8 pump_state=0;
void init_GPIO(void)
{
    PINSEL0 &= ~(3<<8);             /* P0.4 GPIO */
    PINSEL1 &= ~((3<<4)|(3u<<6));  /* P0.18/P0.19 GPIO */
    IODIR0 |= (1<<PUMP_PIN);        /* preserve all other direction bits */
    IODIR0 &= ~((1<<SW1_PIN)|(1<<SW2_PIN));
    pump_OFF();                     /* safe state before operation */
}
void pump_ON(void)
{
	IOSET0=(1u<<PUMP_PIN);
	pump_state=1;
}
void pump_OFF(void)
{
	IOCLR0=(1u<<PUMP_PIN);
	pump_state=0;
}
u8 pump_status(void)
{
	return pump_state;
}
u8 read_SW1_mode(void)
{// Active-low SW1: pressed (LOW) -> 1 (MANUAL event)
    if((IOPIN0 & (1 << SW1_PIN)) == 0)
    {
        delay_ms(20); // Debounce press.
        if((IOPIN0 & (1 << SW1_PIN)) == 0)
        {
            // Confirmed press.
            while((IOPIN0 & (1 << SW1_PIN)) == 0);
            // Wait until switch is released.
            delay_ms(20); // Debounce release.
            while((IOPIN0 & (1 << SW1_PIN)) == 0);
            // Ensure stable release.
            return 1; // Report one valid press event.
        }
    }
    return 0; // No valid press event.
}
u8 read_SW2_pressed(void)
{
    // Active-low SW2: pressed (LOW) -> 1 (press event)
    if((IOPIN0 & (1 << SW2_PIN)) == 0)
    {
        delay_ms(20); // Debounce press.
        if((IOPIN0 & (1 << SW2_PIN)) == 0)
        {
            // Confirmed press.
            while((IOPIN0 & (1 << SW2_PIN)) == 0);
            // Wait until switch is released.
            delay_ms(20); // Debounce release.
            while((IOPIN0 & (1 << SW2_PIN)) == 0);
            // Ensure stable release.
            return 1; // Report one valid press event.
        }
    }
    return 0; // No valid press event.
}
