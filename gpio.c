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
#include <ctype.h>
#include <string.h>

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
  else return utiError(gpieErrClock, __PRETTY_FUNCTION__, 
    "Port unavailable", utieErrSOS|utieErrHang);
  return gpieSuccess;
}

// pin state for output functions
int _GPIO_PinToggle (GPIO_TypeDef * pPort, int PinNumber)
{
  // Validate that the port pin is valid (0-15)
  if (PinNumber < 0 | PinNumber > 15) 
    return utiError(gpieErrPinAction, __PRETTY_FUNCTION__, 
      "Invalid Pin Number", utieErrSOS|utieErrHang);
  
  // Use the ODR register of the provided port to toggle the pin state (XOR operation)
  pPort->ODR ^= OMASK(PinNumber);
  // Checking that the pin is configured as an output is NOT required

  return gpieSuccess;
}

int _GPIO_PinSet (GPIO_TypeDef * pPort, int PinNumber)
{
  // Validate that the port pin is valid (0-15)
  if (PinNumber < 0 | PinNumber > 15) 
    return utiError(gpieErrPinAction, __PRETTY_FUNCTION__, 
      "Invalid Pin Number", utieErrSOS|utieErrHang);
  
  // Use the BSRR register of the provided port to set the pin
  pPort->BSRR |= OMASK(PinNumber);
  // Checking that the pin is configured as an output is NOT required

  return gpieSuccess;
}

int _GPIO_PinClear (GPIO_TypeDef * pPort, int PinNumber)
{
  // Validate that the port pin is valid (0-15)
  if (PinNumber < 0 | PinNumber > 15) 
    return utiError(gpieErrPinAction, __PRETTY_FUNCTION__, 
      "Invalid Pin Number", utieErrSOS|utieErrHang);
  
  // Use the BSRR register of the provided port to clear the pin
  pPort->BRR |= OMASK(PinNumber); //To avoid the pPort->BSRR |= OMASK(PinNumber + 16)
  // Checking that the pin is configured as an output is NOT required
  return gpieSuccess;
}

// set the mode of an individual pin, includes mode only Input, Output, AlternateFunction, Analog
int _GPIO_SetPinMode (GPIO_TypeDef * pPort, int PinNumber, _GPIO_PinMode mode)
{
  //Ensure that the Port Clock is up
  if (_GPIO_ClockEnable(pPort)) //An error will return non-zero.
    return utiError(gpieErrPinMode, __PRETTY_FUNCTION__, 
      "Failed to start port clock.", utieErrSOS|utieErrHang);
  //Clear the mode bits
  pPort->MODER &= ~(0b11u << (2 * PinNumber)); //MODER fields are 2 bits
  //Insert the 2-bit pattern encoded in my mode enum
  pPort->MODER |= mode << (2 * PinNumber);
  return gpieSuccess;
}

