#include <LPC21xx.h>       // Header file for LPC2148 registers
#include "adcpro.h"        // ADC function declarations
#include "delay.h"         // Delay function declarations
#include "lcdpro.h"        // LCD function declarations

// Clock definitions
#define FOSC 12000000      // External crystal frequency = 12 MHz
#define CCLK (FOSC*5)      // CPU clock = 60 MHz
#define PCLK (CCLK/4)      // Peripheral clock = 15 MHz
#define ADC_CLK 3000000    // Required ADC clock = 3 MHz

// Calculate ADC clock divider
#define CLK_DIV ((PCLK/ADC_CLK)-1)

// Definitions for ADCR register
#define CLK_DIV_BITS_START 8   // CLKDIV field starts from bit 8
#define PDN_BIT 21              // Power-down bit position
#define ADC_CONV_START_BIT 24   // START field starts from bit 24

// Definitions for ADGDR register
#define DIGITAL_RESULT_BITS_START 6 // ADC result starts from bit 6
#define DONE_BIT 31                  // Conversion completion bit

// Soil moisture calibration values
#define SOIL_DRY_RAW 800    // ADC value representing dry soil
#define SOIL_WET_RAW 300    // ADC value representing wet soil

// Global variables
// float temp;              // Temporary floating-point variable (not used)
float temp;                 // Stores intermediate soil moisture calculation
int moist;                  // Integer variable for moisture (not used)

// ADC Initialization Function
void adc_init(void)
{
    // Configure P0.28 as AD0.1 and P0.29 as AD0.2
    // PINSEL1 controls the functions of Port 0 pins
    // Function 01 selects ADC functionality
    PINSEL1 &= ~((3<<24)|(3<<26));

    // Select ADC function for P0.28 and P0.29
    PINSEL1 |= ((1<<24)|(1<<26));

    // Configure ADC clock divider and enable ADC power
    // CLKDIV selects ADC clock frequency
    // PDN = 1 enables the ADC
    ADCR |= ((CLK_DIV<<CLK_DIV_BITS_START)|(1<<PDN_BIT));
}

// ADC Reading Function
void adc_read(u32 channel, u32 *dval, float *eAR)
{
    // Clear previous channel selection and START bits
    ADCR &= (0xffffff00);

    // Select the required ADC channel
    // Set START bits to 001 to begin conversion immediately
    // For channel 1: AD0.1
    // For channel 2: AD0.2
    ADCR |= (1<<ADC_CONV_START_BIT)|(1<<channel);

    // Small delay to allow ADC sampling
    delay_us(3);

    // Wait until ADC conversion is completed
    // DONE bit becomes 1 when conversion is complete
    while(((ADDR>>DONE_BIT)&1)==0);

    // Stop ADC conversion
    ADCR &= ~(1<<ADC_CONV_START_BIT);

    // Extract 10-bit digital ADC result
    // ADC result is available from bits 15:6
    // Mask with 1023 to get values from 0 to 1023
    *dval = ((ADDR>>DIGITAL_RESULT_BITS_START)&1023);

    // Convert digital ADC value into equivalent voltage
    // Formula: Voltage = (Digital value * Reference voltage) / 1023
    *eAR = ((*dval)*(3.3/1023));
}

// Soil Moisture Percentage Function
void soil_moisture_percent(float *sper)
{
    s8 temp = 0;       // Temporary variable to store moisture percentage
    u32 dval;          // Stores the digital ADC value
    float eAR;         // Stores the equivalent analog voltage

    // Read soil moisture sensor through ADC channel 1 (AD0.1)
    adc_read(1, &dval, &eAR);

    // Convert sensor voltage into soil moisture percentage
    // 3.18V represents the dry calibration endpoint
    // 1.00V represents the wet calibration endpoint
    // Output range is approximately 10% to 100%
    temp = 10.0f + (((3.18f-eAR)*90.0f)/(3.18f-1.00f));

    // If moisture is below 0, make it 0
    temp = (temp<0)?0:temp;

    // If moisture is above 100, make it 100
    temp = (temp>100)?100:temp;

    // Return calculated moisture percentage through pointer
    *sper = temp;
}

// Temperature Measurement Function
void temperature_celsius(float *tdegc)
{
    u32 dval;       // Stores digital ADC value
    float eAR;      // Stores equivalent voltage

    // Read temperature sensor through ADC channel 2 (AD0.2)
    adc_read(2, &dval, &eAR);

    // LM35 temperature conversion
    // LM35 output = 10mV per degree Celsius
    // Temperature = Voltage * 100
    *tdegc = eAR * 100;
}