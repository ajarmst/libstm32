#ifndef SYNTHBUSH
#define SYNTHBUSH

//Interface for Synthetic Busses (Routines that treat some
//ordered collection of GPIO pins as a Single Bus Value).
//Useful for defining multi-bit interfaces to peripherals.

//This is, fundamentally, to make bit-banging interfaces simpler, or
//to provide a convenient handle to some set of pins for things like
//I2C.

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
  synrFailure = -1, //Generic or unknown failure
  synrErrInitialization = -2
} synRetVal;

//What type of port?
typedef enum synType
{
  syndDisabled = 0, //Disable
  syndInput = 1, //Read only (input)
  syndOutput = 2, //Writeable (push pull output)
  syndOpenDrain = 4, //Open-drain (muxable) output (requires pullup on pin)
  syndAlternate = 8 //Used for synthetic ports that will be used for an alter func
} synType;

//To do: Add support for other GPIO settings 
typedef struct synPort
{
  byte size:4; //Number of pins (1-8)
  gpiPin pins[8]; //Pins in port, with LSB at array 0
  synType type; //Used for safety, really
} synPort;

int synWrite(synPort port, byte value); //Send value (right-justfied in char)
byte synRead(synPort port); //Read value (right-justified in char)

#endif