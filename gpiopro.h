#ifndef GPIO_H
#define GPIO_H
#include"types.h"

#define PUMP_PIN   4      //pump pin connected to led
#define SW1_PIN    18     //mode selector switch pin:p0.18
#define SW2_PIN    19     //manual watering request switch pin:p0.19

void init_GPIO(void);     //configure the pump pin and swtich inputs
void pump_OFF(void);      //making p0.4 LOW to turn OFF the pump
void pump_ON(void);       //making p0.4 HIGH to turn ON the pump
u8 pump_status(void);      //it returns the current state of pump
u8 read_SW1_mode(void);   //it returns 1 for MANUAL mode,0 for AUTO mode
u8 read_SW2_pressed(void);//it return 1 if SW2 pressed otherwise Debounce
#endif
