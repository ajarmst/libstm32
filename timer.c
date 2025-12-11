#include "timer.h"
#include <stm32g031xx.h>

///////////////////////////////////////////////////////////////////////
// CMPE2150 - 1251 Standard Interface
///////////////////////////////////////////////////////////////////////

//Configure and enable a clock
void _TIMER_ClockOn (TIM_TypeDef * pTim)
{
}

//Set up the timer to delay a specified time (in ms or us)
void _TIMER_DelayStart (TIM_TypeDef * pTim, _TIMER_Delay_Unit unit, uint16_t count)
{
}

//Poll this to find out if your timer has concluded.
//Man, it will be much better when we get to interrupts.  Interrupts are awesome.
int _TIMER_DelayComplete (TIM_TypeDef * pTim)
{
  return 0;
}

///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////
