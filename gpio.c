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

///////////////////////////////////////////////////////////////////////
// CMPE2150 - 1251 Standard Interface
///////////////////////////////////////////////////////////////////////

//Start the Clock for the specified pin.
int _GPIO_ClockEnable (GPIO_TypeDef * pPort)
{
  if      (pPort == GPIOA) RCC->IOPENR |= RCC_IOPENR_GPIOAEN;
  else if (pPort == GPIOB) RCC->IOPENR |= RCC_IOPENR_GPIOBEN;
  else if (pPort == GPIOC) RCC->IOPENR |= RCC_IOPENR_GPIOCEN;
  else if (pPort == GPIOD) RCC->IOPENR |= RCC_IOPENR_GPIODEN;
  else if (pPort == GPIOF) RCC->IOPENR |= RCC_IOPENR_GPIOFEN; 
  else return utiError(gpieErrClock, __PRETTY_FUNCTION__,"Port unavailable");
  return SUCCESS;
}

// pin state for output functions
int _GPIO_PinToggle (GPIO_TypeDef * pPort, int PinNumber)
{
  // Validate that the port pin is valid (0-15)
  if (PinNumber < 0 | PinNumber > 15) 
    return utiError(gpieErrPinAction, __PRETTY_FUNCTION__, "Invalid Pin Number");
  
  // Use the ODR register of the provided port to toggle the pin state (XOR operation)
  int mask = OMASK(PinNumber);
  pPort->ODR ^= OMASK(PinNumber);
  // Checking that the pin is configured as an output is NOT required

  return SUCCESS;
}

int _GPIO_PinSet (GPIO_TypeDef * pPort, int PinNumber)
{

  return SUCCESS;
}
int _GPIO_PinClear (GPIO_TypeDef * pPort, int PinNumber)
{

  return SUCCESS;
}

// set the mode of an individual pin, includes mode only Input, Output, AlternateFunction, Analog
int _GPIO_SetPinMode (GPIO_TypeDef * pPort, int pin, _GPIO_PinMode mode)
{
  //Ensure that the Port Clock is up
  if (_GPIO_ClockEnable(pPort)) //An error will return non-zero.
    return utiError(gpieErrPinMode, __PRETTY_FUNCTION__, "Failed to start port clock.");
  //Clear the mode bits
  pPort->MODER &= ~(0b11u << (2 * pin)); //MODER fields are 2 bits
  //Insert the 2-bit pattern encoded in my mode enum
  pPort->MODER |= mode << (2 * pin);
  
  return SUCCESS;
}

// get the state of the specified pin (0 == clear, !0 == set)
// from IDR (IDR is read only, assumes input pin)
int _GPIO_GetPinIState (GPIO_TypeDef * pPort, int pin)
{
  return (pPort->IDR & OMASK(pin)) >> pin;
}

// get the state of the specified pin (0 == clear, !0 == set)
// from ODR (ODR is R/W, assumes buffered output state)
int _GPIO_GetPinOState (GPIO_TypeDef * pPort, int pin)
{
  return (pPort->ODR & OMASK(pin)) >> pin;
}


///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////

/** Externs declared in header **/
const gpiPin gpiUserLed = {GPIOC, 6};

/** Function Definitions, as promised in the header **/

//Takes a gpioPin and initializes it as output using defaults
//Super-basic version
int gpiInitOut(gpiPin * gp)
{

  return SUCCESS;
}

//Take a gpioPin and do something to it
int gpiDo(gpiPin * gp, gpiAction act)
{
  
  return SUCCESS;
}