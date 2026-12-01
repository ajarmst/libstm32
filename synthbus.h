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


//Max number of bits in a synthetic port
#define synMAXPORTSIZE 32

//Return values (negative for errors)
// Return Value
typedef enum synRetVal
{
  synrSuccess = 0,
  synrFailure = -1, //Generic or unknown failure
  synrErrInitialization = -2, //Error associated with initializing port
} synRetVal;

//What type of port?
typedef enum synType
{
  syntDisabled = 0, //Disable
  syntInput = 1, //Read only (input)
  syntOutput = 2, //Writeable (push pull output)
  syntAlternate = 8 //Used for synthetic ports that will be used for an alternate func
} synType;

//Data structure collecting the details of my synthetic port.
typedef struct synPort
{
  byte size; //Number of pins (1-synMAXPORTSIZE)
  gpiPin pins[synMAXPORTSIZE]; //Pins in port, with LSB at array 0
  synType type; //Supported Types.  Generally maps to a gpio pin setting.
  gpiAltFunc afun[synMAXPORTSIZE]; //Which alternate function value for alternate func pins
  gpiOutputSpeed speed; //Output speed (Defined in gpio.h)
  gpiOutputType output; //Output type (e.g. pushpull)
  gpiPull pulldn; //Pull down type (Defined in gpio.h)
} synPort;

int synInit(synPort* port); //Initialize port and pins to the settings in port.

//All methods below return the resulting state of the port.
//All methods respect length field: will not for example left shift into
//the fifth bit of a four-bit field.

uint synRead(synPort* port); //Read value (right-justified in char)
uint synWrite(synPort* port, uint value); //Send value (right-justfied in char)

//Take a synPort and do something to all of the pins, return new pin value
uint synDo(synPort* port, gpiAction act);

//Some shorthand versions of Do
#define synSET(pt) synDo((pt),gpiaSet) //All pins high
#define synCLEAR(pt) synDo((pt),gpiaClear) //All pins low
#define synTOGGLE(pt) synDo((pt),gpiaToggle) //Invert value pin-by-pin

//Defined only for symmetry with above
#define synREAD(pt) synRead((pt))

//Some basic logic operations on ports, returning new value. Updates port to result of current 
//value and the specified bitwise operation against the operation
uint synNot(synPort* port); //NB: synTOGGLE, below, is also bitwise not
uint synAnd(synPort* port, uint value);
uint synOr(synPort* port, uint value);
uint synXor(synPort* port, uint value);

uint synLShift(synPort* port, byte count); //Shifts in 0s
uint synRShift(synPort* port, byte count); //Shifts in 0s
uint synLShiftIn(synPort* port, byte count); //Shifts in 1s
uint synRShiftIn(synPort* port, byte count); //Shifts in 1s
uint synLRotate(synPort* port, byte count);
uint synRRotate(synPort* port, byte count);

//Some basic arithmetic functions
uint synIncrement(synPort* port, uint count); //stops at max (2^n - 1)
uint synDecrement(synPort* port, uint count); //stops at min (0)
uint synIncWrap(synPort* port, uint count); //Increments max to 0 and keeps going
uint synDecWrap(synPort* port, uint count); //Decrements 0 to max and keeps going

#endif