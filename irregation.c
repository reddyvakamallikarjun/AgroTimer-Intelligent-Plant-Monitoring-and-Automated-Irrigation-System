#include "irregation.h"
#include "gpiopro.h"
#include "uartpro.h"

/* Default settings */
u8 dry_limit = 35;
u8 target_moisture = 60;

u8 morning_hour = 6;
u8 morning_minute = 0;

u8 evening_hour = 18;
u8 evening_minute = 0;

u16 max_pump_seconds = 120;

/* Internal status variables */
static u8 pump_running = 0;
static u8 pump_timed_out = 0;

static u32 pump_start_time = 0;
static u32 previous_date = 0;

static u8 morning_schedule_done = 0;
static u8 evening_schedule_done = 0;

static u8 emergency_was_active = 0;

/* This variable is set by the EINT2 emergency interrupt in interrupt.c */
extern volatile unsigned char emergency_latched;


/* Stop the pump and print the reason */
static void stop_pump(u8 timeout,const char *reason)
{
    if (pump_running)
    {
        pump_OFF();
        pump_running = 0;

        uart0_puts(reason);
		if(timeout)
			uart0_interger(max_pump_seconds);
		//max_pump_seconds 
        uart0_puts(" | PUMP=OFF\r\n");

    }
}


/* Start the pump only when safety conditions allow it */
static void start_pump(u32 current_time, const char *reason)
{
    if ((!pump_running) &&
        (!emergency_latched) &&
        (!pump_timed_out))
    {
        pump_ON();

        pump_running = 1;
        pump_start_time = current_time;

        uart0_puts(reason);
        uart0_puts(" | PUMP=ON\r\n");
    }
}


/* Initialize irrigation state */
void irrigation_init(void)
{
    pump_OFF();

    pump_running = 0;
    pump_timed_out = 0;

    pump_start_time = 0;
    previous_date = 0;

    morning_schedule_done = 0;
    evening_schedule_done = 0;

    emergency_was_active = 0;
}


/* Stop the current watering cycle.
   Used when configuration is requested. */
void irrigation_force_off(void)
{
    stop_pump(0,"IRRIGATION CANCELLED");
}


/* Return 1 if pump is running, otherwise return 0 */
u8 irrigation_is_running(void)
{
    return pump_running;
}


/* Main irrigation decision function */
void irrigation_update(u8 manual_mode,
                       u8 manual_request,
                       int moisture,
                       u32 now_ms,
                       u32 hhmm,
                       u32 date_key)
{
    u32 current_minutes;
    u32 morning_minutes;
    u32 evening_minutes;
    u8 scheduled_request = 0;

    /* Convert RTC time HHMM into minutes after midnight.
       Example: 06:30 becomes 390 minutes. */
    current_minutes = (hhmm / 100) * 60 + (hhmm % 100);

    morning_minutes = (u32)morning_hour * 60 + morning_minute;
    evening_minutes = (u32)evening_hour * 60 + evening_minute;


    /* Emergency has the highest priority */
    if (emergency_latched)
    {
        if (pump_running)
        {
            pump_OFF();
            pump_running = 0;
        }

        emergency_was_active = 1;
        return;
    }


    /* After emergency acknowledgement, do not start in this update */
    if (emergency_was_active)
    {
        emergency_was_active = 0;
        pump_timed_out = 0;
        return;
    }


    /* Detect a new calendar day and reset daily schedule flags */
    if (date_key != previous_date)
    {
        previous_date = date_key;

        morning_schedule_done = 0;
        evening_schedule_done = 0;
    }


    /* AUTOMATIC MODE */
    if (manual_mode == 0)
    {
        /* Check morning schedule */
        if ((current_minutes >= morning_minutes) &&
            (morning_schedule_done == 0))
        {
            morning_schedule_done = 1;
            scheduled_request = 1;
        }

        /* Check evening schedule */
        if ((current_minutes >= evening_minutes) &&
            (evening_schedule_done == 0))
        {
            evening_schedule_done = 1;
            scheduled_request = 1;
        }

        /* Start only if schedule is active and soil is dry */
        if ((scheduled_request == 1) &&
            (moisture < dry_limit) &&
            (pump_running == 0))
        {
            pump_timed_out = 0;
            start_pump(now_ms, "SCHEDULE MATCH | SOIL DRY");
        }
    }

    /* MANUAL MODE */
    else
    {
        if ((manual_request == 1) && (pump_running == 0))
        {
            pump_timed_out = 0;
            start_pump(now_ms, "MANUAL REQUEST");
        }
    }


    /* If pump is running, check the stop conditions */
    if (pump_running)
    {
        /* Stop when target moisture is reached */
        if (moisture >= target_moisture)
        {
            stop_pump(0,"TARGET REACHED");
            pump_timed_out = 0;
        }

        /* Stop when maximum pump runtime is reached */
        else if ((u32)(now_ms - pump_start_time) >=
                 ((u32)max_pump_seconds * 1000UL))
        {
            stop_pump(1,"MAXIMUM RUN TIMEOUT");
            pump_timed_out = 1;
        }
    }
}

