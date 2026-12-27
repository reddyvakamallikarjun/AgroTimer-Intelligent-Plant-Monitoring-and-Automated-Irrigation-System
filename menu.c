
#include <LPC21xx.h>             // Include LPC21xx microcontroller register definitions.
#include "types.h"                // Include user-defined data types such as u8, u16 and u32.
#include "menu.h"                 // Include configuration menu function declarations.
#include "keypad.h"               // Include keypad interfacing functions.
#include "lcds.h"                 // Include LCD interfacing functions.
#include "delay.h"                // Include delay functions.
#include "rtcs.h"                 // Include RTC date and time functions.
#include "irregation.h"            // Include irrigation settings and control declarations.
#include "uarts.h"                 // Include UART serial communication functions.

/* Emergency flag set by EINT2 interrupt */
extern volatile unsigned char emergency_latched; // Access the emergency flag declared in another source file.

/* Function declarations */
static int read_number(const char *label,             // Function to read a fixed number of keypad digits.
                       unsigned int *value,           // Pointer to store the entered number.
                       unsigned int required_digits); // Number of digits required from the keypad.

static int is_leap_year(unsigned int year);            // Function to check whether a year is a leap year.

static int valid_date(unsigned int day,                // Function to validate the entered day.
                      unsigned int month,              // Function to validate the entered month.
                      unsigned int year);              // Function to validate the entered year.

static void show_error(const char *message);           // Function to display error or status messages.

static u8 get_menu_key(void);                           // Function to read a valid keypad key.

static void RTC_Menu(void);                             // Function to configure RTC date and time.
static void Soil_Menu(void);                            // Function to configure soil moisture limits.
static void Schedule_Menu(void);                        // Function to configure morning and evening schedules.
static void Runtime_Menu(void);                         // Function to configure maximum pump running time.


/* =====================================================
   READ FIXED NUMBER OF DIGITS FROM KEYPAD

   # = Confirm
   * = Cancel
   D = Cancel
   ===================================================== */

static int read_number(const char *label,              // Receive the message to display on the LCD.
                       unsigned int *value,            // Receive the address where the entered number is stored.
                       unsigned int required_digits)   // Receive the number of digits to be entered.
{
    unsigned int number = 0;                            // Initialize the entered number to zero.
    unsigned int digit_count = 0;                       // Initialize the entered digit counter to zero.
    u8 key;                                             // Declare a variable to store the keypad key.

    cmd_LCD(0x01);                                      // Clear the LCD display.
    str_LCD((u8 *)label);                               // Display the input message on the first LCD row.
    setcursor_LCD(1, 0);                                // Move the LCD cursor to the second row, first column.

    while (1)                                           // Repeat until the number is confirmed or cancelled.
    {
        if (emergency_latched)                          // Check whether an emergency has occurred.
            return 0;                                   // Stop number entry and return failure.

        key = keypad_Getkey();                          // Read the currently pressed keypad key.

        if (key == 0)                                   // Check whether no key has been pressed.
            continue;                                   // Skip the remaining statements and check again.

        if ((key >= '0') && (key <= '9') &&             // Check whether the pressed key is a digit from 0 to 9.
            (digit_count < required_digits))             // Check whether the required number of digits is not yet entered.
        {
            number = (number * 10) + (key - '0');       // Add the new digit to the previously entered number.

            char_LCD(key);                              // Display the entered digit on the LCD.
            digit_count++;                              // Increase the entered digit counter by one.
        }
        else if ((key == '*') || (key == 'D'))          // Check whether the user pressed * or D to cancel.
        {
            return 0;                                   // Cancel number entry and return failure.
        }
        else if ((key == '#') &&                        // Check whether the user pressed # to confirm.
                 (digit_count == required_digits))       // Confirm only if all required digits have been entered.
        {
            *value = number;                            // Store the entered number at the supplied memory address.
            return 1;                                   // Return success because the number was entered correctly.
        }
    }
}


/* =====================================================
   GET MENU KEY
   ===================================================== */

