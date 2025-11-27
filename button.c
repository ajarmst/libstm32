#include "button.h"

//Keep track of which systick server slot the button server is occupying
//initialized to -1, it's also an indicator if the button server is running.
int btngSystickSlot = -1;

//Set of buttons that are being served.
btnButton btngButtons[btnSLOTS] = {0};

/*** Declarations ***/
//Initialize the button server by registering it with my systick server
//period is integral number of systick ticks before checking buttons, typically 10 
//(or check the buttons every 10 systicks). Duration should be appropriate for debouncing
int btnInit(uint period)
{
  //If systick ain't started, let's start it with a 1 ms period
  if (!stkgTickFreq) stkInit(1000); //1 kHz == 1ms period
  //Now, we just register our server with systick, to fire every period ticks:
  //  this returns the slot my server is running in, a -ve in there means not running
  btngSystickSlot = stkRegisterEvent(btnServer, 0, period);
  return btneSuccess;
}

//Add a button to the server.  Returns either a negative error or slot the button is in
int btnRegister(gpiPin gp, btnTrigger trigger, btnFunc handler, void* argument)
{
  //Slot number to insert into, assuming I can find an empty one
   int slotNumber = 0;

  //Do I even have a valid port?
  if(!gp.Port) return utiError(btneErrInvalidGPIO, CONTEXT, __PRETTY_FUNCTION__,
        "Button GPIO port invalid.", utieErrReturn);

  //Is there a thing that can run this?
  if(btngSystickSlot < 0) // Never initialized, or an error
    return utiError(btneErrNoServer, CONTEXT, __PRETTY_FUNCTION__, 
        "Button server not registered with systick.", utieErrReturn);

  //Find the first available slot (a null pin port indicates unused)
  while(slotNumber < btnSLOTS && btngButtons[slotNumber].pin.Port) slotNumber++;
  if (slotNumber >= btnSLOTS) return utiError(btneErrNoSlotsAvailable, CONTEXT, __PRETTY_FUNCTION__, 
      "No button slots available.", utieErrReturn);

  //Otherwise, I'm clear to add this (I found a slot with null port, meaning disabled)
  btngButtons[slotNumber].pin = gp;
  btngButtons[slotNumber].handler = handler; // May be null (means do nothing)
  btngButtons[slotNumber].trigger = trigger; // May be zero (means do nothing)
  btngButtons[slotNumber].argument = argument; //Argument to pass to handler
  btngButtons[slotNumber].last = 0; //Assume previous state of zero

  //Now, we're going to fire up the pin and load the initial value into the current state.
  gpiINPUT(gp.Port,gp.Pin); //Initialize port pin as input with default settings.
  btngButtons[slotNumber].state = gpiRead(btngButtons[slotNumber].pin);
  
  //In case the calling scope wants to keep a reference to this button
  return slotNumber;
}

//My button service, typically added to the systick server with 
// appropriate frequency for software debouncing resolution 
// (5-10 ms)
int btnServer(int val)
{
  byte readState; //Current state as read
  //Check through each button in turn
  for(int slot = 0; slot < btnSLOTS; slot++)
  {
    //Get the current pin state
    readState = gpiRead(btngButtons[slot].pin);
    //Now we do our basic button state machine, of which new state
    //and event calls depend on current state, last state, and the state 
    //we just read
    if(btngButtons[slot].state) //Currently in a "1" state
    {
      if(btngButtons[slot].last) // Last time, I got a 1
      {
        if(readState) //I just got a 1 (111)
        {
          //Nothing to do, we're just staying a 1
          btngButtons[slot].state = 1;
          btngButtons[slot].last = 1;
          //This is a high state, call handler if needed
          if(btngButtons[slot].handler && btngButtons[slot].trigger & btneHigh)
            btngButtons[slot].handler(btngButtons[slot].argument);
        }
        if(!readState) //I just got a 0 (110)
        {
          //Might be the first part of a state change, have to wait, though
          btngButtons[slot].state = 1;
          btngButtons[slot].last = 0;
          //This is a high state, call handler if needed
          if(btngButtons[slot].handler && btngButtons[slot].trigger & btneHigh)
            btngButtons[slot].handler(btngButtons[slot].argument);
        }
      }
      else //Last time, I got a 0
      {
        if(readState) //I just got a 1 (101)
        {
          //Just noise, not long enough to pass debounce, ignore
          btngButtons[slot].state = 1;
          btngButtons[slot].last = 1;
          //This is a high state, call handler if needed
          if(btngButtons[slot].handler && btngButtons[slot].trigger & btneHigh)
            btngButtons[slot].handler(btngButtons[slot].argument);
        }
        else //I just got a 0 (100)
        {
          //Detected a state transition from 1->0
          btngButtons[slot].state = 0;
          btngButtons[slot].last = 0;
          //This is a low state, call handler if needed
          if(btngButtons[slot].handler && btngButtons[slot].trigger & btneLow)
            btngButtons[slot].handler(btngButtons[slot].argument);
          //This is a trailing edge transition, call handler if needed
          if(btngButtons[slot].handler && btngButtons[slot].trigger & btneTrailing)
            btngButtons[slot].handler(btngButtons[slot].argument);
        }
      }
    }
    else //Currently in a "0" state
    {
      if(btngButtons[slot].last) // Last time, I got a 1
      {
        if(readState) //I just got a 1 (011)
        {
          //Detected a state change from 0->1
          btngButtons[slot].state = 1;
          btngButtons[slot].last = 1;
          //This is a high state, call handler if needed
          if(btngButtons[slot].handler && btngButtons[slot].trigger & btneHigh)
            btngButtons[slot].handler(btngButtons[slot].argument);
          //This is a leading edge transition, call handler if needed
          if(btngButtons[slot].handler && btngButtons[slot].trigger & btneLeading)
            btngButtons[slot].handler(btngButtons[slot].argument);
        }
        else //I just got a 0 (010)
        {
          //Treat as noise, too brief to count as a proper transition
          btngButtons[slot].state = 0;
          btngButtons[slot].last = 0;
          //This is a low state, call handler if needed
          if(btngButtons[slot].handler && btngButtons[slot].trigger & btneLow)
            btngButtons[slot].handler(btngButtons[slot].argument);
        }
      }
      else //Last time, I got a 0 
      {
        if(readState) //I just got a 1 (001)
        {
          //Might be the first part of a state change, have to wait, though
          btngButtons[slot].state = 0;
          btngButtons[slot].last = 1;
          //This is a low state, call handler if needed
          if(btngButtons[slot].handler && btngButtons[slot].trigger & btneLow)
            btngButtons[slot].handler(btngButtons[slot].argument);
        }
        else //I just got a 0 (000)
        {
          //Nothing's happening
          btngButtons[slot].state = 0;
          btngButtons[slot].last = 0;
          //This is a low state, call handler if needed
          if(btngButtons[slot].handler && btngButtons[slot].trigger & btneLow)
            btngButtons[slot].handler(btngButtons[slot].argument);
        }
      }
    }
  }
  return btneSuccess;
}




