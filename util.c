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
      __asm__ volatile ("nop"); //Inline assembly nop
  return 0;
}

//Basic busy-wait delay, microsec scale.
int utiNOPs(int nops)
{
  while(nops--)
      __asm__ volatile ("nop"); //Inline assembly nop
  return utieSuccess;
}

//Print error to debug console and return an error number
//TODO: Update to use varargs to allow a sprintf interface
int utiError(int errNumber, char const * const szUnit, 
                  char const * const szMessage, utiErrorHandler handler)
{
    printf("Error %d in %s: %s\n", errNumber, szUnit, szMessage);

    switch(handler)
    {
      case utieErrHang: for (;;); break; // Stay here till the stars go out
      case utieErrReturn: return errNumber; // Return err message to caller
      default: return errNumber;
    }
    return errNumber;
}

//Logging messages to console
//TODO: Update to use varargs to allow a sprintf interface
int utiLog(utiLogType type, char const * const szUnit, 
              char const * const szMessage)
{
    static uint logCount = 0;
    printf("Log Event %d (Type %d):\n\tFrom: %s\n\tMess: %s\n", logCount++,
              type, szUnit, szMessage);
    return type;
}




