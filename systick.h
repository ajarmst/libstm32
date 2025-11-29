#ifndef SYSTICKH
#define SYSTICKH

#include "util.h"

// A Systick 1 ms timer based system for periodic functions

#define stkSLOTS 10 //Number of slots for periodic functions

// Error messages
typedef enum
{
  stkeSuccess = 0,
  stkeErrInitialization = -1,
  stkeErrNoSlotsAvailable = -2,
  stkeErrInvalidArguments = -3
} stkRetVal;

//My handler will take a function and a single int argument.
//Int return type generally dropped, but wanted to keep support
//for using it in other circumstances.

typedef int(*stkFunc)(void*);

//Struct to contain the information needed to run a periodic
//function call (accepting one argument, every pd systick events
typedef struct{
  stkFunc func; //The function to call
  void * arg; //The argument to send it
  uint pd; //The period repetition (every pd ticks, typically 1ms ticks)
} stkEvent; // Represents a systick event 

extern volatile uint32_t stkgCount; //stk Tick Counter
extern uint stkgTickFreq; //Actual tick freq (Hz) (1000 is ms-scale)
// Array to hold structures describing my periodic events
extern stkEvent stkgEvents[stkSLOTS];

//Initialize the SysTick timer (using the CPU clock and known freq)
//  to a particular frequency.  1000 == 1 khz == 1 tick event per ms.
int stkInit(uint freq);

//Register a function (with an argument) to run every period ticks
int stkRegisterEvent(stkFunc func, void * arg, uint period); 

//void SysTick_Handler(void); (and other handlers) is declared weakly as 
//  part of the startup code. This is our interrupt handler, implemented in
//  the .c file.

#endif