static u8 get_menu_key(void)                            // Function to get a key for menu selection.
{
    u8 key = 0;                                         // Initialize the key variable to zero.

    while ((!key) && (!emergency_latched))               // Wait while no key is pressed and no emergency occurs.
    {
        key = keypad_Getkey();                          // Continuously scan the keypad for a pressed key.
    }

    return key;                                         // Return the pressed key to the calling function.
}


/* =====================================================
   CHECK LEAP YEAR
   ===================================================== */

static int is_leap_year(unsigned int year)              // Receive the year that must be checked.
{
    if ((year % 400) == 0)                              // Check whether the year is exactly divisible by 400.
        return 1;                                       // Return 1 because it is a leap year.

    if (((year % 4) == 0) && ((year % 100) != 0))        // Check divisibility by 4 but not by 100.
        return 1;                                       // Return 1 because it is a leap year.

    return 0;                                           // Return 0 because it is not a leap year.
}


/* =====================================================
   VALIDATE DATE
   ===================================================== */

static int valid_date(unsigned int day,                 // Receive the entered day.
                      unsigned int month,               // Receive the entered month.
                      unsigned int year)                // Receive the entered year.
{
    static const u8 month_days[12] =                    // Create an array containing the normal number of days in each month.
    {
        31, 28, 31, 30, 31, 30,                         // Days in January, February, March, April, May and June.
        31, 31, 30, 31, 30, 31                          // Days in July, August, September, October, November and December.
    };

    unsigned int maximum_days;                          // Store the maximum allowed days for the entered month.

    if ((month < 1) || (month > 12))                     // Check whether the month is outside the range 1 to 12.
        return 0;                                       // Reject the date if the month is invalid.

    if (year > 4095)                                    // Check whether the year exceeds the supported RTC range.
        return 0;                                       // Reject the date if the year is greater than 4095.

    maximum_days = month_days[month - 1];                // Get the maximum number of days for the selected month.

    if ((month == 2) && is_leap_year(year))              // Check whether the month is February in a leap year.
        maximum_days = 29;                              // Allow 29 days in February during a leap year.

    if ((day < 1) || (day > maximum_days))              // Check whether the entered day is outside the valid range.
        return 0;                                       // Reject the date if the day is invalid.

    return 1;                                           // Return 1 when the entered date is valid.
}


/* =====================================================
   DISPLAY ERROR / STATUS MESSAGE
   ===================================================== */

static void show_error(const char *message)             // Receive the message that must be displayed.
{
    if (emergency_latched)                              // Check whether emergency mode is active.
        return;                                         // Do not overwrite the emergency LCD message.

    cmd_LCD(0x01);                                      // Clear the LCD display.
    str_LCD((u8 *)message);                             // Display the supplied error or status message.

    delay_s(1);                                         // Keep the message visible for one second.
}


/* =====================================================
   RTC MENU
   ===================================================== */

