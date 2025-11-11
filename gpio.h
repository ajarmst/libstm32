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
#include "systick.h" //For waveform server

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

/** Constants **/
#define gpiWFBUFFSIZE 256 //Max number of segments of a waveform
#define gpiWFSLOTS 10 //Number of discrete waveform slots for server
#define gpiszSOS "-_-_-_---_---_---_-_-_-_______" //Waveform: Morse SOS

/** Type Definitions **/

//I pretty much always need an enumeration for error handling
typedef enum
{
  gpieSuccess = 0,
  gpieErrClock = -2,
  gpieErrPinMode = -3,
  gpieErrPinAction = -4,
  gpieErrInvalidArguments = -5,
  gpieErrNoSlotsAvailable = -6,
  gpieErrNoWaveformServer = -7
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
  gpieInput = 0b00u,              // digital input
  gpieOutput = 0b01u,             // digital output
  gpieAlternate = 0b10u,  // alternate function (peripheral use)
  gpieAnalog = 0b11u // default   // analog input (default, unmapped)
} gpiMode;

typedef enum 
{
  gpieNoPull = 0b00u,//Usual default, but some ports different (PA11 is reserved)
  gpiePullUp = 0b01u, 
  gpiePullDown = 0b10u,
  gpieReserved = 0b11u
} gpiPull;

typedef enum
{
  gpiePushPull = 0b0u, //Default
  gpieOpenDrain = 0b1u
} gpiOutputType;

typedef enum
{
  gpieVeryLow = 0b00u, //Usual default, but some ports different (PA11 is very high)
  gpieMedium = 0b01u,
  gpieHigh = 0b10u,
  gpieVeryHigh = 0b11u
} gpiOutputSpeed;

//I'll also use an enumeration for what to do with an output pin
typedef enum
{
  gpieClear = 0b00u,
  gpieSet = 0b01u,
  gpieToggle = 0b10u,
  gpieNop = 0b11u
} gpiAction;

typedef enum
{
  gpieAF0 = 0b0000,
  gpieAF1 = 0b0001,
  gpieAF2 = 0b0010,
  gpieAF3 = 0b0011,
  gpieAF4 = 0b0100,
  gpieAF5 = 0b0101,
  gpieAF6 = 0b0110,
  gpieAF7 = 0b0111
} gpiAltFunc;

//One waveform, served asyncronously using systick.
typedef struct
{
  gpiPin pin; //Which pin
  int period; //Scale - 1 means one systick count per element
  int index; //where is it on its waveform (which character is next?)
  char szWave[gpiWFBUFFSIZE]; //elements: _ is low, anything (but 0) is high
} gpiWaveform;

/** Global variables (even constants) defined in the .c file **/
//TODO: Should this be ported over to a NUCLEO board specific header?
extern gpiPin gpiUserLed;

//Keep track of which systick server slot the waveform server is occupying
//initialized to -1, it's also an indicator if waveforms is running.
extern int gpigWaveformSystickSlot;

//Set of waveforms that can be served.
extern gpiWaveform gpigWaveforms[gpiWFSLOTS];
  
/** Function Declarations **/

int gpiStartClock(gpiPin gp);
 
//Takes a gpioPin and initializes it 
gpiPin gpiInit(gpiPin gp, gpiMode mode, gpiPull pudn, gpiOutputSpeed spd, 
    gpiOutputType otyp, gpiAltFunc altFunc);
//Some shorthand versions of init to use defaults
#define gpiINPUT(gp) gpiInit(gp, gpieInput, gpieNoPull, gpieVeryLow, gpiePushPull, 0)
#define gpiOUTPUT(gp) gpiInit(gp, gpieOutput, gpieNoPull, gpieVeryLow, gpiePushPull, 0)
#define gpiDRAIN(gp) gpiInit(gp, gpieOutput, gpieNoPull, gpieVeryLow, gpieOpenDrain, 0)
#define gpiALTERNATE(gp,alt) gpiInit(gp, gpieAlternate, gpieNoPull, gpieVeryLow, gpiePushPull, alt)

//Take a gpioPin and do something to it, return new pin value
int gpiDo(gpiPin gp, gpiAction act);

//Find out the current state of a pin (input or output)
int gpiRead(gpiPin gp);

//Iterate through a string, one character per call, and set a pin according to the character 
//(_ is low -,=,^ are all high).
//Every time you call this, it will do the index aracter's state (high or low), then wrap
//returns the next index value.  Should automatically wrap to first if you pass the null back
//Call this inside a timed loop to generate a waveform that can change state each tick
//DOES NOT INITIALIZE PORT
int gpiWaveformStep(int index, gpiPin gp, char const * const szWave);

//Initialize the waveform server by registering it with my systick server
//period is integral number of systick ticks per wave tick, typically 1 
//(or a wave tick per 1 systick).  Waveform event rate is a multiple of systick
int gpiWaveformInit(uint period);

//Add a waveform to the server
int gpiRegisterWaveform(gpiPin gp, uint period, char const * szWave);

//My systick service, added to the systick server with freq 1.
int gpiWaveformServer(int val);

#endif