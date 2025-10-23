#include "systick.h"

//Externs declared in the header
volatile uint32_t stkgCount = 0;

//Actual tick freq (Hz) (1000 is ms-scale)
int stkgTickFreq = 0; 

// Array to hold structures describing my periodic events
stkEvent stkgEvents[stkSLOTS] = {{NULL,0}};;

//Initialize the SysTick timer (using the CPU clock and known freq)
//  to a particular frequency.  1000 == 1 khz == 1 tick event per ms.
int stkInit(uint freq)
{
 
  return SUCCESS;   
}

//Register a function (with an argument) to run every period ticks
stkEvent stkRegisterEvent(stkFunc func, int arg, uint period)
{
  
}

void SysTick_Handler(void)
{
    stkgCount++; // Increment global time base
    // Additional periodic tasks here
}

