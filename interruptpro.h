#ifndef INTERRUPT_H
#define INTERRUPT_H

// Initializes external interrupts EINT1 and EINT2
void interrupt_init(void);

// Global flag used to request entry into the configuration menu
// volatile: Value may change unexpectedly inside an interrupt service routine
extern volatile unsigned char config_request;

// Global flag used to indicate that an emergency stop is active
// 1 = Emergency stop active, 0 = Emergency stop inactive
extern volatile unsigned char emergency_latched;

// Interrupt Service Routine (ISR) for External Interrupt 1
// Handles configuration menu request
void eint1_irq_isr(void)__irq;

// Fast Interrupt Service Routine (FIQ) for External Interrupt 2
// Handles emergency stop and pump shutdown
void eint2_fiq_isr(void)__irq;

#endif