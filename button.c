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

  return btneSuccess;
}

//Add a button to the server.  Returns either a negative error or slot the button is in
int btnRegister(gpiPin gp, btnFunc handler, btnTrigger trigger)
{
  //Find an available slot
  //Initialize it
  return 0;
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




