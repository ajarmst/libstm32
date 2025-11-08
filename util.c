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

//Default handlers, used for Q macros, my own calls
int utiDfltErrHandler = utieErrSOS | utieErrHang;
int utiDfltLogChannel = utieChanConsole | utieChanUSART;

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
                  char const * const szMessage, int handlers)
{
    printf("Error %d in %s: %s\n", errNumber, szUnit, szMessage);

    //Should always be the last one checked
    if(handlers | utieErrHang) for (;;); // Stay here till the stars go out

    //I'll return whether or not utieErrReturn is specified (it's 0 anyway)
    return errNumber;
}

//Logging messages to console
//TODO: Update to use varargs to allow a sprintf interface
int utiLog(utiLogType type, char const * const szUnit, 
              char const * const szMessage, int channels)
{
    static uint logCount = 0;

    //Escape early if no log channel
    //TODO:Right now, this doesn't increment the logCount. Correct?
    if(!channels) return utieSuccess;

    if(channels | utieChanConsole) //Debug console, use terse messaging
      printf("%d(%d):%s:%s\n", logCount, type, szUnit, szMessage);

    logCount++;
    return type;
}




