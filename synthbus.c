//Interface for Synthetic Busses (Routines that treat some
//ordered collection of GPIO pins as a Single Bus Value).
//Useful for defining multi-bit interfaces to peripherals.

#include "synthbus.h"
#include "util.h"
#include "gpio.h"

//Initialize port
//Assumes that port has been pre-assigned all the settings that it needs
//correctly.
int synInit(synPort* port) 
{
  int i = 0; //Loop counter
  int rv = 0; //For storing returned error codes

  if (!port || !port->size || port->size > synMAXPORTSIZE)
    return utiQERROR(synrErrInitialization, "Invalid port or size");

  switch(port->type)
  {
    case syntDisabled:
      return synrSuccess; //Nothing to do for a disabled one.
    case syntOutput:
      for(i = 0; i < port->size; ++i)
      {
        rv = gpiInit(port->pins[i], gpimOutput, port->pulldn, port->speed, 
            port->output, port->afun[i]);
        if(rv) return utiQERROR(utirPropagated + rv, "Call to gpiInit for output pin returned error.");
      }
      break;
    case syntInput:
      for(i = 0; i < port->size; ++i)
      {
        rv = gpiInit(port->pins[i], gpimInput, port->pulldn, port->speed, 
            port->output, port->afun[i]);
        if(rv) return utiQERROR(utirPropagated + rv, "Call to gpiInit for input pin returned error.");

      }
      break;
    case syntAlternate:
      for(i = 0; i < port->size; ++i)
      {
        rv = gpiInit(port->pins[i], gpimAlternate, port->pulldn, port->speed, 
            port->output, port->afun[i]);
        if(rv) return utiQERROR(utirPropagated + rv, "Call to gpiInit for alternate pin returned error.");
      }
      break;
    default:
      return utiQERROR(synrErrInitialization, "Unknown port type.");
  }
  return synrSuccess;
}

//Read value (right-justified in char)
//NB: GPIRead returns LINE state, not latch state.  Matters for open drain.
uint synRead(synPort* port) 
{
  uint val = 0; //My return value
  int rv = 0; //Scratch return value for error propagation
  if(!port) return 0;
  for(int i = 0; i < port->size; ++i)
  {
    rv = gpiRead(port->pins[i]);
    if (rv < 0) //Did I get something an error? Log it, don't shift it in.
      utiQERROR(utirPropagated + rv, "Call to gpiRead returned error."); 
    else val += (uint)rv << i; //Left shift for place value
  }
  return val;
}

//Send value (right-justfied in char)
uint synWrite(synPort* port, uint value)
{
  //Make sure port is valid to write to:
  if(!port) return 0;
  if(port->type == syntDisabled) return 0;
  if(port->type == syntInput) return synRead(port);
  
  //OK, if I got here, reasonable to try actually writing.
  for(int i = 0; i < port->size; ++i) //LSB first
  {
    if(value & (1u << i)) //Does value have a one at that bit?
      gpiSET(port->pins[i]);
    else
      gpiCLEAR(port->pins[i]);
  }
  return synRead(port);
}

//Take a synPort and do something to all of the pins, return new pin value
uint synDo(synPort* port, gpiAction act)
{
  if(!port) return 0;
  if(port->type == syntDisabled) return 0;
  if(port->type == syntInput) return synRead(port);
  for(int i = 0; i < port->size; ++i)
    gpiDo(port->pins[i], act);
  return synRead(port);
}

//Some basic logic operations on ports, returning new value. Updates port to result of current 
//value and the specified bitwise operation against the operation
uint synNot(synPort* port) //NB: synTOGGLE, above, is also bitwise not
{
  return synDo(port, gpiaToggle);
}

uint synAnd(synPort* port, uint value)
{
  return synWrite(port, synRead(port) & value);
}

uint synOr(synPort* port, uint value)
{
  return synWrite(port, synRead(port) | value);
}

uint synXor(synPort* port, uint value)
{
  return synWrite(port, synRead(port) ^ value);
}

uint synLShift(synPort* port, byte count) //Shifts in 0s
{
  //If count > size just set port to 0 to avoid the fuss
  if(count >= port->size) return synWrite(port, 0);
  return synWrite(port, synRead(port) << count);
}

uint synRShift(synPort* port, byte count) //Shifts in 0s
{
  //If count > size just set port to 0 to avoid the fuss
  if(count >= port->size) return synWrite(port, 0);
  return synWrite(port, synRead(port) >> count);
}

uint synLShiftIn(synPort* port, byte count) //Shifts in 1s
{
  uint u = 0;
  //If count > size just set port to max to avoid the fuss
  if(count >= port->size) return synWrite(port, NMASK(port->size));
  u = synRead(port);
  while (count--)
    u = (u << 1) + 1; 
  return synWrite(port,u);
}

uint synRShiftIn(synPort* port, byte count) //Shifts in 1s
{
  uint u = 0;
  //If count > size just set port to max to avoid the fuss
  if(count >= port->size) return synWrite(port, NMASK(port->size));
  u = synRead(port);
  while (count--)
    u = (u >> 1) + (1u << (port->size - 1));   
  return synWrite(port,u);
}

//Just a left shift, while copying MSB back into LSB
//NMASK limits result to the right size
uint synLRotate(synPort* port, byte count)
{
  uint u = synRead(port);
  count %= port->size; //No point rotating completely back to where you started
  while (count--)
    u = ((u << 1) | (u >> (port->size - 1))) & NMASK(port->size);
  return synWrite(port, u);
}

//Right shift while copying LSB into MSB
//NMASK limits result to the right size
uint synRRotate(synPort* port, byte count)
{
  uint u = 0;
  count %= port->size; //No point rotating completely back to where you started
  u = synRead(port);
  while (count--)
    u = ((u >> 1) | ((u & 1) << (port->size - 1))) & NMASK(port->size);
  return synWrite(port,u);
}

//Some basic arithmetic functions
uint synIncrement(synPort* port, uint count) //stops at max (2^n - 1)
{
  //Easiest to just do this in a bigger type and check for overflow:
  uint64_t u = (uint64_t) synRead(port) + (uint64_t) count;
  //NMASK generates the largest value possible for n bits
  if (u > (uint64_t)NMASK(port->size)) u = NMASK(port->size);
  return synWrite(port, (uint)u);
}

uint synDecrement(synPort* port, uint count) //stops at min (0)
{
  //Here, we have an easy limit for underflow
  uint u = synRead(port);
  if (count > u) u = 0;
  else u -= count;
  return synWrite(port, u);
}


uint synIncWrap(synPort* port, uint count) //Increments max to 0 and keeps going
{
  //This just modulus in behaviour
  return synWrite(port, (synRead(port) + count) & NMASK(port->size));
}


uint synDecWrap(synPort* port, uint count) //Decrements 0 to max and keeps going
{
  //This just modulus in behaviour
  return synWrite(port, (synRead(port) - count) & NMASK(port->size));
}


