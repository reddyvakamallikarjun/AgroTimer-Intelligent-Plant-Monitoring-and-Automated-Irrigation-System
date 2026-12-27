#ifndef IRREGATION_H
#define IRREGATION_H

#include "types.h"       // Includes user-defined data types

/*------------------------------------------------
   Global Irrigation Configuration Variables
------------------------------------------------*/

// Minimum soil moisture percentage to start irrigation
extern u8 dry_limit;

// Target soil moisture percentage to stop irrigation
extern u8 target_moisture;

// Morning irrigation schedule
extern u8 morning_hour;       // Stores morning schedule hour
extern u8 morning_minute;     // Stores morning schedule minute

// Evening irrigation schedule
extern u8 evening_hour;       // Stores evening schedule hour
extern u8 evening_minute;     // Stores evening schedule minute

// Maximum allowed pump running time in seconds
extern u16 max_pump_seconds;


/*------------------------------------------------
   Irrigation Function Declarations
------------------------------------------------*/

// Initializes irrigation settings and internal variables
void irrigation_init(void);

// Main function to control automatic and manual irrigation
// manual_mode    : 1 = MANUAL mode, 0 = AUTO mode
// manual_request : 1 = Manual watering requested, 0 = No request
// moisture       : Current soil moisture percentage
// now_ms         : Current elapsed time in milliseconds
// hhmm           : Current RTC time in HHMM format
// date_key       : Current date value used to identify the day
void irrigation_update(u8 manual_mode,
                       u8 manual_request,
                       int moisture,
                       u32 now_ms,
                       u32 hhmm,
                       u32 date_key);

// Immediately stops the pump during configuration or emergency conditions
void irrigation_force_off(void);

// Checks the current irrigation status
// Returns 1 if the pump is running, otherwise returns 0
u8 irrigation_is_running(void);

// Returns the actual pump running time in seconds
u32 irrigation_get_runtime(void);

#endif#ifndef RTC_H
#define RTC_H

#include "types.h"       // Includes user-defined data types

// Initializes the internal RTC peripheral of the LPC2148
void rtc_init(void);


// Returns the current hour from the RTC (0–23)
unsigned int rtc_hour(void);

// Returns the current minute from the RTC (0–59)
unsigned int rtc_minute(void);

// Returns the current second from the RTC (0–59)
unsigned int rtc_second(void);


// Sets the RTC time
// h : Hour value
// m : Minute value
// s : Second value
void rtc_set_time(u32 h, u32 m, u32 s);


// Returns the current date (1–31)
unsigned int rtc_date(void);

// Returns the current month (1–12)
unsigned int rtc_month(void);

// Returns the current year
unsigned int rtc_year(void);


// Sets the RTC date
// d  : Day value
// mo : Month value
// y  : Year value
void rtc_set_date(u32 d, u32 mo, u32 y);

#endif