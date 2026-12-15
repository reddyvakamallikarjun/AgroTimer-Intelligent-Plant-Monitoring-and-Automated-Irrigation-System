#include<LPC21xx.h>
#include"timerpro.h"

#define T_CNT_RST  (1<<1)
#define T_CNT_EN   (1<<0)

void timer0_init(void)
{
	//reset the timer
	T0TCR=T_CNT_RST;
	
	T0PR=14999;  //PCLK=15MHZ  T={PR+1}/{PCLK}
				       //TC increments every 1ms
	
	T0TC=0;//clear timer counter
	T0PC=0;//clear prescale counter
	
	T0TCR=T_CNT_EN;
}
unsigned int millis(void)
{
	return T0TC;
}

