#ifndef IRRIGATION_H
#define IRRIGATION_H

#include "types.h"       // Includes user-defined data types

/*------------------------------------------------
   Global Irrigation Settings
   These variables store irrigation configuration.
   No structure is used.
------------------------------------------------*/

// Soil moisture threshold below which irrigation starts
extern u8 dry_limit;

// Target soil moisture percentage at which irrigation stops
extern u8 target_moisture;

// Morning irrigation schedule
extern u8 morning_hour;       // Morning schedule hour
extern u8 morning_minute;     // Morning schedule minute

// Evening irrigation schedule
extern u8 evening_hour;       // Evening schedule hour
extern u8 evening_minute;     // Evening schedule minute

// Maximum allowed pump running time in seconds
extern u16 max_pump_seconds;


/*------------------------------------------------
   Irrigation Function Declarations
   These functions are used by main.c and menu.c
------------------------------------------------*/

// Initializes irrigation settings and internal variables
void irrigation_init(void);

// Updates irrigation operation based on mode, moisture,
// time, and scheduled irrigation conditions
//
// manual_mode    : 1 = MANUAL mode, 0 = AUTO mode
// manual_request : 1 = Manual watering requested, 0 = No request
// moisture       : Current soil moisture percentage
// now_ms         : Current elapsed time in milliseconds
// hhmm           : Current time in HHMM format
// date_key       : Current date value used to identify the day
void irrigation_update(u8 manual_mode,
                       u8 manual_request,
                       int moisture,
                       u32 now_ms,
                       u32 hhmm,
                       u32 date_key);

// Immediately stops the pump and resets active irrigation
void irrigation_force_off(void);

// Returns 1 if irrigation is running, otherwise returns 0
u8 irrigation_is_running(void);

#endif