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
#include "util.h"

//Basic busy-wait delay.
int utiDelay(int ms) 
{ 
  for(int i=0; i<ms; ++i) // assumption is inner (j) loop is 1 ms
    for(int j=0; j<1300; ++j)
      //_NOP(); //Atomic NOP from CMSIS
      __asm__ volatile ("nop"); //Inline assembly nop
  return 0;
}