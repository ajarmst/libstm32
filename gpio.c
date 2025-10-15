// LIBNAME Library Implementation (Template Version 1.0)
//
// AUTHOR
//
//
// implementation specific details are included here
// assumptions, configurations, pin connections, etc..
//
// < other details (history) are maintained in the header >
//
///////////////////////////////////////////////////////////////////////

// always include your own header
#include "gpio.h"
#include "util.h"
#include <stdio.h> 


///////////////////////////////////////////////////////////////////////
// CMPE2150 - 1251 Standard Interface
///////////////////////////////////////////////////////////////////////

//Start the Clock for the specified pin.
int _GPIO_ClockEnable (GPIO_TypeDef * pPort)
{

   return SUCCESS;
}

// pin state for output functions
int _GPIO_PinToggle (GPIO_TypeDef * pPort, int PinNumber)
{
  // Validate that the port pin is valid (0-15)

  if (PinNumber < 0 | PinNumber > 15) 
  {
    printf("_GPIO_PinToggle: Error - Invalid Pin Number");
  }

  // Use the ODR register of the provided port to toggle the pin state (XOR operation)
  //pPort->ODR
  // Checking that the pin is configured as an output is NOT required


  return 0;
}

int _GPIO_PinSet (GPIO_TypeDef * pPort, int PinNumber)
{

  return 0;
}
int _GPIO_PinClear (GPIO_TypeDef * pPort, int PinNumber)
{

  return 0;
}

// set the mode of an individual pin, includes mode only Input, Output, AlternateFunction, Analog
int _GPIO_SetPinMode (GPIO_TypeDef * pPort, int PinNumber, _GPIO_PinMode mode)
{

  return 0;
}

// get the state of the specified pin (0 == clear, !0 == set)
// from IDR (IDR is read only, assumes input pin)
int _GPIO_GetPinIState (GPIO_TypeDef * pPort, int PinNumber)
{
  return 0;
}

// get the state of the specified pin (0 == clear, !0 == set)
// from ODR (ODR is R/W, assumes buffered output state)
int _GPIO_GetPinOState (GPIO_TypeDef * pPort, int PinNumber)
{
  return 0;
}


///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////

/** Externs declared in header **/
const gpiPin gpiUserLed = {GPIOC, 6};

/** Function Definitions, as promised in the header **/

//Takes a gpioPin and initializes it as output using defaults
int gpiInitOut(gpiPin * gp)
{

  return 0;
}

//Take a gpioPin and do something to it
int gpiDo(gpiPin * gp, gpiAction act)
{
  
  return 0;
}