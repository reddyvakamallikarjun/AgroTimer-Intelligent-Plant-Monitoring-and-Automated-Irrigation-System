
#include "irregation.h"   // Includes irrigation function declarations and data types.
#include "gpiopro.h"      // Includes pump control functions such as pump_ON() and pump_OFF().
#include "uartpro.h"      // Includes UART functions for sending messages.

/* Default irrigation settings */

// Minimum soil moisture percentage.
// If soil moisture is below this value, the soil is considered dry.
u8 dry_limit = 35;

// Target soil moisture percentage.
// The pump stops when soil moisture reaches this value.
u8 target_moisture = 60;

// Morning irrigation schedule.
u8 morning_hour = 6;
u8 morning_minute = 0;

// Evening irrigation schedule.
u8 evening_hour = 18;
u8 evening_minute = 0;

// Maximum time the pump is allowed to run, in seconds.
u16 max_pump_seconds = 120;


/* Internal status variables */

// Indicates whether the pump is currently running.
// 0 = OFF, 1 = ON.
static u8 pump_running = 0;

// Indicates whether the pump has reached its maximum running time.
// 0 = Not timed out, 1 = Timed out.
static u8 pump_timed_out = 0;

// Stores the time at which the pump was started, in milliseconds.
static u32 pump_start_time = 0;

// Stores the previous calendar date.
// Used to detect when a new day begins.
static u32 previous_date = 0;

// Indicates whether the morning schedule has already been processed today.
// 0 = Not completed, 1 = Already processed.
static u8 morning_schedule_done = 0;

// Indicates whether the evening schedule has already been processed today.
// 0 = Not completed, 1 = Already processed.
static u8 evening_schedule_done = 0;

// Remembers whether an emergency was active in the previous update.
// Used to prevent automatic pump restart immediately after emergency acknowledgement.
static u8 emergency_was_active = 0;


// This variable is set by the EINT2 emergency interrupt in interrupt.c.
// volatile tells the compiler that its value can change unexpectedly.
extern volatile unsigned char emergency_latched;


/* Stop the pump and print the reason */
static void stop_pump(u8 timeout, const char *reason)
{
    // Stop the pump only if it is currently running.
    if (pump_running)
    {
        pump_OFF();             // Switch OFF the physical pump.
        pump_running = 0;       // Update the software pump status.

        // Send the stopping reason through UART.
        uart0_puts(reason);

        // If timeout is 1, print the configured maximum pump time.
        if(timeout)
            uart0_interger(max_pump_seconds);

        // Print the final pump status.
        uart0_puts(" | PUMP=OFF\r\n");
    }
}


/* Start the pump only when safety conditions allow it */
static void start_pump(u32 current_time, const char *reason)
{
    // Start the pump only if:
    // 1. Pump is currently OFF.
    // 2. Emergency condition is not active.
    // 3. Pump has not timed out.
    if ((!pump_running) &&
        (!emergency_latched) &&
        (!pump_timed_out))
    {
        pump_ON();                      // Switch ON the physical pump.

        pump_running = 1;               // Update software pump status.
        pump_start_time = current_time; // Store the pump starting time.

        // Send the starting reason through UART.
        uart0_puts(reason);

        // Print the pump ON status.
        uart0_puts(" | PUMP=ON\r\n");
    }
}


/* Initialize irrigation state */
void irrigation_init(void)
{
    pump_OFF();                 // Ensure the pump is OFF during initialization.

    pump_running = 0;           // Initialize pump status as OFF.
    pump_timed_out = 0;         // Clear the timeout flag.

    pump_start_time = 0;        // Clear the pump starting time.
    previous_date = 0;          // Clear the previous date.

    morning_schedule_done = 0; // Allow morning schedule to execute.
    evening_schedule_done = 0; // Allow evening schedule to execute.

    emergency_was_active = 0;  // Clear the previous emergency status.
}


/* Stop the current watering cycle.
   Used when configuration is requested. */
void irrigation_force_off(void)
{
    // Stop the pump and send the cancellation message through UART.
    stop_pump(0, "IRRIGATION CANCELLED");
}


