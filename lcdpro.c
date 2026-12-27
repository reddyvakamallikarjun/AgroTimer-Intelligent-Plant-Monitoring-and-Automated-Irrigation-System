
#include <LPC21xx.h>       // Header file for LPC21xx microcontroller registers.
#include "delay.h"         // Provides delay_ms() and delay_us() functions.
#include "types.h"         // Defines data types such as u8, u32, s32, f32 and s8.
#include "lcdpro.h"        // LCD function declarations.
#include "defines.h"       // Defines macros such as WRITEBYTE(), SETBIT().

/* LCD pin configuration */

// LCD data pins D0-D7 are connected to P0.8-P0.15.
#define LCD_START_BIT 8

// LCD RS (Register Select) pin is connected to P0.16.
#define LCD_RS_BIT    16

// LCD EN (Enable) pin is connected to P0.17.
#define LCD_EN_BIT    17


/* LCD command definitions */

// Clear all characters from the LCD display.
#define CLEAR_LCD             0x01

// Move cursor to the first position (row 1, column 1).
#define RETURN_CUR_HOME       0x02

// Move cursor position one step to the right after writing data.
#define SHIFT_CUR_RIGHT       0x06

// Move cursor position one step to the left after writing data.
#define SHIFT_CUR_LEFT        0x07

// Display OFF command.
#define DISPLAY_OFF           0x80

// Display ON and cursor OFF.
#define DISPLAY_ON_CUR_OFF    0x0C

// Display ON and cursor ON.
#define DISPLAY_ON_CUR_ON     0x0E

// Display ON, cursor ON and blinking cursor.
#define DISPLAY_ON_CUR_BLINK  0x0F

// Shift the entire display to the left.
#define SHIFT_DISPLAY_LEFT    0x10

// Shift the entire display to the right.
#define SHIFT_DISPLAY_RIGHT   0x14

// Configure LCD for 8-bit data mode and two display lines.
#define MODE_8BIT_2LINE       0x38

// Configure LCD for 4-bit data mode and two display lines.
#define MODE_4BIT_2LINE       0x28

// Set cursor to the beginning of the first LCD row.
#define LINE1_POS0            0x80

// Set cursor to the beginning of the second LCD row.
#define LINE2_POS0            0xC0


/* Initialize the LCD */

void init_LCD(void)
{
    // By default, P0.8-P0.17 are configured as GPIO in this setup.

    // Configure P0.8-P0.15 as output pins for LCD data D0-D7.
    WRITEBYTE(IODIR0, LCD_START_BIT, 0xff);

    // Configure P0.16 as an output pin for RS.
    SETBIT(IODIR0, LCD_RS_BIT);

    // Configure P0.17 as an output pin for Enable.
    SETBIT(IODIR0, LCD_EN_BIT);

    // Wait for the LCD power supply and controller to stabilize.
    delay_ms(15);

    // Send the initial 8-bit interface initialization command.
    cmd_LCD(0x30);

    // Wait for LCD initialization.
    delay_ms(5);

    // Send the initialization command again.
    cmd_LCD(0x30);

    // Wait for the LCD to process the command.
    delay_us(160);

    // Send the initialization command for the third time.
    cmd_LCD(0x30);

    // Wait before sending the function set command.
    delay_us(160);

    // Configure LCD for 8-bit mode and two lines.
    cmd_LCD(MODE_8BIT_2LINE);

    // Shift the display left (currently disabled).
    // cmd_LCD(SHIFT_DISPLAY_LEFT);

    // Clear the LCD screen.
    cmd_LCD(CLEAR_LCD);

    // Set cursor to move right after displaying each character.
    cmd_LCD(SHIFT_CUR_RIGHT);

    // Turn ON display, enable cursor and enable cursor blinking.
    cmd_LCD(DISPLAY_ON_CUR_BLINK);
}


/* Write command or data to LCD data pins */