int _GPIO_SetPinAlternateFunction(GPIO_TypeDef * pPort, unsigned int PinNumber, 
                                    unsigned int FunctionNumber)
{
  //enforce that the pin number is valid (0-15)
  if (PinNumber < 0 | PinNumber > 15) 
    return utiError(gpieErrPinMode, __PRETTY_FUNCTION__, 
      "Invalid Pin Number", utieErrSOS|utieErrHang);
  //enforce that the alternate function number is valid (0-7)
  if (FunctionNumber < 0 | FunctionNumber > 7) 
    return utiError(gpieErrPinMode, __PRETTY_FUNCTION__, 
      "Invalid Function Number", utieErrSOS|utieErrHang);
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

//Keep track of which systick server slot the waveform server is occupying
//initialized to -1, it's also an indicator if waveforms is running.
int gpigWaveformSystickSlot = -1;

//Set of waveforms that can be served.
gpiWaveform gpigWaveforms[gpiWFSLOTS] = {{{NULL,0},0,0,""}};

/** Function Definitions, as promised in the header **/

int gpiStartClock(gpiPin gp)
{
  if      (gp.Port == GPIOA) RCC->IOPENR |= RCC_IOPENR_GPIOAEN;
  else if (gp.Port == GPIOB) RCC->IOPENR |= RCC_IOPENR_GPIOBEN;
  else if (gp.Port == GPIOC) RCC->IOPENR |= RCC_IOPENR_GPIOCEN;
  else if (gp.Port == GPIOD) RCC->IOPENR |= RCC_IOPENR_GPIODEN;
  else if (gp.Port == GPIOF) RCC->IOPENR |= RCC_IOPENR_GPIOFEN; 
  else return utiError(gpieErrClock, __PRETTY_FUNCTION__, 
      "Port unavailable", utieErrSOS|utieErrHang);
  return gpieSuccess;
}
 
//Takes a gpioPin and initializes it 
gpiPin gpiInit(gpiPin gp, gpiMode mode, gpiPull pudn, 
  gpiOutputSpeed ospd, gpiOutputType otyp, gpiAltFunc altFunc)
{
  //Bail if my pin isn't valid
 // Validate that the port pin is valid (0-15)
  if (gp.Pin < 0 | gp.Pin  > 15) 
    utiError(gpieErrPinAction, __PRETTY_FUNCTION__, 
      "Invalid Pin Number", utieErrSOS|utieErrHang);
  
  //Start the clock (not an issue if it's already started).
  gpiStartClock(gp);

  //Mode
  //Clear the mode bits
  gp.Port->MODER &= AMASK2(gp.Pin) ; //MODER fields are 2 bits
  //Insert the 2-bit pattern encoded in my mode enum
  gp.Port->MODER |= VMASK2(gp.Pin, mode);

  //Pull-up/Pull-down
  if(mode != gpieAnalog) // Don't use pull-ups/downs in Analog
  {
    gp.Port->PUPDR &= AMASK2(gp.Pin);
    gp.Port->PUPDR |= VMASK2(gp.Pin,pudn);
  }
  else
  {
    gp.Port->PUPDR &= AMASK2(gp.Pin);
    gp.Port->PUPDR |= VMASK2(gp.Pin,gpieNoPull);
  }

  switch (mode)
  {
    case gpieOutput:
      //Set up the output type (push/pull or open drain)
      gp.Port->OTYPER &= AMASK(gp.Pin) ; //MODER fields are 2 bits
      //Insert the 2-bit pattern encoded in my mode enum
      gp.Port->OTYPER |= VMASK(gp.Pin,otyp); 
      //Output Speed
      gp.Port->OSPEEDR &= AMASK2(gp.Pin);
      gp.Port->OSPEEDR |= VMASK2(gp.Pin,ospd);
      break;

    case gpieAlternate:
      //First, make sure the function number is sane
      if (altFunc < 0 | altFunc > 7) 
        utiError(gpieErrPinMode, __PRETTY_FUNCTION__, 
          "Invalid Function Number", utieErrSOS|utieErrHang);
      //If we got here, we should be good.
      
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
    case gpieInput:
      break;
    case gpieAnalog:
      break;
  }
  return gp;
}

int gpiRead(gpiPin gp)
{
  //So, what type of pin is it? (Mode is a 2 bit field)
  int mode = (gp.Port->MODER & OMASK2(gp.Pin)) >> gp.Pin*2;
  switch (mode)
  {
    case gpieOutput: //Get from Output data reg
      return (gp.Port->ODR & OMASK(gp.Pin)) >> gp.Pin;
      break;
    case gpieInput: //Get from Input data reg
      return (gp.Port->IDR & OMASK(gp.Pin)) >> gp.Pin;
      break;
    default:
      return utiError(gpieErrPinMode, __PRETTY_FUNCTION__,
        "Attempt to read from a non-digital pin", utieErrSOS|utieErrHang);
  }
  return gpieSuccess; //Shouldn't happen.
}

//Take a gpioPin and do something to it
int gpiDo(gpiPin gp, gpiAction act)
{
  //So, what type of pin is it? (Mode is a 2 bit field)
  int mode = (gp.Port->MODER & OMASK2(gp.Pin)) >> gp.Pin*2;
  if(mode != gpieOutput)
    return utiError(gpieErrPinMode, __PRETTY_FUNCTION__,
        "Attempt to write to a non-digital output pin", utieErrSOS|utieErrHang);
  //If I got here, I have an output pin I can manipulate
  switch(act)
  {
    case gpieClear: //Use BSSR register for atomic op
      gp.Port->BRR |= OMASK(gp.Pin); //To avoid the pPort->BSRR |= OMASK(PinNumber + 16)
      break;
    case gpieSet: //Use BSSR register for atomic op
      gp.Port->BSRR |= OMASK(gp.Pin);
      break;
    case gpieToggle: //No atomic op, do it the hard way
      //Toggle the pin in the Output Data Register:
      gp.Port->ODR ^= OMASK(gp.Pin);
      break;
    case gpieNop:
    default: //Do Nothing
      break;
  }
  return gpiRead(gp);
}

//Useful for stepping through a bitbang waveform as part of a timed loop,
//one step per loop. Does not require the use of timers and interrupts, 
//but requires you to manage your own state (original version used a 
//static, but that shared state meant I could only have one waveform
//This version accepts the index of the one to set, and returns the 
//index of the next one.
int gpiWaveformStep(int index, gpiPin gp, char const * const szWave)
{
  if (index >= strlen(szWave)) index = 0; //Past the end, start over

  switch(szWave[index])
  {
    case '_':
      gpiDo(gp, gpieClear);
      break;
    case '-' : case '^' : case '=' :
      gpiDo(gp, gpieSet);
      break;
    default: //Do nothing
      break;
  }
  return (index++);
}

//Initialize the waveform server by registering it with my systick server
//period is integral number of systick ticks per wave tick, typically 1 
//(or a wave tick per 1 systick).  Waveform event rate is a multiple of systick
int gpiWaveformInit(uint period)
{
  //If systick ain't started, let's start it with a 1 ms period
  if (!stkgTickFreq) stkInit(1000); //1 kHz == 1ms period
  //Now, we just register our server with systick, to fire every period ticks:
  //  this returns the slot my server is running in, a -ve in there means not running
  gpigWaveformSystickSlot = stkRegisterEvent(gpiWaveformServer, 0, period);
  return gpieSuccess;
}

//Add a waveform to the server
//Assumes pin already set up as output!
int gpiRegisterWaveform(gpiPin gp, uint period, char const * szWave)
{
  int slotNumber = 0;

  //Is there a thing that can run this?
  if(gpigWaveformSystickSlot < 0) // Never initialized, or an error
    return utiError(gpieErrNoWaveformServer, __PRETTY_FUNCTION__, 
        "Waveform server not registered with systick.", utieErrReturn);
    
  //Do I even need a a slot? 
  if(!szWave || !period) // Nothing to do with these
    return utiError(gpieErrInvalidArguments, __PRETTY_FUNCTION__, 
        "Invalid waveform or period specification.", utieErrReturn);

  //Find the first available slot
  while(slotNumber < stkSLOTS && stkgEvents[slotNumber].pd) slotNumber++;
  if (slotNumber >= stkSLOTS) return utiError(gpieErrNoSlotsAvailable, __PRETTY_FUNCTION__, 
      "No Waveform slots available.", utieErrReturn);

  //Otherwise, I'm clear to add this (I found a slot with period 0, meaning disabled)
  //Can't just assign, because string.
  gpigWaveforms[slotNumber].pin = gp;
  gpigWaveforms[slotNumber].period = period;
  gpigWaveforms[slotNumber].index = 0; //Start with the first value
  strncpy(gpigWaveforms[slotNumber].szWave,szWave,gpiWFBUFFSIZE);

  return slotNumber;
}

//My systick service
//val is currently ignored.  The function signature for systick events allows
//an argument that I don't currently need.
//Algorithm here is simple.  Iterate throught the waveforms (with non-zero periods)
//if the period is an even divisor of the current number of waveform events, do
//the next one.

int gpiWaveformServer(int val)
{
  //Uses a hex value to count down up to n iterations.  So, ending in B would mean cyle 11 times
  static int count = 0; //To keep track of how many cycles we've been through
  for(int i = 0; i < gpiWFSLOTS; ++i)
  {
    if(gpigWaveforms[i].period &&  //If period is 0, means ignore
       !(count % gpigWaveforms[i].period) && //Time to do an event
       gpigWaveforms[i].szWave[0] && // There has to be at least one char in string
       !isxdigit(gpigWaveforms[i].szWave[0])) //The first character isn't a counter
      {
        //Handle special characters at the index point
        switch(gpigWaveforms[i].szWave[gpigWaveforms[i].index])
        {
          case 0: // I hit the end of the string! Go back to the beginning
            gpigWaveforms[i].index = 0; //Repeat wave
            break;

          case '0': case 'X': //We're done.  Stop here
            gpigWaveforms[i].index = 0;
            gpigWaveforms[i].period = 0; //Shut off
            break;

          case '1' : case '2' : case '3' : case '4' : //Just decrement this value and repeat
          case '5' : case '6' : case '7' : case '8' : 
          case '9' : case 'b' : case 'B' :
          case 'c' : case 'C' : case 'd' : case 'D' :
          case 'e' : case 'E' : case 'f' : case 'F' :  
            gpigWaveforms[i].szWave[gpigWaveforms[i].index]--; //decrement ascii;
            gpigWaveforms[i].index = 0; //Repeat wave
            break; 

          case 'a' : case 'A' : //This particular one doesn't decrement correctly in ascii
            gpigWaveforms[i].szWave[gpigWaveforms[i].index] = '9'; //decrement ascii;
            gpigWaveforms[i].index = 0; //Repeat wave
            break;

          default: //Do nothing
            break;
        }         
        //Make sure I didn't just shut this one off
        if(gpigWaveforms[i].period)
        {
          //Check the character at my current index to see if the pin should go hi or lo
          if(gpigWaveforms[i].szWave[gpigWaveforms[i].index] == '_') //low
            gpiDo(gpigWaveforms[i].pin,gpieClear);
          else //high
            gpiDo(gpigWaveforms[i].pin,gpieSet);
          gpigWaveforms[i].index++; //next part of wave
        }
      }
  }
  //Increment my count
  count++;
  return gpieSuccess;
}