/* Return 1 if pump is running, otherwise return 0 */
u8 irrigation_is_running(void)
{
    // Return the current software pump status.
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
    // Local variables used for schedule calculations.
    u32 current_minutes;
    u32 morning_minutes;
    u32 evening_minutes;

    // Indicates whether a morning or evening schedule was triggered.
    // 0 = No schedule request, 1 = Schedule request.
    u8 scheduled_request = 0;


    /* Convert RTC time HHMM into minutes after midnight.
       Example: 06:30 becomes 390 minutes. */

    // Extract hours using division by 100 and convert them into minutes.
    current_minutes = (hhmm / 100) * 60 + (hhmm % 100);

    // Convert the morning schedule time into minutes.
    morning_minutes = (u32)morning_hour * 60 + morning_minute;

    // Convert the evening schedule time into minutes.
    evening_minutes = (u32)evening_hour * 60 + evening_minute;


    /* Emergency has the highest priority */

    // Check whether the emergency interrupt has activated the emergency flag.
    if (emergency_latched)
    {
        // If the pump is running, stop it immediately.
        if (pump_running)
        {
            pump_OFF();         // Physically switch OFF the pump.
            pump_running = 0;   // Update software pump status.
        }

        // Remember that an emergency was active.
        emergency_was_active = 1;

        // Exit this function without executing normal irrigation logic.
        return;
    }


    /* After emergency acknowledgement, do not start in this update */

    // This condition executes after the emergency flag has been cleared.
    if (emergency_was_active)
    {
        emergency_was_active = 0; // Clear the previous emergency status.

        pump_timed_out = 0;       // Clear the timeout flag.

        // Exit now to prevent an immediate pump restart.
        return;
    }


    /* Detect a new calendar day and reset daily schedule flags */

    // Compare the current RTC date with the previously stored date.
    if (date_key != previous_date)
    {
        previous_date = date_key; // Store the new date.

        // Reset both schedule flags for the new day.
        morning_schedule_done = 0;
        evening_schedule_done = 0;
    }


    /* AUTOMATIC MODE */

    // manual_mode = 0 means automatic irrigation mode.
    if (manual_mode == 0)
    {
        /* Check morning schedule */

        // Check whether the morning schedule time has arrived
        // and whether it has not already been processed today.
        if ((current_minutes >= morning_minutes) &&
            (morning_schedule_done == 0))
        {
            morning_schedule_done = 1; // Mark morning schedule as processed.

            scheduled_request = 1;     // Generate a schedule request.
        }


        /* Check evening schedule */

        // Check whether the evening schedule time has arrived
        // and whether it has not already been processed today.
        if ((current_minutes >= evening_minutes) &&
            (evening_schedule_done == 0))
        {
            evening_schedule_done = 1; // Mark evening schedule as processed.

            scheduled_request = 1;     // Generate a schedule request.
        }


        /* Start only if schedule is active and soil is dry */

        // Start irrigation only when:
        // 1. A schedule request is generated.
        // 2. Soil moisture is below the dry limit.
        // 3. Pump is currently OFF.
        if ((scheduled_request == 1) &&
            (moisture < dry_limit) &&
            (pump_running == 0))
        {
            pump_timed_out = 0; // Clear any previous timeout condition.

            // Start the pump and send the reason through UART.
            start_pump(now_ms, "SCHEDULE MATCH | SOIL DRY");
        }
    }


    /* MANUAL MODE */

    // manual_mode = 1 means manual irrigation mode.
    else
    {
        // Start the pump when a manual request is received
        // and the pump is currently OFF.
        if ((manual_request == 1) && (pump_running == 0))
        {
            pump_timed_out = 0; // Clear any previous timeout condition.

            // Start the pump and print the manual request message.
            start_pump(now_ms, "MANUAL REQUEST");
        }
    }


    /* If pump is running, check the stop conditions */

    // Execute the following conditions only when the pump is ON.
    if (pump_running)
    {
        /* Stop when target moisture is reached */

        // Check whether soil moisture has reached or exceeded the target.
        if (moisture >= target_moisture)
        {
            // Stop the pump and send the target reached message.
            stop_pump(0, "TARGET REACHED");

            // Clear the timeout flag because the target was reached normally.
            pump_timed_out = 0;
        }


        /* Stop when maximum pump runtime is reached */

        // Calculate the elapsed time:
        // Current time - Pump starting time.
        // Compare it with the maximum allowed pump running time in milliseconds.
        else if ((u32)(now_ms - pump_start_time) >=
                 ((u32)max_pump_seconds * 1000UL))
        {
            // Stop the pump and print the maximum runtime information.
            stop_pump(1, "MAXIMUM RUN TIMEOUT");

            // Set the timeout flag to prevent another start
            // until the appropriate reset condition occurs.
            pump_timed_out = 1;
        }
    }
}
