#ifndef CLOCKH
#define CLOCKH

#include <util.h>

///////////////////////////////////////////////////////////////////////
// CMPE2150 - 1251 Standard Interface
///////////////////////////////////////////////////////////////////////

void _CLOCK_PLL_To_64 (void);
void _CLOCK_PLL_To_40 (void);

///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////

/** Constants **/

/** Type Definitions **/

typedef enum
{
  clksNone = 0,
  clksLSI,
  clksLSE,
  clksHSI,
  clksPLL,
}clkSource;

//A structure that allows me to encode a particular PLL configuration
//this allows me to predefine some standard speeds, but also generate
//a detailed map in code.
//Allocated with bitfield decorations in case my compiler
//Can trim out some of the flab.
typedef struct
{
  uint sysCoreClock; // The actual core speed associated with this setting in Hz.
  clkSource sysSource; // The primary system clock source for this setting
  uint sysDiv; // General divider for that source, if relevant (i.e. HSI divider)
  clkSource mcoSource; // The source that should be directed to the MCO pin
  uint M; // M PLL VOC Divisor (value, not corresponding bit pattern)
  uint N; // N PLL VOC Multiplier
  uint P; // PLLPCLK Divisor
  uint Q; // PLLQCLK Divisor
  uint R; // PLLRCLK Divisor
  uint vRange; // Voltage Range (1 or 2) for voltage scaling
  uint mLatency; // Latency Cycles for Flash Memory
}clkSetting;

//Settings to be specified in a Nucleo header, PLL settings appropriate for various regimes
//some might be the same for some hardware.  (Like not having two low power settings).
extern clkSetting clkFast; //Fast, resource heavy
extern clkSetting clkBalanced; //Normal usage, quickish but not pushing the limits.
extern clkSetting clkEfficient; //Slow, minimal resources, for STM32, probably the defaults. 
extern clkSetting clkLowPower; //Designed for especially low power needs, lower than normal boot default.
extern clkSetting clkUltraLowPower; //Absolute minimums

//Some standard settings categorized by system speed.
extern clkSetting clk10kHz;
extern clkSetting clk100KHz;
extern clkSetting clk1MHz;
extern clkSetting clk4MHz;
extern clkSetting clk8Mhz;
extern clkSetting clk10Mhz;
extern clkSetting clk12Mhz;
extern clkSetting clk16Mhz;
extern clkSetting clk24MHz;
extern clkSetting clk32Mhz;
extern clkSetting clk36Mhz;
extern clkSetting clk40Mhz;
extern clkSetting clk64Mhz;

//Int return values representing error codes
typedef enum
{
  clkrSuccess = 0,
}clkRetVal;

int clkInit(clkSetting set);
int clkSetVOC(uint rng); //Set voltage range
int clkSetLatency(uint lat); //Set FLASH latency cycles

#endif
