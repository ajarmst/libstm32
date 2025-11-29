#include "nucleog031k8.h"

//Standard Error Handlers and Logging
//Default handlers, used for Q macros, my own calls
int utiDfltErrHandler = utieErrSOS | utieErrHang;
int utiDfltLogChannel = utieChanConsole | utieChanUSART;

//Hardware defined settings for various libraries
gpiPin gpiUserLed = {GPIOC, 6};
gpiPin gpiWatchDogPin = {GPIOA, 0};

int nucWatchDogSlot = -1; //If we start watchdog, it's Wave server slot is here.

//Fields: USART, AltFunc number, 4 pins (Tx,Rx,CTS,RTS) 
//        (null port means pin not supported).
// urtSysPort is the one connected to the USB.
// Note that the same port is broken out with all four pins
// as urtPort2 in case bypassing the USB connection, which I do not
// think uses the RTS, CTS at all, so left NULL.
// My implementation leaves the Port B USART pins unused
urtPortMap urtSysPort = {USART2,1,{GPIOA,2},{GPIOA,3},{NULL,0},{NULL,0}};
urtPortMap urtPort1   = {USART1,1,{GPIOA,9},{GPIOA,10},{NULL,11},{NULL,12}};
urtPortMap urtPort2   = {USART2,1,{GPIOA,2},{GPIOA,3},{GPIOA,0},{GPIOA,1}};
urtPortMap urtPort3   = {0};
urtPortMap urtPort4   = {0};

USART_TypeDef *  urtSys = NULL;

// Initialize all my standard values and services
int nucInit(nucFeatures feat)
{
  utiQLOG("Starting Nucleo G031K8...");

  if(feat | nucFast)
  {
    //Set up PLL for 64 MHz
    _CLOCK_PLL_To_40();
    utiQLOG("Set System Clock to 40 MHz...");
  }

  if(feat | nucSysTick)
  {
    //Initialize SysTick Server
    if(!stkInit(1000)) // 1 ms Ticks
      utiQLOG("Initialized SysTick Service at 1 ms intervals...");
  }

  if(feat | nucGPIO)
  {
    //Initialize GPIO stuff
    //To do: any way to gracefully return an error from this?
    gpiInit(gpiUserLed, gpieOutput, gpieNoPull, gpieVeryLow, gpiePushPull, 0);
    utiQLOG("Initialized User LED...");
  }
    //Init waveform service and throw three blinks of the LED to say we're awake
  if(feat | nucWaveform)
  {
    wavInit(1);
    wavRegister(gpiUserLed, 250, "-_5");
    utiQLOG("Initialized Waveform Service...");
  }

  if(feat | nucButtons)
  {
    //Initialize button server to read buttons at 10 msec intervals for debouncing
    btnInit(10);
    utiQLOG("Intialized Button Service...");
  }

  if(feat | nucUSART)
  {
    //Initialize System USART
    if ((urtSys = urtInit(urtSysPort,urte38400,urteDuplex)))//Check for null return
      utiQLOG("Initialized System USART to 38400 baud...");
  }

  if(feat | nucWatchDog)
  {
    //Proof of life...
    //Start 1 Hz watchdog on (probably) PA0
    //should be one edge every 500 ms
    nucWatchDogSlot = wavRegister(gpiWatchDogPin, 500, "_-");
    if(nucWatchDogSlot >= 0) utiQLOG("Initialized 1 Hz Watchdog...");
  }
  
  return 0;
}
