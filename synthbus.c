//Interface for Synthetic Busses (Routines that treat some
//ordered collection of GPIO pins as a Single Bus Value).
//Useful for defining multi-bit interfaces to peripherals.

#include "synthbus.h"
#include "util.h"
#include "gpio.h"

//Initialize port, pointer to array containing alt func no. 
int synInit(synPort* port) 
{
  int i = 0; //Loop counter

  if (!port || !port->size || port->size > 8)
    return utiQERROR(synrErrInitialization, "Invalid port or size");

  switch(port->type)
  {
    case syntDisabled:
      return synrSuccess; //Nothing to do for a disabled one.
    case syntOutput:
      for(i = 0; i < port->size; ++i)
        gpiOUTPUT(port->pins[i].Port,port->pins[i].Pin);
      break;
    case syntInput:
      for(i = 0; i < port->size; ++i)
        gpiINPUT(port->pins[i].Port,port->pins[i].Pin);
      break;
    case syntDrain:
      for(i = 0; i < port->size; ++i)
        gpiDRAIN(port->pins[i].Port,port->pins[i].Pin);
      break;
    case syntAlternate:
      for(i = 0; i < port->size; ++i)
        gpiALTERNATE(port->pins[i].Port,port->pins[i].Pin,port->afun[i]);
      break;
    default:
      return utiQERROR(synrErrInitialization, "Unknown port type.");
  }
  return synrSuccess;
}

//Send value (right-justfied in char)
int synWrite(synPort* port, byte value)
{
  int rv = 0; //Scratch return value
  if(!port) return utiQERROR(synrFailure, "Invalid port");
  if (port->type == syntInput) // Don't write to input ports
    return utiQERROR(synrFailure, "Attempt to write to input port.");
  for(int i = 0; i < port->size; ++i) //LSB first
  {
    if(value & (1u << i)) //Does value have a one at that bit?
      gpiSET(port->pins[i]);
    else
      gpiCLEAR(port->pins[i]);
  }
  return synrSuccess;
}

//Read value (right-justified in char)
byte synRead(synPort* port) 
{
  byte rv = 0; //Scratch return value
  if(!port) return utiQERROR(synrFailure, "Invalid port");
  for(int i = 0; i < port->size; ++i)
    rv += gpiRead(port->pins[i]) << i; //Left shift for place value
  return rv;
}
