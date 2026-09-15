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
//TODO: utiNOPSMS does not adjust for SystemClock speed.  Need to fix.
//      (NB: The current value is at 16 MHz, so try scaling?)
int utiDelay(int ms) 
{ 
  for(int i = 0; i < ms; ++i) // assumption is inner (j) loop is 1 ms
    for(int j = 0; j < utiNOPSMS; ++j)
      __asm__ volatile ("nop"); //Inline assembly nop
  return 0;
}

//Basic busy-wait delay, microsec scale.  Effectively, wait this many
//nop commands then return.  The length of a nop command is relatively
//predictable, as is the test and decrement behaviour, so this is a 
//fairly static delay, depending only on the system clock speed.
int utiNOPs(int nops)
{
  while(nops--)
      __asm__ volatile ("nop"); //Inline assembly nop
  return utirSuccess;
}

//Print error to debug console and return an error number
//TODO: Update to use varargs to allow a sprintf interface
int utiError(int errNumber, char const * const szContext, char const * const szUnit, 
                  char const * const szMessage, int handlers)
{
  if(handlers & utieConsole) //Debug console, use terse messaging
    printf("Error:%d:%s:%s - %s\n", errNumber,szContext, szUnit, szMessage);

  //Should always be the last one checked
  if(handlers & utieHang) for (;;); // Stay here till the stars go out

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
    //Increment log count, so that there is at least an indication of
    //unrecorded log messages.
    if(!channels) {logCount++; return utirSuccess;}

    if(channels | uticConsole) //Debug console, use terse messaging
      printf("%d(%d):%s:%s\n", logCount, type, szUnit, szMessage);

    logCount++;
    return type;
}




