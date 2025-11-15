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
int btnRegister(gpiPin gp, btnFunc handler, btnTrigger trigger, int argument)
{
  //Slot number to insert into, assuming I can find an empty one
   int slotNumber = 0;

  //Do I even have a valid port?
  if(!gp.Port) return utiError(btneErrInvalidGPIO, __PRETTY_FUNCTION__,
        "Button GPIO port invalid.", utieErrReturn);

  //Is there a thing that can run this?
  if(btngSystickSlot < 0) // Never initialized, or an error
    return utiError(btneErrNoServer, __PRETTY_FUNCTION__, 
        "Button server not registered with systick.", utieErrReturn);

  //Find the first available slot (a null pin port indicates unused)
  while(slotNumber < btnSLOTS && btngButtons[slotNumber].pin.Port) slotNumber++;
  if (slotNumber >= stkSLOTS) return utiError(btneErrNoSlotsAvailable, __PRETTY_FUNCTION__, 
      "No button slots available.", utieErrReturn);

  //Otherwise, I'm clear to add this (I found a slot with null port, meaning disabled)
  btngButtons[slotNumber].pin = gp;
  btngButtons[slotNumber].handler = handler; // May be null (means do nothing)
  btngButtons[slotNumber].trigger = trigger; // May be zero (means do nothing)
  btngButtons[slotNumber].argument = argument; //Argument to pass to handler
  btngButtons[slotNumber].last = 0; //Assume previous state of zero

  //Now, we're going to fire up the pin and load the initial value into the current state.
  gpiINPUT(gp); //Initialize port pin as input with default settings.
  btngButtons[slotNumber].state = gpiRead(btngButtons[slotNumber].pin);
  
  //In case the calling scope wants to keep a reference to this button
  return slotNumber;
}

//My button service, typically added to the systick server with 
// appropriate frequency for software debouncing resolution 
// (5-10 ms)
int btnServer(int val)
{
  //Check through each button in turn

  //Update State

  //Handle Even if Necessary

  return btneSuccess;
}




