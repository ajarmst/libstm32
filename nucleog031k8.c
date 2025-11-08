#include "nucleog031k8.h"

//Hardware defined settings from various libraries
gpiPin gpiUserLed = {GPIOC, 6};
USART_TypeDef *  urtSys = USART2;

//TODO: Need a type to track pin numbers for devices (tx,rx,cts,etc)

// Initialize all my standard values and services
int nucInit(void)
{
  //Set up PLL for 64 MHz

  //Initialize SysTick Server
  stkInit(1000); // 1 ms Ticks
  //Initialize User LED
  gpiInit(gpiUserLed, gpieOutput, gpieNoPull, gpieVeryLow, gpiePushPull, 0);
  //Initialize System USART
  urtInit(urtSys,urte38400,urtDuplex);

  return 0;
}