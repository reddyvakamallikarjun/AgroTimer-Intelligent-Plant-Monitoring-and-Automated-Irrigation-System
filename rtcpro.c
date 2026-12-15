#include<LPC21xx.h>
#include"rtcpro.h"
#include"types.h"


#define RTC_RST    (1<<1)
//Clock Enable --> 1 = Enable RTC counters  
//								 0 = Disable RTC couters
#define RTC_ENABLE (1<<0)
// 1 = Use external 32.768 kHz oscillator
// 0 = Use internal PCLK as RTC clock source
#define RTC_CLKSRC  (1<<4) 

void rtc_init(void)
{
	CCR = RTC_RST;
	CCR = RTC_ENABLE | RTC_CLKSRC;
}

unsigned int rtc_hour(void)
{
	//HOUR register
	return HOUR;
}

unsigned int rtc_minute(void)
{
	//MIN register
	return MIN;
}

unsigned int rtc_second(void)
{
	//SEC register
	return SEC;
}

unsigned int rtc_date(void)
{
	// DOM (Day of Month) register (1 - 31)
	return DOM;
}

unsigned int rtc_month(void)
{
	// MONTH register (1 - 12)
	return MONTH;
}

unsigned int rtc_year(void)
{
	// YEAR register (0 - 4095)
	return YEAR;
}
void rtc_set_time(u32 h,u32 m,u32 s)
{
	if(h<24 && m<60 && s<60)
	{
		CCR = RTC_RST;
		HOUR=h;
		MIN=m;
		SEC=s;
		CCR = RTC_ENABLE | RTC_CLKSRC;
	}
}

void rtc_set_date(u32 d, u32 mo, u32 y)
{
	// Validate day of month (1-31), month (1-12), and year (0-4095)
	if((d >= 1 && d <= 31) && (mo >= 1 && mo <= 12) && (y <= 4095))
	{
		// Stop and reset RTC before updating date registers
		CCR = RTC_RST;
		DOM = d;
		MONTH = mo;
		YEAR = y;
		// Re-enable RTC with selected clock source
		CCR = RTC_ENABLE | RTC_CLKSRC;
	}
}




