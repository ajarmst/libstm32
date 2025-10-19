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
  else return utiError(gpieErrClock, __PRETTY_FUNCTION__, "Port unavailable", utieHang);
  return SUCCESS;
}

// pin state for output functions
int _GPIO_PinToggle (GPIO_TypeDef * pPort, int PinNumber)
{
  // Validate that the port pin is valid (0-15)
  if (PinNumber < 0 | PinNumber > 15) 
    return utiError(gpieErrPinAction, __PRETTY_FUNCTION__, "Invalid Pin Number", utieHang);
  
  // Use the ODR register of the provided port to toggle the pin state (XOR operation)
  int mask = OMASK(PinNumber);
  pPort->ODR ^= OMASK(PinNumber);
  // Checking that the pin is configured as an output is NOT required

  return SUCCESS;
}

int _GPIO_PinSet (GPIO_TypeDef * pPort, int PinNumber)
{
  // Validate that the port pin is valid (0-15)
  if (PinNumber < 0 | PinNumber > 15) 
    return utiError(gpieErrPinAction, __PRETTY_FUNCTION__, "Invalid Pin Number", utieHang);
  
  // Use the BSRR register of the provided port to set the pin
  pPort->BSRR |= OMASK(PinNumber);
  // Checking that the pin is configured as an output is NOT required

  return SUCCESS;
}

int _GPIO_PinClear (GPIO_TypeDef * pPort, int PinNumber)
{
  // Validate that the port pin is valid (0-15)
  if (PinNumber < 0 | PinNumber > 15) 
    return utiError(gpieErrPinAction, __PRETTY_FUNCTION__, "Invalid Pin Number", utieHang);
  
  // Use the BSRR register of the provided port to clear the pin
  pPort->BRR |= OMASK(PinNumber); //To avoid the pPort->BSRR |= OMASK(PinNumber + 16)
  // Checking that the pin is configured as an output is NOT required
  return SUCCESS;
}

// set the mode of an individual pin, includes mode only Input, Output, AlternateFunction, Analog
int _GPIO_SetPinMode (GPIO_TypeDef * pPort, int PinNumber, _GPIO_PinMode mode)
{
  //Ensure that the Port Clock is up
  if (_GPIO_ClockEnable(pPort)) //An error will return non-zero.
    return utiError(gpieErrPinMode, __PRETTY_FUNCTION__, "Failed to start port clock.", utieHang);
  //Clear the mode bits
  pPort->MODER &= ~(0b11u << (2 * PinNumber)); //MODER fields are 2 bits
  //Insert the 2-bit pattern encoded in my mode enum
  pPort->MODER |= mode << (2 * PinNumber);
  return SUCCESS;
}

int _GPIO_SetPinAlternateFunction(GPIO_TypeDef * pPort, unsigned int PinNumber, unsigned int FunctionNumber)
{
  //enforce that the pin number is valid (0-15)
  if (PinNumber < 0 | PinNumber > 15) 
    return utiError(gpieErrPinMode, __PRETTY_FUNCTION__, "Invalid Pin Number", utieHang);
  //enforce that the alternate function number is valid (0-7)
  if (FunctionNumber < 0 | FunctionNumber > 7) 
    return utiError(gpieErrPinMode, __PRETTY_FUNCTION__, "Invalid Function Number", utieHang);
  //power up the port clock for the desired port (optional (could be managed by caller))
  _GPIO_ClockEnable(pPort);
  //set the AFR register for the desired alternate function
  if (PinNumber > 7) // Use High Register
  {
    //Clear my three bits. Note Pin 8 is offset 0, hence the -8
    pPort->AFR[1] &= ~(0b111 << (PinNumber - 8)*3); //3-bit fields
    //Write my desired Function number
    pPort->AFR[1] |= FunctionNumber << (PinNumber - 8)*3;
  }
  else //Low register. Tiny bit easier.
  {
    //Clear my three bits.
    pPort->AFR[0] &= ~(0b111 << PinNumber*3); //3-bit fields
    //Write my desired Function number
    pPort->AFR[0] |= FunctionNumber << PinNumber*3;
  }
  return SUCCESS;
}

// get the state of the specified pin (0 == clear, !0 == set)
// from IDR (IDR is read only, assumes input pin)
int _GPIO_GetPinIState (GPIO_TypeDef * pPort, int PinNumber)
{
  return (pPort->IDR & OMASK(PinNumber)) >> PinNumber;
}

// get the state of the specified pin (0 == clear, !0 == set)
// from ODR (ODR is R/W, assumes buffered output state)
int _GPIO_GetPinOState (GPIO_TypeDef * pPort, int PinNumber)
{
  return (pPort->ODR & OMASK(PinNumber)) >> PinNumber;
}


///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////

/** Externs declared in header **/
//TODO: This is NUCLEO32-G031K8 specific. Add headers for NUCLEO devices?
const gpiPin gpiUserLed = {GPIOC, 6};

/** Function Definitions, as promised in the header **/

int gpiStartClock(GPIO_TypeDef* pPort);
 
//Takes a gpioPin and initializes it 
gpiPin gpiInit(gpiPin gp, gpiMode mode, gpiPull pudn, gpiSpeed spd, 
    gpiOutputType otyp)
{
  return gp;
}

gpiPin gpiAltInit(gpiPin gp, int altFunction)
{
  return gp;
}

//Take a gpioPin and do something to it
int gpiDo(gpiPin * gp, gpiAction act)
{
  return SUCCESS;
}

int gpiRead(gpiPin * gp)
{
  return SUCCESS;
}