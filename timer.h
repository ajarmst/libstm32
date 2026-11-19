#ifndef TIMERH
#define TIMERH

#include <stm32g0xx.h>
#include "util.h"

///////////////////////////////////////////////////////////////////////
// CMPE2150 - 1251 Standard Interface
///////////////////////////////////////////////////////////////////////
typedef enum
{
  _TIMER_Delay_Unit_ms = 0, // timer delay function specifies milliseconds
  _TIMER_Delay_Unit_us = 1  // timer delay function specifies microseconds
} _TIMER_Delay_Unit;

// prototypes go here
void _TIMER_ClockOn (TIM_TypeDef * pTim);
void _TIMER_DelayStart (TIM_TypeDef * pTim, _TIMER_Delay_Unit unit, uint16_t count);
int _TIMER_DelayComplete (TIM_TypeDef * pTim);

///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////

/** Constants **/


/** Type Definitions **/

typedef enum
{
  tmrrSuccess = 0,
  tmrrFailure = -1 //Generic or unknown failure
} tmrRetVal;


#endif
