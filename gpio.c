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
