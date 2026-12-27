// Generates delay in milliseconds
void delay_ms(unsigned int tdly)
{
    tdly *= 12000;       // Converts milliseconds into loop iterations
    while(tdly--);       // Executes the loop to generate the delay
}


// Generates delay in seconds
void delay_s(unsigned int tdly)
{
    tdly *= 12000000;    // Converts seconds into loop iterations
    while(tdly--);       // Executes the loop to generate the delay
}


// Generates delay in microseconds
void delay_us(unsigned int tdly)
{
    tdly *= 12;          // Converts microseconds into loop iterations
    while(tdly--);       // Executes the loop to generate the delay
}