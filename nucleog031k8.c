#include "nucleog031k8.h"

//Standard Error Handlers and Logging
//Default handlers, used for Q macros, my own calls
int utiDfltErrHandler = utieErrSOS | utieErrHang;
int utiDfltLogChannel = utieChanConsole | utieChanUSART;

//Hardware defined settings from various libraries
gpiPin gpiUserLed = {GPIOC, 6};

//Fields: USART, AltFunc number, 4 pins (Tx,Rx,CTS,RTS) 
//        (null port means pin not supported).
// urtSysPort is the one connected to the USB.
// Note that the same port is broken out with all four pins
// as urtPort2 in case bypassing the USB connection, which I do not
// think uses the RTS, CTS at all, so left NULL.
// My implementation leaves the Port B USART pins unused
urtPortMap urtSysPort = {USART2,1,{GPIOA,2},{GPIOA,3},{NULL,0},{NULL,0}};
urtPortMap urtPort1 = {USART1,1,{GPIOA,9},{GPIOA,10},{NULL,11},{NULL,12}};
urtPortMap urtPort2 = {USART2,1,{GPIOA,2},{GPIOA,3},{GPIOA,0},{GPIOA,1}};

USART_TypeDef *  urtSys = NULL;

// Initialize all my standard values and services
int nucInit(void)
{
  utiQLOG("Starting Nucleo G031K8...");
  //Set up PLL for 64 MHz

  //Initialize SysTick Server
  if(!stkInit(1000)) // 1 ms Ticks
    utiQLOG("Initialized SysTick Service...");
  //Initialize User LED
  //To do: any way to gracefully return an error from this?
  gpiInit(gpiUserLed, gpieOutput, gpieNoPull, gpieVeryLow, gpiePushPull, 0);
  utiQLOG("Initialized User LED...");
  //Initialize System USART
  if ((urtSys = urtInit(&urtSysPort,urte38400,urteDuplex)))//Check for null return
    utiQLOG("Initialized System USART to 38400 baud...");
  //Start Proof of Life: 50 ms 

  return 0;
}
