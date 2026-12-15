#ifndef IRREGATION_H
#define IRREGATION_H

#include "types.h"

/* Irrigation configuration variables */
extern u8 dry_limit;
extern u8 target_moisture;

extern u8 morning_hour;
extern u8 morning_minute;

extern u8 evening_hour;
extern u8 evening_minute;

extern u16 max_pump_seconds;


/* Initialize irrigation */
void irrigation_init(void);

/* Main irrigation control */
void irrigation_update(u8 manual_mode,
                       u8 manual_request,
                       int moisture,
                       u32 now_ms,
                       u32 hhmm,
                       u32 date_key);

/* Stop pump during configuration/emergency */
void irrigation_force_off(void);

/* Check pump status */
u8 irrigation_is_running(void);

/* Get actual pump runtime in seconds */
u32 irrigation_get_runtime(void);

#endif