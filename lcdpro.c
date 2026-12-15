
#include<LPC21xx.h>
#include"delay.h"
#include"types.h"
#include"lcdpro.h"
#include"defines.h"

//lcd pins
#define LCD_START_BIT 8
#define LCD_RS_BIT    16
#define LCD_EN_BIT    17

//lcd defines 
#define CLEAR_LCD             0x01
#define RETURN_CUR_HOME 		  0x02
#define SHIFT_CUR_RIGHT 		  0x06
#define SHIFT_CUR_LEFT  		  0x07
#define DISPLAY_OFF     		  0x80
#define DISPLAY_ON_CUR_OFF	  0x0C
#define DISPLAY_ON_CUR_ON 	  0x0E
#define DISPLAY_ON_CUR_BLINK  0x0F
#define SHIFT_DISPLAY_LEFT    0x10
#define SHIFT_DISPLAY_RIGHT   0x14
#define MODE_8BIT_2LINE       0x38
#define MODE_4BIT_2LINE       0x28
#define LINE1_POS0            0x80
#define LINE2_POS0            0xc0


void init_LCD(void)
{
	//default p0.8-p0.17 are GPIO
	WRITEBYTE(IODIR0,LCD_START_BIT,0xff);//data pins
	SETBIT(IODIR0,LCD_RS_BIT);//RS pin
	SETBIT(IODIR0,LCD_EN_BIT);//ENABLE pin
	delay_ms(15);
	cmd_LCD(0x30);
	delay_ms(5);
	cmd_LCD(0x30);
	delay_us(160);
	cmd_LCD(0x30);
	delay_us(160);
	cmd_LCD(MODE_8BIT_2LINE);
	//cmd_LCD(SHIFT_DISPLAY_LEFT);
	cmd_LCD(CLEAR_LCD);
	cmd_LCD(SHIFT_CUR_RIGHT);
	cmd_LCD(DISPLAY_ON_CUR_BLINK);
}
//writing in the LCD
void write_LCD(u8 data)
{
	WRITEBYTE(IOPIN0,LCD_START_BIT,data);
	//making enable bit 17 is high
	SETBIT(IOSET0,LCD_EN_BIT);
	delay_us(1);
	//making enable bit 17 is low
	SETBIT(IOCLR0,LCD_EN_BIT);
	delay_ms(1);
}

//function for commanding LCD
void cmd_LCD(u8 cmd)
{
	//making RS 16 bit zero for instruction register  
	SETBIT(IOCLR0,LCD_RS_BIT);
	write_LCD(cmd);
}

//function for  displaying string on LCD
void str_LCD(u8 *ptr)
{
	while(*ptr!='\0')
	{
		char_LCD(*ptr++);
	//	ptr++;
	}
}


//function for displaying char on LCD  
void char_LCD(u8 value)
{
	//making RS 16 bit one for data register
	SETBIT(IOSET0,16);
	write_LCD(value);
}

//function for integral values
void u32_LCD(u32 num)
{
	s8 i=0;
	u8 str[20];
	if(num==0)
		char_LCD('0');
	else
	{
		for(;num;num/=10)
		{
			str[i]=num%10+48;
			i++;
		}
		for(--i;i>=0;i--)
		char_LCD(str[i]);
	}
}


//function for signed intergers
void s32_LCD(s32 num)
{
	if(num<0)
	{
		char_LCD('-');
		num=-num;
	}
	u32_LCD((u32)num);
}

//function for floating values
void f32_LCD(f32 fval)
{
	u32 ipart,dec;
	if(fval<0)
	{
		char_LCD('-');
		fval=-fval;
	}
	ipart=(u32)fval;
	dec=(u32)(((fval-ipart)*100)+0.5);
	if(dec==100)
	{
		ipart++;
		dec=0;
	}
	u32_LCD(ipart);
	char_LCD('.');
	char_LCD((dec/10)+48);
	char_LCD((dec%10)+48);
}


//function for setting cursor in the particular position
void setcursor_LCD(u8 row,u8 col)
{
	u8 set=(row==0)?(LINE1_POS0+col):(LINE2_POS0+col);
	cmd_LCD(set);
}


