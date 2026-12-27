
#include <LPC21xx.h>       // Header file for LPC2148 microcontroller registers
#include "rtcpro.h"        // Header file containing RTC function declarations
#include "types.h"         // Header file containing data type definitions

// Bit 1 of the CCR register is used to reset the RTC counters
#define RTC_RST    (1<<1)

// Bit 0 of the CCR register enables or disables the RTC counters
// 1 = Enable RTC counters
// 0 = Disable RTC counters
#define RTC_ENABLE (1<<0)

// Bit 4 of the CCR register selects the RTC clock source
// 1 = Use external 32.768 kHz oscillator
// 0 = Use internal PCLK as RTC clock source
#define RTC_CLKSRC (1<<4)

// Function to initialize the RTC
void rtc_init(void)
{
    CCR = RTC_RST;                       // Reset the RTC counters
    CCR = RTC_ENABLE | RTC_CLKSRC;       // Enable RTC and select external clock source
}

// Function to read the current hour from the RTC
unsigned int rtc_hour(void)
{
    return HOUR;                         // Return the value stored in the HOUR register
}

// Function to read the current minute from the RTC
unsigned int rtc_minute(void)
{
    return MIN;                          // Return the value stored in the MIN register
}

// Function to read the current second from the RTC
unsigned int rtc_second(void)
{
    return SEC;                          // Return the value stored in the SEC register
}

// Function to read the current date (day of the month)
unsigned int rtc_date(void)
{
    return DOM;                          // Return day of month (1 to 31)
}

// Function to read the current month
unsigned int rtc_month(void)
{
    return MONTH;                        // Return month (1 to 12)
}

// Function to read the current year
unsigned int rtc_year(void)
{
    return YEAR;                         // Return year (0 to 4095)
}

// Function to set the RTC time
// h = hours, m = minutes, s = seconds
void rtc_set_time(u32 h, u32 m, u32 s)
{
    // Check whether the given time values are within valid ranges
    if(h < 24 && m < 60 && s < 60)
    {
        CCR = RTC_RST;                   // Stop and reset RTC counters

        HOUR = h;                        // Store the hour value
        MIN  = m;                        // Store the minute value
        SEC  = s;                        // Store the second value

        CCR = RTC_ENABLE | RTC_CLKSRC;   // Restart RTC with the selected clock source
    }
}

// Function to set the RTC date
// d = day, mo = month, y = year
void rtc_set_date(u32 d, u32 mo, u32 y)
{
    // Validate day (1-31), month (1-12), and year (0-4095)
    if((d >= 1 && d <= 31) &&
       (mo >= 1 && mo <= 12) &&
       (y <= 4095))
    {
        CCR = RTC_RST;                   // Stop and reset RTC counters

        DOM   = d;                       // Store the day of the month
        MONTH = mo;                      // Store the month
        YEAR  = y;                       // Store the year

        CCR = RTC_ENABLE | RTC_CLKSRC;   // Restart RTC with the selected clock source
    }
}
