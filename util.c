// Util Library Implementation
//
// AJ Armstrong, CNT NAIT, aja@nait.ca
//
// implementation specific details are included here
// assumptions, configurations, pin connections, etc..
//
// < other details (history) are maintained in the header >
//
///////////////////////////////////////////////////////////////////////

#include "util.h"
#include <stdio.h> 

//Basic busy-wait delay.
int utiDelay(int ms) 
{ 
  for(int i = 0; i < ms; ++i) // assumption is inner (j) loop is 1 ms
    for(int j = 0; j < utiNOPSMS; ++j)
      //_NOP(); //Atomic NOP from CMSIS
      __asm__ volatile ("nop"); //Inline assembly nop
  return 0;
}

//Print error to debug console and return an error number
int utiError(int errNumber, char const * const szUnit, char const * const szMessage)
{
    printf("Error %d in %s: %s\n", errNumber, szUnit, szMessage);
    return errNumber;
}




