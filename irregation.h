#ifndef IRRIGATION_H
#define IRRIGATION_H

#include "types.h"

/* Irrigation settings are simple global variables.
   No structure is used. */

extern u8 dry_limit;
extern u8 target_moisture;

extern u8 morning_hour;
extern u8 morning_minute;

extern u8 evening_hour;
extern u8 evening_minute;

extern u16 max_pump_seconds;

/* Functions used by main.c and menu.c */
void irrigation_init(void);

void irrigation_update(u8 manual_mode,
                       u8 manual_request,
                       int moisture,
                       u32 now_ms,
                       u32 hhmm,
                       u32 date_key);

void irrigation_force_off(void);

u8 irrigation_is_running(void);

#endif

