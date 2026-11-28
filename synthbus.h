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
  synrErrInitialization = -2, //Error associated with initializing port
  //This is experimental new standard: libraries that could need to return errors
  //from routines they call will always add -64 to the (presumably negative) value
  //they were handed as an error.  Assuming no one has more than 63 error states, 
  //the return code mod 64 is the code of the original error and the return code
  //int division 64 is the number of calls away the error is from.  
  synrCarried = -64 //Error code that is added to an error being returned from a lower scope.
} synRetVal;

//What type of port?
typedef enum synType
{
  syntDisabled = 0, //Disable
  syntInput = 1, //Read only (input)
  syntOutput = 2, //Writeable (push pull output)
  syntDrain = 4, //Open-drain (muxable) output (requires pullup on pin)
  syntAlternate = 8 //Used for synthetic ports that will be used for an alter func
} synType;

//To do: Add support for other GPIO settings 
typedef struct synPort
{
  byte size:4; //Number of pins (1-8)
  gpiPin pins[8]; //Pins in port, with LSB at array 0
  synType type; //Supported Types.  Generally maps to a gpio pin setting.
  gpiAltFunc afun[8]; //Which alternate function value for alternate func pins
  gpiOutputSpeed speed; //Output speed (Defined in gpio.h)
  gpiPull pulldn; //Pull down type (Defined in gpio.h)
} synPort;

int synInit(synPort* port); //Initialize port, pointer to array containing alt func no.
int synWrite(synPort* port, byte value); //Send value (right-justfied in char)
byte synRead(synPort* port); //Read value (right-justified in char)

//Take a synPort and do something to all of the pins, return new pin value
byte synDo(synPort* port, gpiAction act);

//Some basic logic operations on ports, returning new value. Updates port to result of current 
//value and the specified bitwise operation against the operation
//NB: synTOGGLE, below, is bitwise not
byte synAnd(synPort* port, byte value);
byte synOr(synPort* port, byte value);
byte synXor(synPort* port, byte value);

//Some shorthand versions of Do
#define synSET(pt) synDo((pt),gpiaSet)
#define synCLEAR(pt) synDo((pt),gpiaClear)
#define synTOGGLE(pt) synDo((pt),gpiaToggle)

//Defined only for symmetry with above
#define synREAD(pt) synRead((pt))


#endif