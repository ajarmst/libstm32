// LIBNAME Library Header (Template Version 1.0)
//
// <library description here>
//
// AUTHOR
//
// Version History
// Created September CREATED_DATE, CREATE NOTES
// 
///////////////////////////////////////////////////////////////////////

#ifndef GPIOH
#define GPIOH

#include <stm32g031xx.h>
#include "util.h"


///////////////////////////////////////////////////////////////////////
// CMPE2150 - 1251 Standard Interface
///////////////////////////////////////////////////////////////////////

// Pin Modes
typedef enum
{
  _GPIO_PinMode_Input = 0x00,              // digital input
  _GPIO_PinMode_Output = 0x01,             // digital output
  _GPIO_PinMode_AlternateFunction = 0x02,  // alternate function (peripheral use)
  _GPIO_PinMode_Analog = 0x03 // default   // analog input (default, unmapped)
} _GPIO_PinMode;

//Start the Clock for the specified pin.
int _GPIO_ClockEnable (GPIO_TypeDef * pPort);

// set the mode of an individual pin, includes mode only Input, Output, AlternateFunction, Analog
int _GPIO_SetPinMode (GPIO_TypeDef * pPort, int PinNumber, _GPIO_PinMode mode);

// Set up a pin for an alternate mode (uses above)
int _GPIO_SetPinAlternateFunction(GPIO_TypeDef * pPort, unsigned int PinNumber, 
                                    unsigned int FunctionNumber);
// pin state for output functions
int _GPIO_PinToggle (GPIO_TypeDef * pPort, int PinNumber);
int _GPIO_PinSet (GPIO_TypeDef * pPort, int PinNumber);
int _GPIO_PinClear (GPIO_TypeDef * pPort, int PinNumber);

// get the state of the specified pin (0 == clear, !0 == set)
// from IDR (IDR is read only, assumes input pin)
int _GPIO_GetPinIState (GPIO_TypeDef * pPort, int PinNumber);

// get the state of the specified pin (0 == clear, !0 == set)
// from ODR (ODR is R/W, assumes buffered output state)
int _GPIO_GetPinOState (GPIO_TypeDef * pPort, int PinNumber);


///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////

/** Type Definitions **/

//I pretty much always need an enumeration for error handling
typedef enum
{
  gpieErrClock = -2,
  gpieErrPinMode = -3,
  gpieErrPinAction = -4
} gpiError;


//Let's create a type that encapsulates both a port and a pin
typedef struct
  {
    GPIO_TypeDef* Port;
    uint Pin;
  } gpiPin;

//An enumeration for port modes
typedef enum
{
  gpieInput = 0b00,              // digital input
  gpieOutput = 0b01,             // digital output
  gpieAlternate = 0b10,  // alternate function (peripheral use)
  gpieAnalog = 0b11 // default   // analog input (default, unmapped)
} gpiMode;

typedef enum
{
  gpiePushPull,
  gpieOpenDrain
} gpiOutputType;

typedef enum 
{
  gpiePullUp,
  gpiePullDown
} gpiPull;

typedef enum
{
  gpieLow,
  gpieMedium,
  gpieHigh,
  gpieVeryHigh
} gpiSpeed;

//I'll also use an enumeration for what to do with an output pin
typedef enum
{
  gpieClear,
  gpieSet,
  gpieToggle,
  gpieNop
} gpiAction;


/** Global variables (even constants) defined in the .c file **/
//TODO: Should this be ported over to a NUCLEO board specific header?
extern const gpiPin gpiUserLed;
  
/** Function Declarations **/

int gpiStartClock(GPIO_TypeDef* pPort);
 
//Takes a gpioPin and initializes it 
gpiPin gpiInit(gpiPin gp, gpiMode mode, gpiPull pudn, gpiSpeed spd, 
    gpiOutputType otyp);

gpiPin gpiAltInit(gpiPin gp, int altFunction);

//Take a gpioPin and do something to it
int gpiDo(gpiPin * gp, gpiAction act);

int gpiRead(gpiPin * gp);

#endif