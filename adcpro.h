#ifndef ADC_H
#define ADC_H
#include"types.h"
void adc_init(void);
void soil_moisture_percent(float *sper);
void temperature_celsius(float *tdegc);
void adc_read(u32 channel,u32 *dval,float *eAR);

#endif
