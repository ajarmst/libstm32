#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include "systick.h"
#include "waveform.h"

/*** Extern Definitions ***/

//Keep track of which systick server slot the waveform server is occupying
//initialized to -1, it's also an indicator if waveforms is running.
int wavgSystickSlot = -1;
//Set of waveforms that can be served.
wavWaveform wavgWaveforms[wavSLOTS] = {{{NULL,0},0,0,""}};

//Useful for stepping through a bitbang waveform as part of a timed loop,
//one step per loop. Does not require the use of timers and interrupts, 
//but requires you to manage your own state (original version used a 
//static, but that shared state meant I could only have one waveform
//This version accepts the index of the one to set, and returns the 
//index of the next one.
int wavStep(int index, gpiPin gp, char const * const szWave)
{
  if (index >= strlen(szWave)) index = 0; //Past the end, start over

  switch(szWave[index])
  {
    case '_':
      gpiDo(gp, gpiaClear);
      break;
    case '-' : case '^' : case '=' :
      gpiDo(gp, gpiaSet);
      break;
    default: //Do nothing
      break;
  }
  return (index++);
}

//Initialize the waveform server by registering it with my systick server
//period is integral number of systick ticks per wave tick, typically 1 
//(or a wave tick per 1 systick).  Waveform event rate is a multiple of systick
//TODO: Change this to take a period in ms, then calculate it from actual speed
int wavInit(uint period)
{
  //If systick ain't already started, none of this will work
  if (!stkgTickFreq) return utiQERROR(wavrNoSysTick, "Systick service unavailbale.");
  //Now, we just register our server with systick, to fire every period ticks:
  //  this returns the slot my server is running in, a -ve in there means not running
  wavgSystickSlot = stkRegisterEvent(wavServer, 0, period);
  return gpirSuccess;
}

//Add a waveform to the server
//Assumes pin already set up as output!
int wavRegister(gpiPin gp, uint period, char const * szWave)
{
  int slotNumber = 0;

  //Is there a thing that can run this?
  if(wavgSystickSlot < 0) // Never initialized, or an error
    return utiError(gpirErrNoWaveformServer, CONTEXT, __PRETTY_FUNCTION__, 
        "Waveform server not registered with systick.", utieReturn);
    
  //Do I even need a a slot? 
  if(!szWave || !period) // Nothing to do with these
    return utiError(gpirErrInvalidArguments, CONTEXT, __PRETTY_FUNCTION__, 
        "Invalid waveform or period specification.", utieReturn);

  //Find the first available slot
  while(slotNumber < wavSLOTS && wavgWaveforms[slotNumber].period) slotNumber++;
  if (slotNumber >= wavSLOTS) return utiError(gpirErrNoSlotsAvailable, CONTEXT, __PRETTY_FUNCTION__, 
      "No Waveform slots available.", utieReturn);

  //Otherwise, I'm clear to add this (I found a slot with period 0, meaning disabled)
  //Can't just assign, because string.

  //First, initialize the pin as output
  gpiOUTPUT(gp.Port,gp.Pin);
  wavgWaveforms[slotNumber].pin = gp;
  wavgWaveforms[slotNumber].period = period;
  wavgWaveforms[slotNumber].index = 0; //Start with the first value
  strncpy(wavgWaveforms[slotNumber].szWave,szWave,wavBUFFSIZE);

  return slotNumber;
}

//My systick service val is currently ignored.  The function signature for systick
//events allows an argument that I don't currently need.
//Algorithm here is simple.  Iterate throught the waveforms (with non-zero periods)
//if the period is an even divisor of the current number of waveform events, do
//the next one.

int wavServer(void * val)
{
  //Uses a hex value to count down up to n iterations.  So, ending in B would mean cyle 11 times
  //TODO: Should be easy to add a feature that allows us to chain these: "-_5---_3" would
  //      be 5 short pulses followed by three long. Use a pointer walk.
  //TODO: After the one above, think about writing a DSL for waveforms.  That would be fun.
  static int count = 0; //To keep track of how many cycles we've been through
  for(int i = 0; i < wavSLOTS; ++i)
  {
    if(wavgWaveforms[i].period &&  //If period is 0, means ignore
       !(count % wavgWaveforms[i].period) && //Time to do an event
       wavgWaveforms[i].szWave[0] && // There has to be at least one char in string
       !isxdigit(wavgWaveforms[i].szWave[0])) //The first character isn't a counter
      {
        //Handle special characters at the index point
        switch(wavgWaveforms[i].szWave[wavgWaveforms[i].index])
        {
          case 0: // I hit the end of the string! Go back to the beginning
            wavgWaveforms[i].index = 0; //Repeat wave
            break;
          //'1' included below, because the cycle always decrements *after* 
          //sending the waveform, both '1' and '0' mean do it once.
          case '1' : case '0': case 'X': //We're done.  Stop here
            wavgWaveforms[i].index = 0;
            wavgWaveforms[i].period = 0; //Shut off (checked at bottom of routine)
            break;

          case '2' : case '3' : case '4' : //Just decrement this value and repeat
          case '5' : case '6' : case '7' : case '8' : 
          case '9' : case 'b' : case 'B' :
          case 'c' : case 'C' : case 'd' : case 'D' :
          case 'e' : case 'E' : case 'f' : case 'F' :  
            wavgWaveforms[i].szWave[wavgWaveforms[i].index]--; //decrement ascii;
            wavgWaveforms[i].index = 0; //Repeat wave
            break; 

          case 'a' : case 'A' : //This particular one doesn't decrement correctly in ascii
            wavgWaveforms[i].szWave[wavgWaveforms[i].index] = '9'; //decrement ascii;
            wavgWaveforms[i].index = 0; //Repeat wave
            break;

          default: //Do nothing
            break;
        }         
        //Make sure I didn't just shut this one off
        if(wavgWaveforms[i].period)
        {
          //Check the character at my current index to see if the pin should go hi or lo
          //TODO: Hard coded values bad.  Fix this.
          if(wavgWaveforms[i].szWave[wavgWaveforms[i].index] == '_') //low
            gpiDo(wavgWaveforms[i].pin, gpiaClear);
          else if (strchr("=-^",wavgWaveforms[i].szWave[wavgWaveforms[i].index])) //high
            gpiDo(wavgWaveforms[i].pin, gpiaSet);
          //else //Do nothing
            //gpiDo(wavgWaveforms[i].pin, gpiaSet);
          wavgWaveforms[i].index++; //next part of wave
        }
      }
  }
  //Increment my count
  count++;
  return wavrSuccess;
}