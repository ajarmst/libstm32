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
  else return utiError(gpirErrClock, CONTEXT, __PRETTY_FUNCTION__, 
    "Port unavailable", utiDfltErrHandler);
  return gpirSuccess;
}

// pin state for output functions
int _GPIO_PinToggle (GPIO_TypeDef * pPort, int PinNumber)
{
  // Validate that the port pin is valid (0-15)
  if (PinNumber < 0 | PinNumber > 15) 
    return utiError(gpirErrPinAction, CONTEXT, __PRETTY_FUNCTION__, 
      "Invalid Pin Number", utiDfltErrHandler);
  
  // Use the ODR register of the provided port to toggle the pin state (XOR operation)
  pPort->ODR ^= OMASK(PinNumber);
  // Checking that the pin is configured as an output is NOT required

  return gpirSuccess;
}

int _GPIO_PinSet (GPIO_TypeDef * pPort, int PinNumber)
{
  // Validate that the port pin is valid (0-15)
  if (PinNumber < 0 | PinNumber > 15) 
    return utiError(gpirErrPinAction, CONTEXT, __PRETTY_FUNCTION__, 
      "Invalid Pin Number", utiDfltErrHandler);
  
  // Use the BSRR register of the provided port to set the pin
  pPort->BSRR |= OMASK(PinNumber);
  // Checking that the pin is configured as an output is NOT required

  return gpirSuccess;
}

int _GPIO_PinClear (GPIO_TypeDef * pPort, int PinNumber)
{
  // Validate that the port pin is valid (0-15)
  if (PinNumber < 0 | PinNumber > 15) 
    return utiError(gpirErrPinAction, CONTEXT, __PRETTY_FUNCTION__, 
      "Invalid Pin Number", utiDfltErrHandler);
  
  // Use the BSRR register of the provided port to clear the pin
  pPort->BRR |= OMASK(PinNumber); //To avoid the pPort->BSRR |= OMASK(PinNumber + 16)
  // Checking that the pin is configured as an output is NOT required
  return gpirSuccess;
}

// set the mode of an individual pin, includes mode only Input, Output, AlternateFunction, Analog
int _GPIO_SetPinMode (GPIO_TypeDef * pPort, int PinNumber, _GPIO_PinMode mode)
{
  //Ensure that the Port Clock is up
  if (_GPIO_ClockEnable(pPort)) //An error will return non-zero.
    return utiError(gpirErrPinMode, CONTEXT, __PRETTY_FUNCTION__, 
      "Failed to start port clock.", utiDfltErrHandler);
  //Clear the mode bits
  pPort->MODER &= ~(0b11u << (2 * PinNumber)); //MODER fields are 2 bits
  //Insert the 2-bit pattern encoded in my mode enum
  pPort->MODER |= mode << (2 * PinNumber);
  return gpirSuccess;
}

