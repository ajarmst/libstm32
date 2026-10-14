#include "nucleog0B1re.h"
#include "util.h"
#include "gpio.h"
#include "usart.h"
#include "clock.h"
#include "systick.h"
#include "waveform.h"
#include "button.h"

//Standard Error Handlers and Logging
//Default handlers, used for Q macros, my own calls
int utiDfltErrHandler = utieConsole | utieSOS | utieHang;
int utiDfltLogChannel = uticConsole | uticUSART;

//Hardware defined settings for various libraries
gpiPin gpiUserLed = {GPIOA, 5};
gpiPin gpiUserBtn = {GPIOC, 13};
gpiPin gpiWatchDogPin = {GPIOA, 0};

int nucWatchDogSlot = -1; //If we start watchdog, its Wave server slot is here.

//Fields: USART, AltFunc number, 4 pins (Tx,Rx,CTS,RTS) 
//        (null port means pin not supported).
// urtSysPort is the one connected to the USB, usart2
// My implementation leaves the Port B USART pins unused
urtPort urtSysPort = {USART2,1,{GPIOA,2},{GPIOA,3},{NULL,0},{NULL,0}};
urtPort urtPort1   = {USART1,1,{GPIOC,4},{GPIOC,5},{NULL,0},{NULL,0}};
urtPort urtPort2   = {USART2,1,{GPIOA,2},{GPIOA,3},{NULL,0},{NULL,0}};
urtPort urtPort3   = {0};
urtPort urtPort4   = {0};
urtPort urtPort5   = {0};
urtPort urtPort6   = {0};

// Initialize all my standard values and services
int nucInit(nucFeatures feat)
{
  utiQLOG("Starting Nucleo G0B1RE...");

  //Most of the features are complementary, however, use of things
  //like nucAll might have multiple speeds specified.  In such cases,
  //we will default to whichever is slowest.
  if(feat & nucSlow)
  {
    //Set up PLL for 40 MHz
    _CLOCK_PLL_To_40();
    utiQLOG("Set System Clock to 40 MHz...");
  }
  else if(feat & nucFast){
    //Set up PLL for 64 MHz
    _CLOCK_PLL_To_64();
    utiQLOG("Set System Clock to 64 MHz...");
  } //TODO: At the moment, "minimum" would be defaults.  Fix this after new clock library done.

  if(feat & nucSysTick)
  {
    //Initialize SysTick Server
    if(!stkInit(1000)) // 1 ms Ticks
      utiQLOG("Initialized SysTick Service at 1 ms intervals...");
  }

  if(feat & nucGPIO)
  {
    //Initialize GPIO stuff
    //To do: any way to gracefully return an error from this?
    gpiInit(gpiUserLed, gpimOutput, gpipNoPull, gpisVeryLow, gpioPushPull, 0);
    utiQLOG("Initialized User LED...");
  }
   
  if(feat & nucWaveform)
  {
   //Init waveform service and throw five blinks of the LED to say we're awake
    wavInit(1);
    wavRegister(gpiUserLed, 250, "-_5");
    utiQLOG("Initialized Waveform Service...");
  }

  if(feat & nucButtons)
  {
    //Initialize button server to read buttons at 10 msec intervals for debouncing
    btnInit(10);
    utiQLOG("Intialized Button Service...");
  }

  if(feat & nucUSART)
  {
    //Initialize System USART
    if ((urtInit(&urtSysPort,urtb38400,urtf8n1,urtoDuplex)))//Check for null return
      utiQLOG("Initialized System USART to 38400 baud, 8N1...");
  }

  if(feat & nucWatchDog)
  {
    //Proof of life...
    //Start 1 Hz watchdog on (probably) PA0
    //should be one edge every 500 ms
    nucWatchDogSlot = wavRegister(gpiWatchDogPin, 500, "_-");
    if(nucWatchDogSlot >= 0) utiQLOG("Initialized 1 Hz Watchdog...");
  }
  
  return 0;
}
