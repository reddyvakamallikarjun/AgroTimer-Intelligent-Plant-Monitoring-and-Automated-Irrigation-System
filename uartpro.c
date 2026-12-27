
#include <LPC21xx.h>       // Header file for LPC2148 microcontroller registers
#include "uartpro.h"       // Header file containing UART function declarations
#include "lcdpro.h"        // LCD header file
#include "delay.h"         // Delay function header file

/*
#define FOSC 11059200             // External crystal frequency = 11.0592 MHz
#define CCLK (FOSC*5)             // CPU clock = FOSC multiplied by 5
#define PCLK (CCLK/4)             // Peripheral clock = CCLK divided by 4
#define UART_BAUD 9600            // Required UART baud rate
#define UART_DIVISOR (PCLK/(16 * UART_BAUD)) // Calculate baud rate divisor
*/

// PINSEL0 register bit definitions
#define TXD0_PIN_FUNC (1<<0)      // Select P0.0 as UART0 transmit pin (TXD0)
#define RXD0_PIN_FUNC (1<<2)      // Select P0.1 as UART0 receive pin (RXD0)

// U0LCR (Line Control Register) bit definitions
#define WORD_LEN_BIT 3            // Bits 1:0 select character length; 3 means 8-bit data
#define DLAB_BIT     7            // Bit 7 enables access to baud rate divisor registers

// U0LSR (Line Status Register) bit definitions
#define DR_BIT       0            // Bit 0 indicates received data is available
#define TEMT_BIT     6            // Bit 6 indicates transmitter holding and shift registers are empty

// Function to initialize UART0
void uart0_init(void)
{
    // Configure P0.0 and P0.1 as UART0 TXD0 and RXD0 pins
    // First clear the function-selection bits for both pins
    PINSEL0 &= ~((3<<(0*2)) | (3<<(1*2)));

    // Select UART0 alternate functions for P0.0 and P0.1
    PINSEL0 |= TXD0_PIN_FUNC | RXD0_PIN_FUNC;

    // Configure U0LCR:
    // DLAB = 1, so baud rate divisor registers can be accessed
    // WORD_LEN_BIT = 3, so data length is 8 bits
    // Parity disabled and one stop bit are selected by default
    U0LCR = (1<<DLAB_BIT) | WORD_LEN_BIT;

    // Configure baud rate divisor
    U0DLL = 98;                   // Store lower 8 bits of divisor
    U0DLM = 0;                    // Store upper 8 bits of divisor

    // Clear DLAB to lock baud rate configuration
    // U0DLL and U0DLM are no longer selected
    // U0THR and U0RBR become accessible
    U0LCR &= ~(1<<DLAB_BIT);
}

// Function to transmit one character through UART0
void uart0_putc(char c)
{
    // Wait until the UART transmitter holding register is empty
    // U0LSR bit 5 (THRE) becomes 1 when U0THR can accept new data
    while((U0LSR & (1<<5)) == 0);

    // Write the character into the UART0 transmit holding register
    // UART hardware transmits the character serially through TXD0
    U0THR = c;
}

// Function to transmit a complete string through UART0
void uart0_puts(const char *s)
{
    // Continue until the null character '\0' is reached
    while(*s)

        // Transmit the current character and move to the next character
        uart0_putc(*s++);
}

// Function to transmit an unsigned integer through UART0
void uart0_interger(unsigned int n)
{
    char b[10];                   // Array to temporarily store individual digits
    int i = 0;                    // Index for the digit array

    // Check whether the number is zero
    if(n == 0)
    {
        uart0_putc('0');          // Transmit character '0'
        return;                   // Exit the function
    }

    // Extract digits from the number one by one
    while(n && i < 10)
    {
        b[i++] = (n % 10) + '0';  // Get last digit and convert it to ASCII
        n /= 10;                  // Remove the last digit from the number
    }

    // Transmit digits in reverse array order
    // This displays the original number in the correct order
    while(i)
        uart0_putc(b[--i]);
}
