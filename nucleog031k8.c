#include "nucleog031k8.h"
#include "util.h"

//Standard Error Handlers and Logging
//Default handlers, used for Q macros, my own calls
int utiDfltErrHandler = utieConsole | utieSOS | utieHang;
int utiDfltLogChannel = uticConsole | uticUSART;

//Hardware defined settings for various libraries
gpiPin gpiUserLed = {GPIOC, 6};
gpiPin gpiWatchDogPin = {GPIOA, 0};

int nucWatchDogSlot = -1; //If we start watchdog, its Wave server slot is here.

const long  clkLIMITSYSCORE = 64000000; //Max speed for system core clock
const long  clkLIMITLOWVOLT = 16000000; //Highest speed at VOS 2
const long  clkLIMITVOS1WS0 = 24000000; //Highest speed: VOS 1 for 0 Wait States
const long  clkLIMITVOS1WS1 = 48000000; //Highest speed: VOS 1 for 1 Wait States
const long  clkLIMITVOS1WS2 = 64000000; //Highest speed: VOS 1 for 2 Wait States
const long  clkLIMITVOS2WS0 =  8000000; //Highest speed: VOS 2 for 0 Wait States
const long  clkLIMITVOS2WS1 = 16000000; //Highest speed: VOS 2 for 1 Wait States
const long  clkLIMITVOS2WS2 =        0; //Highest speed: VOS 2 for 2 Wait States (not allowed)

//Min and Max values for dividers and multipliers in PLL system configuration settings.
const uint clkMINPLLM =  1u;
const uint clkMAXPLLM =  8u;

const uint clkMINPLLN =  8u;
const uint clkMAXPLLN = 86u;

const uint clkMINPLLP =  2u;
const uint clkMAXPLLP = 32u;

const uint clkMINPLLQ =  2u;
const uint clkMAXPLLQ =  8u;

const uint clkMINPLLR =  2u;
const uint clkMAXPLLR =  8u;

//Fields: USART, AltFunc number, 4 pins (Tx,Rx,CTS,RTS) 
//        (null port means pin not supported).
// urtSysPort is the one connected to the USB.
// Note that the same port is broken out with all four pins
// as urtPort2 in case bypassing the USB connection, which I do not
// think uses the RTS, CTS at all, so left NULL.
// My implementation leaves the Port B USART pins unused
urtPort urtSysPort = {USART2,1,{GPIOA,2},{GPIOA,3},{NULL,0},{NULL,0}};
urtPort urtPort1   = {USART1,1,{GPIOA,9},{GPIOA,10},{NULL,0},{NULL,0}};
urtPort urtPort2   = {USART2,1,{GPIOA,2},{GPIOA,3},{GPIOA,0},{GPIOA,1}};
urtPort urtPort3   = {0};
urtPort urtPort4   = {0};
urtPort urtPort5   = {0};
urtPort urtPort6   = {0};

// Initialize all my standard values and services
int nucInit(nucSpeed speed, nucFeatures feat)
{
  utiQLOG("Starting Nucleo G031K8...");

  switch(speed)
  {
    case nucDefault:
      //Just use defaults for now
      utiQLOG("Leaving System Clock at default 16 MHz...");
      break;

    case nucSlow:
      //Set up PLL for 40 MHz
      _CLOCK_PLL_To_40();
      utiQLOG("Set System Clock to 40 MHz...");
      break;

    case nucFast:
      //Set up PLL for 64 MHz
      _CLOCK_PLL_To_64();
      utiQLOG("Set System Clock to 64 MHz...");
      break;

    default:
      return utiQERROR(nucrInvalidArgument, "Unrecognized clock speed setting.");
  }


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
    if (!(urtInit(&urtSysPort,urtb115200,urtf8n1,urtoDuplex)))//Check for null return
      utiQLOG("Initialized System USART to 115200 baud, 8N1...");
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
