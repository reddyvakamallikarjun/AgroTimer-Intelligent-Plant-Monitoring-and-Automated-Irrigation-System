#include<LPC21xx.h>
#include"uartpro.h"
#include"lcdpro.h"
#include"delay.h"

/*#define FOSC 11059200
#define CCLK (FOSC*5)
#define PCLK (CCLK/4)
#define UART_BAUD 9600
#define UART_DIVISOR (PCLK/(16 * UART_BAUD))*/

//define for PINSEL0 sfr
#define TXD0_PIN_FUNC (1<<0)
#define RXD0_PIN_FUNC (1<<2)
 
//U0LCR sfr defines
#define WORD_LEN_BIT 3
#define DLAB_BIT     7						  

//U0LSR sfr defines
#define DR_BIT       0
#define TEMT_BIT	 6

void uart0_init(void)
{
//cfg p0.0,p0.1 as TXD0,RXD0 pin functions
PINSEL0&=~((3<<(0*2))|(3<<(1*2)));
PINSEL0|=TXD0_PIN_FUNC|RXD0_PIN_FUNC;

//cfg U0LCR :8N1,enable DLAB to configure baudrate
U0LCR=(1<<DLAB_BIT)|(WORD_LEN_BIT);

//cfg baudrate
U0DLL=98;//baudrate divisor low byte
U0DLM=0;//baudrate divisor high byte

//lock cfg baudrate
U0LCR&=~(1<<DLAB_BIT);
}



void uart0_putc(char c)
{
	while((U0LSR&(1<<5))==0);
U0THR=c;

}

void uart0_puts(const char *s)
{
while(*s)
uart0_putc(*s++);

}

void uart0_interger(unsigned int n)
{
char b[10];
int i=0;
if(n==0)
{
uart0_putc('0');
return;
}
while(n&&i<10)
{
b[i++]=(n%10)+'0';
n/=10;
}
while(i)
uart0_putc(b[--i]);
}