static void RTC_Menu(void)                              // Function to configure RTC date and time.
{
    unsigned int value;                                 // Store the number entered through the keypad.
    unsigned int day, month, year;                      // Store the extracted date values.
    unsigned int hour, minute, second;                  // Store the extracted time values.

    u8 choice;                                          // Store the user's RTC menu selection.

    while (!emergency_latched)                          // Continue RTC menu until the user exits or emergency occurs.
    {
        cmd_LCD(0x01);                                  // Clear the LCD display.
        str_LCD((u8 *)"1.DATE  2.TIME");                // Display the date and time options.

        setcursor_LCD(1, 0);                            // Move cursor to the second LCD row.
        str_LCD((u8 *)"D.BACK");                        // Display D as the back option.

        choice = get_menu_key();                        // Read the user's menu selection.

        if (emergency_latched)                          // Check whether an emergency occurred while waiting for input.
            break;                                      // Exit the RTC menu if an emergency occurred.

        if (choice == 'D')                              // Check whether the user selected the back option.
            break;                                      // Exit the RTC menu and return to the main configuration menu.

        /* DATE CONFIGURATION */
        else if (choice == '1')                         // Check whether the user selected date configuration.
        {
            while (!emergency_latched)                  // Repeat date entry until successful, cancelled or interrupted.
            {
                if (!read_number("DATE DDMMYY", &value, 6)) // Read six digits representing DDMMYY.
                    break;                              // Exit date configuration if entry is cancelled or interrupted.

                day = value / 10000;                    // Extract the first two digits as the day.
                month = (value / 100) % 100;            // Extract the middle two digits as the month.
                year = (value % 100) + 2000;            // Extract the last two digits and convert them to the 2000s.

                if (!valid_date(day, month, year))      // Check whether the entered date is valid.
                {
                    show_error("INVALID DATE");         // Display an invalid date message.
                    continue;                           // Ask the user to enter the date again.
                }

                if (emergency_latched)                  // Check whether an emergency occurred before updating the RTC.
                    break;                              // Do not update the RTC during an emergency.

                rtc_set_date(day, month, year);         // Update the RTC with the validated date.

                uart0_puts("RTC DATE UPDATED\r\n");     // Send date update confirmation through UART.
                show_error("DATE UPDATED");             // Display date update confirmation on the LCD.

                break;                                  // Exit the date configuration loop after successful update.
            }
        }

        /* TIME CONFIGURATION */
        else if (choice == '2')                         // Check whether the user selected time configuration.
        {
            while (!emergency_latched)                  // Repeat time entry until successful, cancelled or interrupted.
            {
                if (!read_number("TIME HHMMSS", &value, 6)) // Read six digits representing HHMMSS.
                    break;                              // Exit time configuration if entry is cancelled or interrupted.

                hour = value / 10000;                   // Extract the first two digits as the hour.
                minute = (value / 100) % 100;           // Extract the middle two digits as the minute.
                second = value % 100;                   // Extract the last two digits as the second.

                if ((hour > 23) ||                      // Check whether the hour is greater than 23.
                    (minute > 59) ||                    // Check whether the minute is greater than 59.
                    (second > 59))                      // Check whether the second is greater than 59.
                {
                    show_error("INVALID TIME");         // Display an invalid time message.
                    continue;                           // Ask the user to enter the time again.
                }

                if (emergency_latched)                  // Check whether an emergency occurred before updating the RTC.
                    break;                              // Do not update the RTC during an emergency.

                rtc_set_time(hour, minute, second);     // Update the RTC with the validated time.

                uart0_puts("RTC TIME UPDATED\r\n");     // Send time update confirmation through UART.
                show_error("TIME UPDATED");             // Display time update confirmation on the LCD.

                break;                                  // Exit the time configuration loop after successful update.
            }
        }
        else                                            // Execute when the user selects an unsupported menu option.
        {
            show_error("INVALID OPTION");               // Display an invalid option message.
        }
    }
}


/* =====================================================
   SOIL MOISTURE MENU
   ===================================================== */

