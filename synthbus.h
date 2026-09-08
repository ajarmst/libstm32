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

typedef struct synPort 
{

} synPort;


#endif