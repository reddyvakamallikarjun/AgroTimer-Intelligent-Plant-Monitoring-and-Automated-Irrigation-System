#ifndef LCD_H
#define LCD_H

#include "types.h"       // Includes user-defined data types

// Initializes the 16x2 LCD display
void init_LCD(void);

// Sends 8-bit data or command to the LCD
void write_LCD(u8);

// Sends a command instruction to the LCD
void cmd_LCD(u8);

// Displays a single character on the LCD
void char_LCD(u8);

// Displays a string on the LCD
// ptr: Pointer to the string to be displayed
void str_LCD(u8 *ptr);

// Displays an unsigned 32-bit integer on the LCD
void u32_LCD(u32);

// Displays a floating-point number on the LCD
void f32_LCD(f32);

// Sets the cursor position on the LCD
// row: LCD row number
// col: LCD column number
void setcursor_LCD(u8 row, u8 col);

#endif