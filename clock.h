#ifndef CLOCKH
#define CLOCKH

#include "util.h"

///////////////////////////////////////////////////////////////////////
// CMPE2150 - 1251 Standard Interface
///////////////////////////////////////////////////////////////////////

void _CLOCK_PLL_To_64 (void);
void _CLOCK_PLL_To_40 (void);

///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////

/** Constants (Ordinarily defined in HW-Specific headers and implementations. **/
extern const long clkLIMITSYSCORE; //Max speed for system core clock
extern const long clkLIMITLOWVOLT; //Highest speed at VOS 2
extern const long clkLIMITVOS1WS0; //Highest speed: VOS 1 for 0 Wait States
extern const long clkLIMITVOS1WS1; //Highest speed: VOS 1 for 1 Wait States
extern const long clkLIMITVOS1WS2; //Highest speed: VOS 1 for 2 Wait States
extern const long clkLIMITVOS2WS0; //Highest speed: VOS 2 for 0 Wait States
extern const long clkLIMITVOS2WS1; //Highest speed: VOS 2 for 1 Wait States
extern const long clkLIMITVOS2WS2; //Highest speed: VOS 2 for 2 Wait States (not allowed)

//Min and max for M, N, P, Q, and R constants in PLL System
extern const uint clkMINPLLM;
extern const uint clkMAXPLLM;
extern const uint clkMINPLLN;
extern const uint clkMAXPLLN;
extern const uint clkMINPLLP;
extern const uint clkMAXPLLP;
extern const uint clkMINPLLQ;
extern const uint clkMAXPLLQ;
extern const uint clkMINPLLR;
extern const uint clkMAXPLLR;

/** Type Definitions **/

//Int return values representing error codes
typedef enum clkRetVal
{
  clkrSuccess = 0,
  clkrFailure = -1, //Generic or unknown failure
  clkrInvalidArgument = -2,
  clkrLimitViolation = -3,
  clkrUnsupported = -4,
  clkrNotImplemented = -5
}clkRetVal;

//A relatively complete list of potential clock sources
//The first 6 (well, 5, clksNone is special) are the only
//ones valid as system clock source, so identified at top.
//Values selected from the SW[2:0] field in RCC_CFGR (see
//5.4.3).  Values are one greater than actual to preserve 
//0 for "no action".  Value-1 is the value for the register.
typedef enum
{
  clksNone = 0, //Not really a clock
  clksHSISYS = 1, //Secondary, available for sysclock
  clksHSE = 2, //?? Not sure. Appears to be a valid choice for sysclock
  clksPLLR = 3, //Secondary, available for sysclock
  clksLSI = 4, //Primary, available for sysclock
  clksLSE = 5, //Primary, available for sysclock
  clksHSI16, //Primary, but not available for as sysclock. Use HSISYS
  clksSysClk,
  clksHSI48,
  clksPLLQ,
  clksPLLP,
  clksRTC,
  clksRTCWAKEUP
}clkSource;

#define clkMAXCOREENUM clksLSE //Any later enum not valid for core clock 

//Bit flags indicating which PLL channels to enable
typedef enum
{
  clkePLLNone = 0,
  clkePLLP    = 1,
  clkePLLQ    = 2,
  clkePLLR    = 4,
  clkePLLPQ   = clkePLLP | clkePLLQ,
  clkePLLQR   = clkePLLR | clkePLLQ,
  cklePLLPR   = clkePLLP | clkePLLR,
  cklePLLPQR  = clkePLLP | clkePLLQ | clkePLLR
} clkPLLEnable;

//Enumeration for Voltage Range
//these values selected because they are written to register.
typedef enum
{
  clkvHigh = 1,
  clkvLow = 2
} clkVoltageRange;

//A structure that allows me to encode a particular PLL configuration
//this allows me to predefine some standard speeds, but also generate
//a detailed map in code.
typedef struct clkPLLSetting
{ //A source of NONE means ignore this setting.
  clkSource source; //Where to get the VOC input. None means ignore this setting.
  byte M; // M PLL VOC Divisor
  byte N; // N PLL VOC Multiplier
  byte P; // PLLPCLK Divisor
  byte Q; // PLLQCLK Divisor
  byte R; // PLLRCLK Divisor
  clkPLLEnable enable; //Bit flags for which (P,Q,R) channels to enable
}clkPLLSetting;

//A structure for flash settings, often needing adjustment for clock changes
typedef struct clkFlashSetting
{
  byte waitStates:2; //Wait states (extra 1, 2,...) cycles
  byte cache:1; //Turn on instruction and/or data cache? (boolean)
  byte preFetch:1; //Turn on instruction prefetch? (boolean)
}clkFlashSetting;

//A whole set of settings for a clock configuration.
typedef struct clkSetting
{
  uint sysCoreClock; // The actual core speed associated with this setting in Hz. O means disabled.
  clkVoltageRange vRange; // Voltage Range (1 or 2) for voltage scaling
  clkFlashSetting flashConfig; // Latency Cycles etc. for Flash Memory
  clkSource sysSource; // The primary system clock source for this setting (clksNone is don't change)
  byte sysDiv; // General divider for that source, if relevant (i.e. HSI divider)
  clkPLLSetting pllConfig; //PLL Configuration 
  clkSource mcoSource; // The source that should be directed to the MCO pin (clksNone is disable)
  byte mcoDiv; // General divider for that source on the MCO (if relevant)
}clkSetting;

//Settings to be specified in a Nucleo header, PLL settings appropriate for various regimes
//some might be the same for some hardware.  (Like not having two low power settings).

//Some standard settings categorized by system speed.
//Defined in board header (e.g. nucleog0**.h)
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
//These ones would be overclocking on the g0x
extern clkSetting clk80Mhz; //NULL (or impossible?) setting of some sort for the g03
extern clkSetting clk128Mhz; //NULL (or impossible?) setting of some sort for the g03

//Standard settings for particular performance regimes
//Defined in board header (e.g. nucleog0**.h)
extern clkSetting clkFast; //Fast, resource heavy
extern clkSetting clkBalanced; //Normal usage, quickish but not pushing the limits.
extern clkSetting clkEfficient; //Slow, minimal resources, for STM32, probably the defaults. 
extern clkSetting clkLowPower; //Designed for especially low power needs, lower than normal boot default.
extern clkSetting clkUltraLowPower; //Absolute minimums

//This describes a system clock source that will work for any VOC/FLASH (etc.) setting.
//On my stm32g03x, it would be HSISYS: HSI16 divided by 2 (because 8 MHz and lower supports any VOS/FLASH)
//Defined in board header (e.g. nucleog0**.h)
extern clkSource clkSafeClock; //Source to be used when in "safe to change" mode.
extern clkSource clkSafeSource; //Source it will be derived from
extern uint32_t clkSafeDivider; //Divider for that source

int clkInit(clkSetting set); //Initiallize the system clock system to a setting
int clkSetSysClock(clkSource src); //Set the system clock source
//Set the clock clk, from source src, with divider div
//Div of zero means do not change, clkSource none means do not change, 
// (can be used to simply enable a clock without worrying about changing settings)
int clkSetClock(clkSource clk, uint div);
int clkSetPLL(clkPLLSetting set); //Set up the PLL system
int clkSetMCO(clkSource src, uint div); //Assign MCO source and divider
int clkSetVOS(clkVoltageRange rng); //Set voltage range
int clkSetFlash(clkFlashSetting set); //Set FLASH latency cycles as well as other memory stuff.
#endif
