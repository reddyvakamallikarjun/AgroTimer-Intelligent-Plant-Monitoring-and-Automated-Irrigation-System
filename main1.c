
#include <LPC21xx.h>          // Include LPC21xx microcontroller register definitions.

#include "types.h"             // Include user-defined data types such as u8, u16 and u32.
#include "delay.h"             // Include delay functions.
#include "lcdpro.h"            // Include LCD interfacing functions.
#include "gpiopro.h"            // Include GPIO configuration and switch functions.
#include "keypadpro.h"          // Include keypad interfacing functions.
#include "adcpro.h"             // Include ADC functions for sensor readings.
#include "rtcpro.h"             // Include RTC functions for date and time.
#include "timerpro.h"           // Include timer functions such as millis().
#include "interruptpro.h"       // Include external interrupt initialization.
#include "uartpro.h"            // Include UART communication functions.
#include "irregation.h"         // Include irrigation control functions.
#include "menu.h"               // Include configuration menu functions.


/* -------------------------------------------------
   FUNCTION: make_date_key()
   PURPOSE : Convert RTC date into a single number.
   EXAMPLE : 03/12/2026 becomes 20261203.
   ------------------------------------------------- */

static u32 make_date_key(void)
{
    return (u32)rtc_year() * 10000 +    // Get year and shift it to the first four digits.
           (u32)rtc_month() * 100 +     // Get month and shift it to the next two digits.
           (u32)rtc_date();             // Add the day to the last two digits.
}


/* -------------------------------------------------
   FUNCTION: uart_log()
   PURPOSE : Send sensor readings and system status
             to the PC through UART0.
   ------------------------------------------------- */

static void uart_log(int soil, float temperature, u8 manual_mode)
{
    uart0_putc('0' + (rtc_hour() / 10));    // Send tens digit of RTC hour.
    uart0_putc('0' + (rtc_hour() % 10));    // Send units digit of RTC hour.
    uart0_putc(':');                       // Send colon separator.

    uart0_putc('0' + (rtc_minute() / 10));  // Send tens digit of RTC minute.
    uart0_putc('0' + (rtc_minute() % 10));  // Send units digit of RTC minute.
    uart0_putc(':');                       // Send colon separator.

    uart0_putc('0' + (rtc_second() / 10)); // Send tens digit of RTC second.
    uart0_putc('0' + (rtc_second() % 10)); // Send units digit of RTC second.

    uart0_puts(" SOIL=");                  // Display soil moisture label.
    uart0_interger((unsigned int)soil);    // Send soil moisture percentage as integer.

    uart0_puts("% TEMP=");                 // Display temperature label.
    uart0_interger((unsigned int)temperature); // Send temperature as integer.

    uart0_puts("C MODE=");                 // Display temperature unit and operating mode label.

    if (manual_mode)                       // Check whether manual mode is selected.
        uart0_puts("MANUAL");              // Send MANUAL if manual mode is active.
    else
        uart0_puts("AUTO");                // Otherwise, send AUTO.

    uart0_puts(" PUMP=");                  // Display pump status label.

    if (pump_status())                     // Check whether the pump is running.
        uart0_puts("ON\r\n");              // Send ON and move to the next UART line.
    else
        uart0_puts("OFF\r\n");             // Send OFF and move to the next UART line.
}


/* =================================================
   MAIN FUNCTION
   Program execution starts from here.
   ================================================= */

