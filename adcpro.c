#include<LPC21xx.h>
#include"adcpro.h"
#include"delay.h"
#include"lcdpro.h"

//clock defines
#define FOSC 12000000
#define CCLK (FOSC*5)
#define PCLK (CCLK/4)
#define ADC_CLK 3000000
#define CLK_DIV ((PCLK/ADC_CLK)-1)//it gives 4MHZ (which is less than 4.5MHZ(ADC operating voltage)

//defines for ADCR sfr
#define CLK_DIV_BITS_START           8
#define PDN_BIT                      21
#define ADC_CONV_START_BIT          24

//defines for ADGDR sfr
#define DIGITAL_RESULT_BITS_START     6
#define DONE_BIT                      31

//example calibration endpoints;
#define SOIL_DRY_RAW   800
#define SOIL_WET_RAW   300

//int dval;
//float eAR;
float temp;
int moist;

void adc_init(void)
{
	//p0/28=AD0.1 and p0.29=AD0.2 ,function 1
	PINSEL1&=~((3<<24)|(3<<26));
	PINSEL1 |=((1<<24)|(1<<26));
	ADCR |= ((CLK_DIV<<CLK_DIV_BITS_START)|(1<<PDN_BIT));
}

void adc_read(u32 channel,u32 *dval,float *eAR)
{
	//clear any prev channel select
	ADCR &= (0xffffff00);
	//providing analog input channel for sampling
	ADCR |= (1<<ADC_CONV_START_BIT)|(1<<channel);
	
	//wait until sampling and conversion complete
	delay_us(3);
	
	
	//check conversion done
	while(((ADDR>>DONE_BIT)&1)==0);
	
	
	//stop adc conversion 
	ADCR &=~(1<<ADC_CONV_START_BIT);
	*dval=((ADDR>>DIGITAL_RESULT_BITS_START)&1023);
	*eAR=((*dval)*(3.3/1023));
	
}
void soil_moisture_percent(float *sper)
{
	s8 temp=0;
    u32 dval;
    float eAR;
    //float pct;

    adc_read(1, &dval, &eAR); // Read soil moisture from channel 1 (AD0.1 / P0.28)
	 temp=10.0f+(((3.18f-eAR)*90.0f)/(3.18f-1.00f));
	 temp=(temp<0)?0:temp;
	 temp=(temp>100)?100:temp;
	 *sper=temp;
    /*pct = (((float)SOIL_DRY_RAW - (float)dval) * 100.0f) /
          ((float)SOIL_DRY_RAW - (float)SOIL_WET_RAW);

    if (pct < 0.0f)
    {
        pct = 0.0f;
    }
    if (pct > 100.0f)
    {
        pct = 100.0f;
    }

    *sper = (int)pct;*/
	/*if(dval>=850)
	 *sper=0;
	else if(dval<=250)
		*sper=100;
	else
		*sper=((850-dval)*100.0)/(850-250);*/

}
void temperature_celsius(float *tdegc)
{
	u32 dval;
	float eAR;
	adc_read(2,&dval,&eAR);
	*tdegc=eAR*100;
}

	