int _GPIO_SetPinAlternateFunction(GPIO_TypeDef * pPort, unsigned int PinNumber, 
                                    unsigned int FunctionNumber)
{
  //enforce that the pin number is valid (0-15)
  if (PinNumber < 0 | PinNumber > 15) 
    return utiError(gpirErrPinMode, CONTEXT, __PRETTY_FUNCTION__, 
      "Invalid Pin Number", utiDfltErrHandler);
  //enforce that the alternate function number is valid (0-7)
  if (FunctionNumber < 0 | FunctionNumber > 7) 
    return utiError(gpirErrPinMode, CONTEXT, __PRETTY_FUNCTION__, 
      "Invalid Function Number", utiDfltErrHandler);
  //power up the port clock for the desired port (optional (could be managed by caller))
  _GPIO_ClockEnable(pPort);
  //set the AFR register for the desired alternate function
  if (PinNumber > 7) // Use High Register
  {
    //Clear my three bits. Note Pin 8 is offset 0, hence the -8
    pPort->AFR[1] &= ~(0xF << (PinNumber - 8)*4); //4-bit fields
    //Write my desired Function number
    pPort->AFR[1] |= FunctionNumber << (PinNumber - 8)*4;
  }
  else //Low register. Tiny bit easier.
  {
    //Clear my three bits.
    pPort->AFR[0] &= ~(0xF << PinNumber*4); //3-bit fields
    //Write my desired Function number
    pPort->AFR[0] |= FunctionNumber << PinNumber*4;
  }

  //Finally, turn on the pin with the alternate function enabled
  return _GPIO_SetPinMode(pPort, PinNumber, _GPIO_PinMode_AlternateFunction);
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

/** Function Definitions, as promised in the header **/

int gpiStartClock(gpiPin gp)
{
  if      (gp.Port == GPIOA) RCC->IOPENR |= RCC_IOPENR_GPIOAEN;
  else if (gp.Port == GPIOB) RCC->IOPENR |= RCC_IOPENR_GPIOBEN;
  else if (gp.Port == GPIOC) RCC->IOPENR |= RCC_IOPENR_GPIOCEN;
  else if (gp.Port == GPIOD) RCC->IOPENR |= RCC_IOPENR_GPIODEN;
  else if (gp.Port == GPIOF) RCC->IOPENR |= RCC_IOPENR_GPIOFEN; 
  else return utiError(gpirErrClock, CONTEXT, __PRETTY_FUNCTION__, 
      "Port unavailable", utiDfltErrHandler);
  return gpirSuccess;
}
 
//Takes a gpioPin and initializes it 
int gpiInit(gpiPin gp, gpiMode mode, gpiPull pudn, 
  gpiOutputSpeed ospd, gpiOutputType otyp, gpiAltFunc altFunc)
{
  int rv = 0; //For trapping returned errors
  //Trap invalid settings
  if(mode < 0 || mode > gpimAnalog)
    return utiQERROR(gpirErrInvalidArguments, "Invalid Mode");
  if(pudn < 0 || pudn > gpipReserved)
    return utiQERROR(gpirErrInvalidArguments, "Invalid Pull-Up/Down Setting");
  if(ospd < 0 || ospd > gpisVeryHigh)
    return utiQERROR(gpirErrInvalidArguments, "Invalid Speed");
  if(otyp < 0 || otyp > gpioOpenDrain)
    return utiQERROR(gpirErrInvalidArguments, "Invalid Output Type");

  //Bail if my pin isn't valid
  // Validate that the port pin is valid (0-15)
  if (gp.Pin  > 15) 
    return utiQERROR(gpirErrInvalidArguments, "Invalid Pin Number");

   //If alternate function, make sure function number is sane
  if (mode == gpimAlternate &&  (altFunc < 0 | altFunc > 7)) 
      return utiQERROR(gpirErrInvalidArguments,"Invalid Function Number");

  //If we got here, we should be good to start changing stuff
  //Start the clock (not an issue if it's already started).
  rv = gpiStartClock(gp);
  if(rv) return utiQERROR(utirPropagated + rv, "Call to gpiStartClock returned error.");

  // Disconnect digital circuitry while configuring.
  gp.Port->MODER |= OMASK2(gp.Pin);  // 11 = analog

  //Pull-up/Pull-down
  if(mode != gpimAnalog) // Don't use pull-ups/downs in Analog
  {
    gp.Port->PUPDR &= AMASK2(gp.Pin);
    gp.Port->PUPDR |= VMASK2(gp.Pin,pudn);
  }
  else
  {
    gp.Port->PUPDR &= AMASK2(gp.Pin);
    gp.Port->PUPDR |= VMASK2(gp.Pin,gpipNoPull);
  }

  switch (mode)
  {
    case gpimOutput:
      //Set up the output type (push/pull or open drain)
      gp.Port->OTYPER &= AMASK(gp.Pin) ; //MODER fields are 2 bits
      //Insert the 2-bit pattern encoded in my mode enum
      gp.Port->OTYPER |= VMASK(gp.Pin,otyp); 
      //Output Speed
      gp.Port->OSPEEDR &= AMASK2(gp.Pin);
      gp.Port->OSPEEDR |= VMASK2(gp.Pin,ospd);
      break;

    case gpimAlternate:
      //set the AFR register for the desired alternate function
      if (gp.Pin > 7) // Use High Register
      {
        //Clear my three bits. Note Pin 8 is offset 0, hence the -8
        gp.Port->AFR[1] &= AMASK4(gp.Pin-8);
        //Write my desired Function number
        gp.Port->AFR[1] |= VMASK4(gp.Pin-8, altFunc);
      }
      else //Low register. Tiny bit easier.
      {
        //Clear my three bits.
        gp.Port->AFR[0] &= AMASK4(gp.Pin); //3-bit fields
        //Write my desired Function number
        gp.Port->AFR[0] |= VMASK4(gp.Pin, altFunc);
      }

      //Set up the output type (push/pull or open drain)
      gp.Port->OTYPER &= AMASK(gp.Pin) ; //MODER fields are 2 bits
      //Insert the 2-bit pattern encoded in my mode enum
      gp.Port->OTYPER |= VMASK(gp.Pin,otyp); 
      //Output Speed
      gp.Port->OSPEEDR &= AMASK2(gp.Pin);
      gp.Port->OSPEEDR |= VMASK2(gp.Pin,ospd);
      break;
    case gpimInput: //nothing additional needed for this mode
      break;
    case gpimAnalog: //nothing additional needed for this mode
      break;
    default:
      //Just going to decline to keep going without a valid mode
      return utiQERROR(gpirErrInvalidArguments, "Invalid mode.");
  }

  //Finally, apply my mode setting to turn the pin on
  gp.Port->MODER = (gp.Port->MODER & AMASK2(gp.Pin)) | VMASK2(gp.Pin, mode);

  return gpirSuccess;
}

int gpiRead(gpiPin gp)
{
  //So, what type of pin is it? (Mode is a 2 bit field)
  int mode = (gp.Port->MODER & OMASK2(gp.Pin)) >> gp.Pin*2;
  switch (mode)
  {
    case gpimInput: case gpimAlternate: case gpimOutput: //Get from Input data reg
      return (gp.Port->IDR & OMASK(gp.Pin)) >> gp.Pin;
      break;
    default:
      return utiError(gpirErrPinMode, CONTEXT,__PRETTY_FUNCTION__,
        "Attempt to read from a non-digital pin", utiDfltErrHandler);
  }
  return gpirSuccess; //Shouldn't happen.
}

//Take a gpioPin and do something to it
int gpiDo(gpiPin gp, gpiAction act)
{
  //So, what type of pin is it? (Mode is a 2 bit field)
  int mode = (gp.Port->MODER & OMASK2(gp.Pin)) >> gp.Pin*2;
  if(mode != gpimOutput)
    return utiError(gpirErrPinMode, CONTEXT,__PRETTY_FUNCTION__,
        "Attempt to write to a non-digital output pin", utiDfltErrHandler);
  //If I got here, I have an output pin I can manipulate
  switch(act)
  {
    case gpiaClear: //Use BRR register for atomic op
      gp.Port->BRR = OMASK(gp.Pin); //To avoid the pPort->BSRR |= OMASK(PinNumber + 16)
      break;
    case gpiaSet: //Use BSSR register for atomic op
      gp.Port->BSRR = OMASK(gp.Pin);
      break;
    case gpiaToggle: //No atomic op, do it the hard way
      //Toggle the pin in the Output Data Register:
      gp.Port->BSRR = (gp.Port->ODR & OMASK(gp.Pin))
                 ? OMASK(gp.Pin + 16)  // Was high: reset
                 : OMASK(gp.Pin);      // Was low: set
      break;
    case gpiaNOP:
    default: //Do Nothing
      break;
  }
  return gpiRead(gp);
}