void write_LCD(u8 data)
{
    // Send 8-bit data to LCD data pins P0.8-P0.15.
    WRITEBYTE(IOPIN0, LCD_START_BIT, data);

    // Make Enable pin P0.17 HIGH.
    // This starts the LCD data/command enable pulse.
    SETBIT(IOSET0, LCD_EN_BIT);

    // Keep Enable HIGH briefly.
    delay_us(1);

    // Make Enable pin P0.17 LOW.
    // The LCD latches the data/command on the Enable falling edge.
    SETBIT(IOCLR0, LCD_EN_BIT);

    // Wait for the LCD to complete processing.
    delay_ms(1);
}


/* Send an instruction or command to LCD */

void cmd_LCD(u8 cmd)
{
    // Make RS = 0.
    // RS = 0 selects the LCD instruction register.
    SETBIT(IOCLR0, LCD_RS_BIT);

    // Send the command byte to the LCD.
    write_LCD(cmd);
}


/* Display a string on LCD */

void str_LCD(u8 *ptr)
{
    // Continue until the null character '\0' is found.
    while(*ptr != '\0')
    {
        // Display the current character.
        // ptr++ moves the pointer to the next character.
        char_LCD(*ptr++);
    }
}


/* Display a single character on LCD */

void char_LCD(u8 value)
{
    // Make RS = 1.
    // RS = 1 selects the LCD data register.
    SETBIT(IOSET0, LCD_RS_BIT);

    // Send the character byte to the LCD.
    write_LCD(value);
}


/* Display an unsigned 32-bit integer on LCD */

void u32_LCD(u32 num)
{
    // i is used as an array index.
    s8 i = 0;

    // Temporary array to store individual digits.
    u8 str[20];

    // Special case: if number is zero, directly display '0'.
    if(num == 0)
        char_LCD('0');

    else
    {
        // Extract digits one by one from right to left.
        // num % 10 gives the last digit.
        // Adding 48 converts the digit into its ASCII character.
        // num /= 10 removes the last digit.
        for(; num; num /= 10)
        {
            str[i] = num % 10 + 48;
            i++;
        }

        // Digits are stored in reverse order.
        // Start from the last stored digit to display them correctly.
        for(--i; i >= 0; i--)
            char_LCD(str[i]);
    }
}


/* Display a signed 32-bit integer on LCD */

void s32_LCD(s32 num)
{
    // Check whether the number is negative.
    if(num < 0)
    {
        // Display the minus sign.
        char_LCD('-');

        // Convert the number into its positive value.
        num = -num;
    }

    // Display the integer part using the unsigned integer function.
    u32_LCD((u32)num);
}


/* Display a floating-point number on LCD */

void f32_LCD(f32 fval)
{
    // ipart stores the integer portion.
    // dec stores the two decimal digits.
    u32 ipart, dec;

    // Check whether the floating-point value is negative.
    if(fval < 0)
    {
        // Display the minus sign.
        char_LCD('-');

        // Convert the value into its positive form.
        fval = -fval;
    }

    // Extract the integer portion of the floating-point value.
    // Example: 25.67 gives ipart = 25.
    ipart = (u32)fval;

    // Extract two decimal digits.
    // Adding 0.5 provides rounding instead of simple truncation.
    // Example: 25.678 gives dec = 68.
    dec = (u32)(((fval - ipart) * 100) + 0.5);

    // If decimal rounding produces 100, increase integer part by 1.
    if(dec == 100)
    {
        ipart++;
        dec = 0;
    }

    // Display the integer portion.
    u32_LCD(ipart);

    // Display the decimal point.
    char_LCD('.');

    // Display the tens digit of the decimal portion.
    // Adding 48 converts the digit into its ASCII character.
    char_LCD((dec / 10) + 48);

    // Display the units digit of the decimal portion.
    char_LCD((dec % 10) + 48);
}


/* Set LCD cursor to a particular row and column */

void setcursor_LCD(u8 row, u8 col)
{
    // Select the starting address based on the requested row.
    // Row 0 uses 0x80.
    // Row 1 uses 0xC0.
    // Add col to move to the required column.
    u8 set = (row == 0) ? (LINE1_POS0 + col) : (LINE2_POS0 + col);

    // Send the calculated LCD address as a command.
    cmd_LCD(set);
}