static void Soil_Menu(void)                             // Function to configure soil moisture limits.
{
    unsigned int value;                                 // Temporarily store the keypad-entered number.
    unsigned int dry_value;                             // Store the entered dry soil moisture limit.
    unsigned int target_value;                          // Store the entered target soil moisture limit.

    u8 choice;                                          // Store the soil menu selection.

    while (!emergency_latched)                          // Continue until the user exits or emergency occurs.
    {
        cmd_LCD(0x01);                                  // Clear the LCD display.
        str_LCD((u8 *)"1.SET LIMITS");                  // Display the soil limit setting option.

        setcursor_LCD(1, 0);                            // Move cursor to the second LCD row.
        str_LCD((u8 *)"D.BACK");                        // Display the back option.

        choice = get_menu_key();                        // Read the user's menu selection.

        if (emergency_latched)                          // Check whether an emergency occurred.
            break;                                      // Exit the soil menu if an emergency occurred.

        if (choice == 'D')                              // Check whether the user pressed D.
            break;                                      // Return to the main configuration menu.

        /* SET SOIL LIMITS */
        else if (choice == '1')                         // Check whether the user selected soil limit configuration.
        {
            while (!emergency_latched)                  // Repeat limit configuration until successful or cancelled.
            {
                if (!read_number("DRY LIMIT 00-99",    // Display the dry limit input message.
                                 &value, 2))            // Read two digits and store them in value.
                    break;                              // Exit if the dry limit entry is cancelled.

                dry_value = value;                      // Copy the entered value into dry_value.

                if (!read_number("TARGET 000-100",     // Display the target moisture input message.
                                 &value, 3))            // Read three digits and store them in value.
                    break;                              // Exit if the target entry is cancelled.

                target_value = value;                  // Copy the entered value into target_value.

                if ((dry_value >= target_value) ||     // Check whether the dry limit is greater than or equal to the target.
                    (target_value > 100))               // Check whether the target exceeds 100 percent.
                {
                    show_error("INVALID LIMITS");      // Display an invalid soil limits message.
                    continue;                           // Ask the user to enter both limits again.
                }

                if (emergency_latched)                  // Check whether an emergency occurred before saving the settings.
                    break;                              // Do not update settings during an emergency.

                dry_limit = (u8)dry_value;               // Save the validated dry limit in the irrigation settings.
                target_moisture = (u8)target_value;      // Save the validated target moisture percentage.

                uart0_puts("MOISTURE LIMITS UPDATED\r\n"); // Send soil limit update confirmation through UART.
                show_error("SOIL LIMITS SET");          // Display soil limit update confirmation on the LCD.

                break;                                  // Exit the soil configuration loop after successful update.
            }
        }
        else                                            // Execute when the user selects an invalid soil menu option.
        {
            show_error("INVALID OPTION");               // Display an invalid option message.
        }
    }
}


/* =====================================================
   SCHEDULE MENU
   ===================================================== */

static void Schedule_Menu(void)                         // Function to configure irrigation schedules.
{
    unsigned int value;                                 // Temporarily store the entered schedule time.

    unsigned int morning_h;                             // Store the morning schedule hour.
    unsigned int morning_m;                             // Store the morning schedule minute.

    unsigned int evening_h;                             // Store the evening schedule hour.
    unsigned int evening_m;                             // Store the evening schedule minute.

    u8 choice;                                          // Store the schedule menu selection.

    while (!emergency_latched)                          // Continue until the user exits or emergency occurs.
    {
        cmd_LCD(0x01);                                  // Clear the LCD display.
        str_LCD((u8 *)"1.MORNING");                     // Display the morning schedule option.

        setcursor_LCD(1, 0);                            // Move cursor to the second LCD row.
        str_LCD((u8 *)"2.EVENING D.BACK");              // Display evening schedule and back options.

        choice = get_menu_key();                        // Read the user's schedule menu selection.

        if (emergency_latched)                          // Check whether an emergency occurred.
            break;                                      // Exit the schedule menu if an emergency occurred.

        if (choice == 'D')                              // Check whether the user selected the back option.
            break;                                      // Return to the main configuration menu.

        /* MORNING SCHEDULE */
        else if (choice == '1')                         // Check whether the user selected morning schedule configuration.
        {
            while (!emergency_latched)                  // Repeat morning time entry until successful or cancelled.
            {
                if (!read_number("MORN HHMM",           // Display the morning time input message.
                                 &value, 4))            // Read four digits representing HHMM.
                    break;                              // Exit if the morning time entry is cancelled.

                morning_h = value / 100;                // Extract the first two digits as the morning hour.
                morning_m = value % 100;                // Extract the last two digits as the morning minute.

                if ((morning_h > 23) ||                 // Check whether the morning hour is greater than 23.
                    (morning_m > 59))                   // Check whether the morning minute is greater than 59.
                {
                    show_error("INVALID MORNING");      // Display an invalid morning schedule message.
                    continue;                           // Ask the user to enter the morning time again.
                }

                if (emergency_latched)                  // Check whether an emergency occurred before saving the schedule.
                    break;                              // Do not update the schedule during an emergency.

                morning_hour = (u8)morning_h;           // Save the validated morning hour.
                morning_minute = (u8)morning_m;         // Save the validated morning minute.

                uart0_puts("MORNING TIME UPDATED\r\n"); // Send morning schedule confirmation through UART.
                show_error("MORNING SET");              // Display morning schedule confirmation on the LCD.

                break;                                  // Exit the morning schedule loop after successful update.
            }
        }

        /* EVENING SCHEDULE */
        else if (choice == '2')                         // Check whether the user selected evening schedule configuration.
        {
            while (!emergency_latched)                  // Repeat evening time entry until successful or cancelled.
            {
                if (!read_number("EVE HHMM",            // Display the evening time input message.
                                 &value, 4))            // Read four digits representing HHMM.
                    break;                              // Exit if the evening time entry is cancelled.

                evening_h = value / 100;                // Extract the first two digits as the evening hour.
                evening_m = value % 100;                // Extract the last two digits as the evening minute.

                if ((evening_h > 23) ||                 // Check whether the evening hour is greater than 23.
                    (evening_m > 59))                   // Check whether the evening minute is greater than 59.
                {
                    show_error("INVALID EVENING");      // Display an invalid evening schedule message.
                    continue;                           // Ask the user to enter the evening time again.
                }

                if (emergency_latched)                  // Check whether an emergency occurred before saving the schedule.
                    break;                              // Do not update the schedule during an emergency.

                evening_hour = (u8)evening_h;           // Save the validated evening hour.
                evening_minute = (u8)evening_m;         // Save the validated evening minute.

                uart0_puts("EVENING TIME UPDATED\r\n"); // Send evening schedule confirmation through UART.
                show_error("EVENING SET");              // Display evening schedule confirmation on the LCD.

                break;                                  // Exit the evening schedule loop after successful update.
            }
        }
        else                                            // Execute when the user selects an invalid schedule option.
        {
            show_error("INVALID OPTION");               // Display an invalid option message.
        }
    }
}


