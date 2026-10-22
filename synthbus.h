#ifndef SYNTHBUSH
#define SYNTHBUSH

//Interface for Synthetic Busses (Routines that treat some
//ordered collection of GPIO pins as a Single Bus Value).
//Useful for defining multi-bit interfaces to peripherals.

//This is, fundamentally, to make bit-banging interfaces simpler.

#include "util.h"
#include "gpio.h" //Massive dependencies on my own GPIO implementations

///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////

//I debated having a synPort2, synPort4, synPort8, but ended up going with
//storing the port size in the struct, allowing interop between ports
//of different size (a la allowing arithmetic between integers of diff-
//erent size). At this time, I'll make a maximum port to be 8 pins (char) 
//or smaller.

//Return values (negative for errors)
// Return Value
typedef enum synRetVal
{
  synrSuccess = 0,
  synrErrInitialization = -1
} synRetVal;

//What direction is this port?
typedef enum synDirection
{
  syndDisabled = 0, //Disable
  syndInput = 1, //Read only (input)
  syndOutput = 2, //Writeable (push pull output)
  syndDuplex = syndInput | syndOutput //Not really, shorthand for open-drain
} synDirection;

typedef struct synPort
{
  byte size:4; //Number of pins (1-8)
  gpiPin pins[8]; //Pins in port, with LSB at array 0
  synDirection dir;
} synPort;

int synInit(synPort port); //initialize port pins to appropriate GPIO settings
int synWrite(synPort port, byte value); //Send value (right-justfied in char)
byte synValue(synPort port); //Read value (right-justified in char)

#endif