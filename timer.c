#include "timer.h"
#include <stm32g031xx.h>

///////////////////////////////////////////////////////////////////////
// CMPE2150 - 1251 Standard Interface
///////////////////////////////////////////////////////////////////////

//Configure and enable a clock
void _TIMER_ClockOn (TIM_TypeDef * pTim)
{
  if (pTim == TIM14)
  {
    RCC->APBENR2 |= RCC_APBENR2_TIM14EN_Msk;
    return;
  }
  if (pTim == TIM2)
  {
    RCC->APBENR1 |= RCC_APBENR1_TIM2EN_Msk;
    return;
  }
  // other timers managed here...

  // break the debugger here - unsupported argument
  __BKPT(42); //Basically, if we hit this point in debugging
              //stop and let the dev know something's up.
              //42 is just Simon being funny.
}

//Set up the timer to delay a specified time (in ms or us)
void _TIMER_DelayStart (TIM_TypeDef * pTim, _TIMER_Delay_Unit unit, uint16_t count)
{
  // we need to decrease the count argument by 1 when loaded into the ARR register
  //  because the timer counts 0 and up to the end of the ARR value
  // ARR has special meaning when zero (timer frozen), so the minimum value for ARR is 1
  //  which means the shortest count possible is 2 counts when arr is 1
  // This means the smallest parameterized value for count would be 2
  if (count < 2)
   count = 2;

  // power up the peripheral clock for the timer
  _TIMER_ClockOn(pTim);

  // if a timer is already running, shut it down
  pTim->CR1 &= ~TIM_CR1_CEN_Msk; // flip the switch, turn off the timer
     
  // PSC is buffered, like it or not, so it does not take effect until the
  //  next update event (so we need to force one)
  // we don't care about this with continuous wave generation (first pulse is weird)
  //  but now we do, because this is potentially our only pulse.
  switch (unit)
  {
    case _TIMER_Delay_Unit_ms:
      pTim->PSC = 64000-1;     // 64_000_000/64_000 = 1kHz timer clock
      pTim->ARR = count - 1;   // ~1ms x ms interval
      break;
    case _TIMER_Delay_Unit_us:
      pTim->PSC = 64-1;        // 64_000_000 / 64 = 1MHz timer clock
      pTim->ARR = count - 1;   // units are us
      break;
  }
 
  // force an event, otherwise we will get one event really quickly with a prescale of 1
  pTim->EGR |= TIM_EGR_UG_Msk;

  // clear the flag that we will have just set by forcing the reload
  pTim->SR = ~TIM_SR_UIF_Msk;
 
  // flip the switch, turn on the timer  
  pTim->CR1 |= TIM_CR1_CEN_Msk;  
}

//Poll this to find out if your timer has concluded.
//Man, it will be much better when we get to interrupts.  Interrupts are awesome.
int _TIMER_DelayComplete (TIM_TypeDef * pTim)
{
  // check to see if the overflow flag is set
  if (pTim->SR & TIM_SR_UIF_Msk)
  {
    // yes, so clear it (another cycle has already started)
    pTim->SR = ~TIM_SR_UIF_Msk;

    // return 'true' this cycle is complete
    return 1;
  }
  // return 'false' this cycle is not complete
  return 0;
}

///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////
