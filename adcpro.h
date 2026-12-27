#ifndef ADC_H
#define ADC_H

#include "types.h"       // Includes user-defined data types

// Function declarations for ADC operations

// Initializes the ADC peripheral
void adc_init(void);

// Reads soil moisture sensor value and converts it into percentage
// sper: Pointer to store soil moisture percentage
void soil_moisture_percent(float *sper);

// Reads LM35 temperature sensor value and converts it into Celsius
// tdegc: Pointer to store temperature in degree Celsius
void temperature_celsius(float *tdegc);

// Reads the digital value from the specified ADC channel
// channel: ADC channel number to be selected
// dval: Pointer to store the ADC digital value
// eAR: Pointer to store the calculated analog equivalent result
void adc_read(u32 channel, u32 *dval, float *eAR);

#endif