int main(void)
{
    float soil = 0.0f;                     // Store soil moisture percentage.
    float temperature = 0.0f;              // Store temperature in Celsius.

    u8 manual_mode = 0;                    // 0 = AUTO mode, 1 = MANUAL mode.
    u8 manual_request = 0;                 // Store manual watering request status.

    /* LCD time/date display control */

    u8 show_date = 0;                      // 0 = Display time, 1 = Display date.

    u32 last_sample_time = 0;              // Store the previous sensor sampling time.
    u32 last_info_change = 0;              // Store the previous LCD information change time.

    u32 current_time;                      // Store the current timer value.
    u32 rtc_hhmm;                          // Store RTC time in HHMM format.

    u32 date_value;                        // Store current RTC date.
    u32 month_value;                       // Store current RTC month.
    u32 year_value;                        // Store current RTC year.


    /* ---------------------------------
       1. PUMP OFF AT STARTUP
       --------------------------------- */

    pump_OFF();                            // Ensure pump is OFF before initializing other modules.


    /* ---------------------------------
       2. INITIALIZE LCD
       --------------------------------- */

    init_LCD();                            // Initialize the 16x2 LCD.

    cmd_LCD(0x80);                         // Move LCD cursor to first row, first column.
    str_LCD((u8 *)"AGROTIMER");            // Display project name.

    delay_s(1);                            // Wait for one second.

    cmd_LCD(0xC0);                         // Move LCD cursor to second row, first column.
    str_LCD((u8 *)"INITIALIZING");         // Display initialization message.

    delay_s(1);                            // Wait for one second.


    /* ---------------------------------
       3. INITIALIZE HARDWARE MODULES
       --------------------------------- */

    init_GPIO();                           // Initialize GPIO pins for switches and pump.
    init_keypad();                         // Initialize keypad rows and columns.
    adc_init();                            // Initialize ADC for analog sensor readings.
    rtc_init();                            // Initialize Real-Time Clock.
    timer0_init();                         // Initialize Timer0 for time measurement.
    uart0_init();                          // Initialize UART0 for serial communication.


    /* ---------------------------------
       4. INITIALIZE IRRIGATION LOGIC
       --------------------------------- */

    irrigation_init();                     // Initialize irrigation control variables and status.


    /* ---------------------------------
       5. INITIALIZE EINT1 AND EINT2
       --------------------------------- */

    interrupt_init();                      // Initialize external interrupts for SW3 and SW4.

    uart0_puts("AGROTIMER READY\r\n");      // Send system ready message through UART.

    cmd_LCD(0x01);                         // Clear LCD display.
    str_LCD((u8 *)" AGROTIMER READY");     // Display system ready message.

    delay_s(1);                            // Wait for one second.


    /* Initialize timer references */

    last_sample_time = millis();           // Record current timer value for sensor sampling.
    last_info_change = millis();           // Record current timer value for LCD time/date switching.


    /* ---------------------------------
       MAIN PROGRAM LOOP
       --------------------------------- */

    while (1)                              // Execute continuously until the system is powered OFF.
    {
        current_time = millis();           // Read current elapsed milliseconds from Timer0.


        /* ---------------------------------
           1. EMERGENCY HANDLING
           --------------------------------- */

        if (emergency_latched)             // Check whether emergency interrupt has been activated.
        {
            pump_OFF();                    // Immediately switch OFF the irrigation pump.
            irrigation_force_off();        // Force irrigation controller into OFF state.

            cmd_LCD(0x01);                 // Clear LCD display.

            str_LCD((u8 *)"EMERGENCY STOP!"); // Display emergency stop message.

            setcursor_LCD(1, 0);           // Move cursor to second row, first column.
            str_LCD((u8 *)"PUMP:OFF LATCHED"); // Display pump OFF and emergency latch status.

            uart0_putc('0' + (rtc_hour() / 10));    // Send tens digit of current hour.
            uart0_putc('0' + (rtc_hour() % 10));    // Send units digit of current hour.
            uart0_putc(':');                       // Send time separator.

            uart0_putc('0' + (rtc_minute() / 10));  // Send tens digit of current minute.
            uart0_putc('0' + (rtc_minute() % 10));  // Send units digit of current minute.
            uart0_putc(':');                       // Send time separator.

            uart0_putc('0' + (rtc_second() / 10));  // Send tens digit of current second.
            uart0_putc('0' + (rtc_second() % 10));  // Send units digit of current second.

            uart0_puts(
                " EINT2 EMERGENCY STOP | PUMP=OFF | LATCHED\r\n"
            );                                    // Send emergency information through UART.

            /* Wait until SW4 P0.7 is released */

            while (!((IOPIN0 >> 7) & 1U));         // Wait until emergency switch becomes HIGH (released).

            /* Press D followed by # */

            while (keypad_Getkey() != 'D');       // Wait until user presses D on the keypad.

            while (keypad_Getkey() != '#');       // Wait until user presses # after D.

            /* Acknowledge emergency */

            emergency_latched = 0;                // Clear emergency latch after user acknowledgement.

            manual_request = 0;                   // Cancel any pending manual watering request.

            pump_OFF();                           // Ensure pump remains OFF.
            irrigation_force_off();               // Keep irrigation controller in OFF state.

            uart0_puts("EMERGENCY CLEARED\r\n");   // Send emergency cleared message through UART.

            cmd_LCD(0x01);                        // Clear LCD display.
            str_LCD((u8 *)"EMERGENCY CLEAR");     // Display emergency cleared message.

            delay_s(1);                           // Wait for one second.

            last_sample_time = millis();          // Reset sensor sampling timer.
            last_info_change = millis();          // Reset LCD display switching timer.
            show_date = 0;                        // Start LCD display with time.

            continue;                             // Restart main loop without executing normal operations.
        }


        /* ---------------------------------
           2. CONFIGURATION MENU
           --------------------------------- */

        if (config_request)                // Check whether SW3/EINT1 requested the configuration menu.
        {
            config_request = 0;            // Clear configuration request flag.

            /* Stop pump before opening menu */

            irrigation_force_off();       // Stop irrigation before entering configuration menu.

            config_menu();                // Open configuration menu for RTC, soil and schedule settings.

            /* Discard old manual request */

            manual_request = 0;            // Cancel any pending manual watering request.

            /* Reset sampling and display timers */

            last_sample_time = millis();  // Reset sensor sampling reference time.
            last_info_change = millis();  // Reset LCD information switching reference time.

            show_date = 0;                // Display time first after exiting configuration menu.

            continue;                     // Restart loop after configuration is completed.
        }


        /* ---------------------------------
           3. CHECK OPERATING MODE
           --------------------------------- */

        if (read_SW1_mode())               // Check whether the mode switch has changed.
        {
            manual_mode = !manual_mode;   // Toggle between AUTO and MANUAL modes.
            manual_request = 0;           // Clear any previous manual watering request.
        }


        /* ---------------------------------
           4. MANUAL WATERING REQUEST
           --------------------------------- */

        if (read_SW2_pressed() && manual_mode) // Check whether manual switch is pressed in MANUAL mode.
        {
            manual_request = 1;                // Set manual watering request.
        }


        /* ---------------------------------
           5. READ SENSORS EVERY 5 SECONDS
           --------------------------------- */

        if ((u32)(current_time - last_sample_time) >= 5000) // Check whether five seconds have elapsed.
        {
            last_sample_time = current_time;  // Update previous sampling time.

            soil_moisture_percent(&soil);     // Read ADC value and convert it into soil moisture percentage.
            temperature_celsius(&temperature); // Read LM35 sensor and convert its output into Celsius.

            uart_log((int)soil, temperature, manual_mode); // Send sensor readings and system status through UART.
        }


        /* ---------------------------------
           6. READ RTC TIME
           --------------------------------- */

        rtc_hhmm = (u32)rtc_hour() * 100 +  // Get RTC hour and multiply by 100.
                   (u32)rtc_minute();       // Add RTC minute to form HHMM format.


        /* ---------------------------------
           7. RUN IRRIGATION CONTROL LOGIC
           --------------------------------- */

        irrigation_update(                 // Call irrigation control function.
            manual_mode,                   // Pass current operating mode.
            manual_request,                // Pass manual watering request.
            soil,                          // Pass current soil moisture percentage.
            current_time,                  // Pass current timer value in milliseconds.
            rtc_hhmm,                      // Pass current RTC time in HHMM format.
            make_date_key()                // Pass current date as YYYYMMDD.
        );


        /* ---------------------------------
           8. CLEAR COMPLETED MANUAL REQUEST
           --------------------------------- */

        if (manual_request &&               // Check whether a manual request exists.
            manual_mode &&                  // Check whether MANUAL mode is active.
            !irrigation_is_running())       // Check whether irrigation is no longer running.
        {
            manual_request = 0;             // Clear completed manual watering request.
        }


        /* ---------------------------------
           9. FIRST LCD ROW
           SOIL AND TEMPERATURE
           --------------------------------- */

        cmd_LCD(0x80);                     // Move cursor to the beginning of the first LCD row.

        str_LCD((u8 *)"SOIL:");            // Display soil moisture label.

        u32_LCD((u32)soil);                // Display soil moisture percentage as an integer.

        char_LCD('%');                     // Display percentage symbol.

        str_LCD((u8 *)" T:");              // Display temperature label.

        f32_LCD(temperature);              // Display temperature value.

        char_LCD('C');                     // Display Celsius symbol.


        /* ---------------------------------
           10. CHANGE TIME / DATE EVERY 2 SEC
           --------------------------------- */

        if ((u32)(current_time - last_info_change) >= 2000) // Check whether two seconds have elapsed.
        {
            last_info_change = current_time; // Update previous LCD switching time.

            show_date = !show_date;          // Toggle between time and date display.
        }


        /* ---------------------------------
           11. SECOND LCD ROW
           --------------------------------- */

        /* Clear only second row */

        cmd_LCD(0xC0);                      // Move cursor to the beginning of the second LCD row.

        str_LCD((u8 *)"                "); // Print 16 spaces to clear the second row.

        cmd_LCD(0xC0);                      // Move cursor back to the beginning of the second row.


        if (show_date == 0)                 // Check whether time display is selected.
        {
            /* Display time HH:MM:SS */

            char_LCD('0' + (rtc_hour() / 10));    // Display tens digit of hour.
            char_LCD('0' + (rtc_hour() % 10));    // Display units digit of hour.
            char_LCD(':');                       // Display colon separator.

            char_LCD('0' + (rtc_minute() / 10));  // Display tens digit of minute.
            char_LCD('0' + (rtc_minute() % 10));  // Display units digit of minute.
            char_LCD(':');                       // Display colon separator.

            char_LCD('0' + (rtc_second() / 10));  // Display tens digit of second.
            char_LCD('0' + (rtc_second() % 10));  // Display units digit of second.
        }
        else                                // Execute when date display is selected.
        {
            /* Display date DD/MM/YY */

            date_value = rtc_date();        // Read current day from RTC.
            month_value = rtc_month();      // Read current month from RTC.
            year_value = rtc_year();        // Read current year from RTC.

            char_LCD('0' + (date_value / 10)); // Display tens digit of date.
            char_LCD('0' + (date_value % 10)); // Display units digit of date.
            char_LCD('/');                    // Display date separator.

            char_LCD('0' + (month_value / 10)); // Display tens digit of month.
            char_LCD('0' + (month_value % 10)); // Display units digit of month.
            char_LCD('/');                     // Display date separator.

            /* Only last two digits of year */

            char_LCD('0' + ((year_value / 10) % 10)); // Display tens digit of last two year digits.
            char_LCD('0' + (year_value % 10));       // Display units digit of year.
        }


        /* ---------------------------------
           12. DISPLAY MODE
           --------------------------------- */

        char_LCD(' ');                     // Print space after time or date.

        if (manual_mode)                   // Check whether MANUAL mode is active.
            char_LCD('M');                 // Display M for MANUAL mode.
        else
            char_LCD('A');                 // Display A for AUTO mode.

        char_LCD(' ');                     // Print space after operating mode.


        /* ---------------------------------
           13. DISPLAY PUMP STATUS
           --------------------------------- */

        char_LCD('P');                     // Display pump status label.
        char_LCD(':');                     // Display colon after pump label.

        if (pump_status())                 // Check whether pump is ON.
        {
            str_LCD((u8 *)"ON ");           // Display ON and one trailing space.
        }
        else                               // Execute when pump is OFF.
        {
            str_LCD((u8 *)"OFF");           // Display OFF.
        }
    }
}
