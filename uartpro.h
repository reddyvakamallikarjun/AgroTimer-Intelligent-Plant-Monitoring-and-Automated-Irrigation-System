#ifndef UART_H
#define UART_H

// Initializes UART0 communication
// Configures baud rate, data bits, stop bits and enables UART0
void uart0_init(void);

// Transmits a single character through UART0
// c: Character to be transmitted
void uart0_putc(char c);

// Transmits a string through UART0
// c: Pointer to the string to be transmitted
void uart0_puts(const char *c);

// Transmits an unsigned integer through UART0
// n: Integer value to be transmitted
void uart0_interger(unsigned int n);

#endif