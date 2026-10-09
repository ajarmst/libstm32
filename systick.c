#include <stm32g0xx.h>
#include "systick.h"
#include "util.h"
#include <stddef.h> //For NULL

//Externs declared in the header
volatile uint32_t stkgCount = 0;

//Actual tick freq (Hz) (1000 is ms-scale)
uint stkgTickFreq = 0;

// Array to hold structures describing my periodic events
stkEvent stkgEvents[stkSLOTS] = {{NULL,NULL,0}};;

//Initialize the SysTick timer (using the CPU clock and known freq)
//  to a particular frequency.  1000 == 1 khz == 1 tick event per ms.
int stkInit(uint freq)
{
  //Turn on the Timer

  //Set the clock rate (this will give you approx freq ticks per second)
  //i.e. freq is frequency of ticks in hertz.
  //SystemCoreClock should be kept up to date by other parts of the system.
  SysTick->LOAD = (SystemCoreClock / freq - 1U) & 0xFFFFFF; // Set reload value (24-bit)
  SysTick->VAL = 0; // Clear current value
  SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | // Use processor clock
                  SysTick_CTRL_TICKINT_Msk |   // Enable interrupt
                  SysTick_CTRL_ENABLE_Msk;     // Start SysTick
  //Store our current timer frequency in global so we can check if
  //systick enabled and what frequency.
  stkgTickFreq = freq;

  return stkrSuccess;
}

//Register a function (with an argument) to run every period ticks
//Returns either the index of the slot registered or (negative) error number
int stkRegisterEvent(stkFunc func, void * arg, uint period)
{
    int slotNumber = 0;

    //Do I even need a a slot?
    if(!func || !period) // Nothing to do with these
      return utiError(stkrErrInvalidArguments, CONTEXT, __PRETTY_FUNCTION__,
          "Invalid function or period specification.", utieReturn);

    //Find the first available slot
    while(slotNumber < stkSLOTS && stkgEvents[slotNumber].pd) slotNumber++;
    if (slotNumber >= stkSLOTS) return utiError(stkrErrNoSlotsAvailable, CONTEXT, __PRETTY_FUNCTION__,
          "No SysTick slots available.", utieReturn);

    //Otherwise, I'm clear to add this (I found a slot with period 0, meaning disabled)
    stkgEvents[slotNumber] = (stkEvent){func,arg,period};

    return slotNumber;
}

//Systick interrupt handler, which marshalls calls to registered functions.
void SysTick_Handler(void)
{
    for(int i=0 ; i < stkSLOTS ; ++i)
    {
      if (stkgEvents[i].func && stkgEvents[i].pd) //Valid?
        if (!(stkgCount % stkgEvents[i].pd)) //period for this one is up!
          stkgEvents[i].func(stkgEvents[i].arg); //Call my func with arg
    }
    stkgCount++; // Increment global time base
}
