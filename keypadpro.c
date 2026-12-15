#include<LPC21xx.h>
#include"keypadpro.h"
#include"defines.h"
#include"types.h"
#include"delay.h"
#include"lcdpro.h"

#define ROW  16
#define COL  20
char keymap[][4]={{'1','2','3','A'},
                   {'4','5','6','B'},
                   {'7','8','9','C'},
                   {'*','0','#','D'}};
void init_keypad()
{
        IODIR1 |=(0x0f<<ROW);
        IODIR1 &=~(0x0f<<COL);
        IOSET1  =0x0f<<ROW;
}

u8 keypad_Getkey(void)
{
	u32 r,c,col;
	for(r=0;r<4;r++)
	{
		IOSET1=(0x0f<<ROW);//all rows are HIGH
		IOCLR1=(1<<ROW+r);//select one row to low
		delay_ms(2);
		
		col=(IOPIN1>>20)&0xff;//read 4 columns
		for(c=0;c<4;c++)
		{
			if((col&(1<<c))==0)//low means key pressed
			{
			delay_ms(20); //debounce 
			if((((IOPIN1>>20)&0x0f)&(1<<c))==0)
			{
				while((((IOPIN1>>20)&0x0f)&(1<<c))==0);
					return keymap[r][c];
			}
			}
		}
		}
		return 0;//no key
}



