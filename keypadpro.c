
#include <LPC21xx.h>       // Header file for LPC21xx microcontroller registers.

#include "keypadpro.h"     // Keypad function declarations.
#include "defines.h"      // Common project definitions.
#include "types.h"        // User-defined data types such as u8 and u32.
#include "delay.h"        // Delay function declarations.
#include "lcdpro.h"       // LCD function declarations.

/* Define starting pin numbers */

// Keypad row pins start from P1.16.
// Rows use P1.16, P1.17, P1.18 and P1.19.
#define ROW 16

// Keypad column pins start from P1.20.
// Columns use P1.20, P1.21, P1.22 and P1.23.
#define COL 20


/* Keypad character mapping */

// This 4x4 array stores the character assigned to each keypad button.
// keymap[row][column] gives the pressed key character.
char keymap[][4] =
{
    {'1','2','3','A'},  // First row.
    {'4','5','6','B'},  // Second row.
    {'7','8','9','C'},  // Third row.
    {'*','0','#','D'}   // Fourth row.
};


/* Initialize keypad GPIO pins */

void init_keypad()
{
    // Configure P1.16 to P1.19 as OUTPUT pins (rows).
    IODIR1 |= (0x0f << ROW);

    // Configure P1.20 to P1.23 as INPUT pins (columns).
    IODIR1 &= ~(0x0f << COL);

    // Make all four row pins HIGH initially.
    // A row is selected by making it LOW during scanning.
    IOSET1 = 0x0f << ROW;
}


/* Read a key pressed on the keypad */

u8 keypad_Getkey(void)
{
    // r = row counter.
    // c = column counter.
    // col = stores the input values read from the column pins.
    u32 r, c, col;

    // Scan all four rows one by one.
    for(r = 0; r < 4; r++)
    {
        // Make all row pins HIGH before selecting a row.
        IOSET1 = (0x0f << ROW);

        // Make the currently selected row LOW.
        // For example, when r = 0, P1.16 becomes LOW.
        IOCLR1 = (1 << (ROW + r));

        // Small delay to allow the GPIO signals to settle.
        delay_ms(2);


        // Read the four column input pins.
        // Shift P1.20-P1.23 down to bit positions 0-3.
        col = (IOPIN1 >> 20) & 0xff;

        // Check each of the four columns.
        for(c = 0; c < 4; c++)
        {
            // Check whether the current column is LOW.
            // LOW indicates that a key is pressed in the selected row.
            if((col & (1 << c)) == 0)
            {
                // Wait for 20 milliseconds to eliminate switch bouncing.
                delay_ms(20);

                // Read the column again to confirm that the key is still pressed.
                if((((IOPIN1 >> 20) & 0x0f) & (1 << c)) == 0)
                {
                    // Wait until the pressed key is released.
                    // This prevents the same key from being returned repeatedly.
                    while((((IOPIN1 >> 20) & 0x0f) & (1 << c)) == 0);

                    // Return the character stored at the detected row and column.
                    return keymap[r][c];
                }
            }
        }
    }

    // Return 0 when no key is detected.
    return 0;
}
