//Interface for Synthetic Busses (Routines that treat some
//ordered collection of GPIO pins as a Single Bus Value).
//Useful for defining multi-bit interfaces to peripherals.

#include "synthbus.h"
#include "util.h"

///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////
 

//Send value (right-justfied in char)
int synWrite(synPort port, byte value)
{
  
  return synrSuccess;
}

//Read value (right-justified in char)
byte synRead(synPort port) 
{
  
  return 0;
}