/* =====================================================
   MAXIMUM PUMP RUNTIME MENU
   ===================================================== */

static void Runtime_Menu(void)                          // Function to configure the maximum pump running time.
{
    unsigned int value;                                 // Store the maximum runtime entered through the keypad.

    u8 choice;                                          // Store the runtime menu selection.

    while (!emergency_latched)                          // Continue until the user exits or emergency occurs.
    {
        cmd_LCD(0x01);                                  // Clear the LCD display.
        str_LCD((u8 *)"1.MAX RUNTIME");                 // Display the maximum runtime option.

        setcursor_LCD(1, 0);                            // Move cursor to the second LCD row.
        str_LCD((u8 *)"D.BACK");                        // Display the back option.

        choice = get_menu_key();                        // Read the user's runtime menu selection.

        if (emergency_latched)                          // Check whether an emergency occurred.
            break;                                      // Exit the runtime menu if an emergency occurred.

        if (choice == 'D')                              // Check whether the user selected the back option.
            break;                                      // Return to the main configuration menu.

        /* SET MAXIMUM PUMP RUNTIME */
        else if (choice == '1')                         // Check whether the user selected maximum runtime configuration.
        {
            while (!emergency_latched)                  // Repeat runtime entry until successful or cancelled.
            {
                if (!read_number("MAX SECONDS",         // Display the maximum runtime input message.
                                 &value, 3))            // Read three digits representing the runtime in seconds.
                    break;                              // Exit if runtime entry is cancelled.

                if ((value < 1) || (value > 300))       // Check whether the runtime is outside the allowed range.
                {
                    show_error("RANGE 1-300 SEC");      // Display the valid runtime range.
                    continue;                           // Ask the user to enter the runtime again.
                }

                if (emergency_latched)                  // Check whether an emergency occurred before saving the runtime.
                    break;                              // Do not update the runtime during an emergency.

                max_pump_seconds = (u16)value;          // Save the validated maximum runtime in seconds.

                uart0_puts("MAX RUNTIME UPDATED\r\n");  // Send runtime update confirmation through UART.
                show_error("TIME LIMIT SET");           // Display runtime update confirmation on the LCD.

                break;                                  // Exit the runtime configuration loop after successful update.
            }
        }
        else                                            // Execute when the user selects an invalid runtime option.
        {
            show_error("INVALID OPTION");               // Display an invalid option message.
        }
    }
}


