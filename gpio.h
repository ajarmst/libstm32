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

#include <stm32g0xx.h>
#include "util.h"

///////////////////////////////////////////////////////////////////////
// CMPE2150 - 1251 Standard Interface
///////////////////////////////////////////////////////////////////////

//Something defined in the board/chip libraries I include in main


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

/** Constants **/

/** Type Definitions **/

//I pretty much always need an enumeration for error handling
typedef enum
{
  gpirSuccess = 0,
  gpirFailure = -1, //Generic or unknown failure
  gpirErrClock = -2,
  gpirErrPinMode = -3,
  gpirErrPinAction = -4,
  gpirErrInvalidArguments = -5,
  gpirErrNoSlotsAvailable = -6,
  gpirErrNoWaveformServer = -7
} gpiRetVal;


//Let's create a type that encapsulates both a port and a pin
typedef struct
  {
    GPIO_TypeDef* Port;
    uint Pin;
  } gpiPin;

//An enumeration for port modes
typedef enum
{
  gpimInput = 0b00u,              // digital input
  gpimOutput = 0b01u,             // digital output
  gpimAlternate = 0b10u,  // alternate function (peripheral use)
  gpimAnalog = 0b11u // default   // analog input (default, unmapped)
} gpiMode;

typedef enum 
{
  gpipNoPull = 0b00u,//Usual default, but some ports different (PA11 is reserved)
  gpipPullUp = 0b01u, 
  gpipPullDown = 0b10u,
  gpipReserved = 0b11u
} gpiPull;

typedef enum
{
  gpioPushPull = 0b0u, //Default
  gpioOpenDrain = 0b1u
} gpiOutputType;

typedef enum
{
  gpisVeryLow = 0b00u, //Usual default, but some ports different (PA11 is very high)
  gpisMedium = 0b01u,
  gpisHigh = 0b10u,
  gpisVeryHigh = 0b11u
} gpiOutputSpeed;

//I'll also use an enumeration for what to do with an output pin
typedef enum
{
  gpiaClear = 0b00u,
  gpiaSet = 0b01u,
  gpiaToggle = 0b10u,
  gpiaNOP = 0b11u
} gpiAction;

typedef enum
{
  gpiAF0 = 0b0000,
  gpiAF1 = 0b0001,
  gpiAF2 = 0b0010,
  gpiAF3 = 0b0011,
  gpiAF4 = 0b0100,
  gpiAF5 = 0b0101,
  gpiAF6 = 0b0110,
  gpiAF7 = 0b0111
} gpiAltFunc;

/** Global variables (even constants) defined in the .c file **/
/** Externs defined in implementation or in hardware header **/
//TODO: Consider moving these to appropriate Nucleo headers
extern gpiPin gpiUserLed; //See relevant board header
extern gpiPin gpiUserBtn; //See relevant board header
extern gpiPin gpiWatchDogPin; //Pin for GPIO Watchdog  (board)
  
/** Function Declarations **/

int gpiStartClock(gpiPin gp);
 
//Takes a gpioPin and initializes it 
gpiPin gpiInit(gpiPin gp, gpiMode mode, gpiPull pudn, gpiOutputSpeed spd, 
    gpiOutputType otyp, gpiAltFunc altFunc);
//Some shorthand versions of init to use defaults
#define gpiINPUT(port,pin) gpiInit((gpiPin){(port),(pin)}, gpimInput, gpipNoPull, gpisVeryLow, gpioPushPull, 0)
#define gpiOUTPUT(port,pin) gpiInit((gpiPin){(port),(pin)}, gpimOutput, gpipNoPull, gpisVeryLow, gpioPushPull, 0)
#define gpiDRAIN(port,pin) gpiInit((gpiPin){(port),(pin)}, gpimOutput, gpipNoPull, gpisVeryLow, gpioOpenDrain, 0)
#define gpiALTERNATE(port,pin,alt) gpiInit((gpiPin){(port),(pin)}, gpimAlternate, gpipNoPull, gpisVeryLow, gpioPushPull, alt)

//Take a gpioPin and do something to it, return new pin value
int gpiDo(gpiPin gp, gpiAction act);

//Some shorthand versions of Do
#define gpiSET(gp) gpiDo((gp),gpiaSet)
#define gpiCLEAR(gp) gpiDo((gp),gpiaClear)
#define gpiTOGGLE(gp) gpiDo((gp),gpiaToggle)

//Find out the current state of a pin (input or output)
int gpiRead(gpiPin gp);

//Don't really need this, just added for symmetry with macros above.
#define gpiREAD(gp) gpiRead((gp))

#endif