/* =====================================================
   MAIN CONFIGURATION MENU
   ===================================================== */

void config_menu(void)                                  // Main function that opens all configuration options.
{
    u8 choice;                                          // Store the user's main configuration menu selection.

    /* Save previous irrigation settings */

    u8 old_dry_limit = dry_limit;                       // Save the existing dry moisture limit.
    u8 old_target_moisture = target_moisture;           // Save the existing target moisture value.

    u8 old_morning_hour = morning_hour;                 // Save the existing morning schedule hour.
    u8 old_morning_minute = morning_minute;             // Save the existing morning schedule minute.

    u8 old_evening_hour = evening_hour;                 // Save the existing evening schedule hour.
    u8 old_evening_minute = evening_minute;             // Save the existing evening schedule minute.

    u16 old_max_pump_seconds = max_pump_seconds;        // Save the existing maximum pump running time.

    while (!emergency_latched)                          // Keep displaying the menu until exit or emergency.
    {
        cmd_LCD(0x01);                                  // Clear the LCD display.
        str_LCD((u8 *)"1.RTC  2.SOIL");                 // Display RTC and soil configuration options.

        setcursor_LCD(1, 0);                            // Move cursor to the second LCD row.
        str_LCD((u8 *)"3.SCHED 4.TIME D");              // Display schedule, runtime and back options.

        choice = get_menu_key();                        // Read the user's main menu selection.

        if (emergency_latched)                          // Check whether an emergency occurred while waiting for input.
            break;                                      // Exit the configuration menu if an emergency occurred.

        /* EXIT CONFIGURATION MENU */
        if (choice == 'D')                              // Check whether the user pressed D to exit.
            break;                                      // Exit the main configuration menu.

        /* RTC MENU */
        else if (choice == '1')                         // Check whether the user selected RTC configuration.
        {
            RTC_Menu();                                 // Open the RTC date and time configuration menu.
        }

        /* SOIL MENU */
        else if (choice == '2')                         // Check whether the user selected soil configuration.
        {
            Soil_Menu();                                // Open the soil moisture configuration menu.
        }

        /* SCHEDULE MENU */
        else if (choice == '3')                         // Check whether the user selected schedule configuration.
        {
            Schedule_Menu();                            // Open the morning and evening schedule menu.
        }

        /* MAXIMUM RUNTIME MENU */
        else if (choice == '4')                         // Check whether the user selected maximum runtime configuration.
        {
            Runtime_Menu();                             // Open the maximum pump runtime menu.
        }

        else                                            // Execute when an unsupported main menu option is selected.
        {
            show_error("INVALID OPTION");               // Display an invalid option message.
        }
    }

    /* EMERGENCY HANDLING */
    if (emergency_latched)                              // Check whether the configuration menu was interrupted by emergency.
    {
        dry_limit = old_dry_limit;                      // Restore the previous dry moisture limit.
        target_moisture = old_target_moisture;          // Restore the previous target moisture value.

        morning_hour = old_morning_hour;                // Restore the previous morning schedule hour.
        morning_minute = old_morning_minute;            // Restore the previous morning schedule minute.

        evening_hour = old_evening_hour;                // Restore the previous evening schedule hour.
        evening_minute = old_evening_minute;            // Restore the previous evening schedule minute.

        max_pump_seconds = old_max_pump_seconds;        // Restore the previous maximum pump running time.

        uart0_puts("CONFIG ABORTED: EMERGENCY\r\n");    // Send configuration cancellation information through UART.

        return;                                         // Exit the configuration function without accepting new irrigation settings.
    }

    /* NORMAL MENU EXIT */
    cmd_LCD(0x01);                                      // Clear the LCD display.
    str_LCD((u8 *)"CONFIG EXIT");                       // Display configuration exit confirmation.

    delay_s(1);                                         // Keep the confirmation message visible for one second.
}
