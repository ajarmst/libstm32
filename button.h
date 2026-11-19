#ifndef BUTTONH
#define BUTTONH

#include "util.h"
#include "gpio.h"

/*** Constants ***/

#define btnSLOTS 5 //Number of discrete button slots for server

/*** Types ***/

typedef int(*btnFunc)(void *);

typedef enum
{
  btnrSuccess = 0,
  btnrFailure = -1, //Generic or unknown failure
  btnrErrNoServer = -2,
  btnrErrNoSlotsAvailable = -3,
  btnrErrInvalidGPIO = -4
}btnRetVal;

typedef enum
{
  btneNone = 0,
  btneLeading = 1,
  btneTrailing = 2,
  btneBothEdges = 3//Not sure anyone needs this.
} btnEdge;

//Information about a button and state.  A null GPIO port indicates no button.
//Null handler or trigger indicates do nothing but track button state, no event triggering.
typedef struct
{
  gpiPin pin; //GPIO pin button is connected to
  btnFunc handler; //Function to call if the specified event happents
  btnEdge edge:2; //Which edge(s) to trigger the function on
  void * argument; //Argument to pass the handler when called
  byte state:1; //Debounced state of switch (high or low at port)
  byte last:1; //Most recent (but one) reading of button state (for debounce)
}btnButton;

/*** Extern Variables ***/


//Keep track of which systick server slot the button server is occupying
//initialized to -1, it's also an indicator if the button server is running.
extern int btngSystickSlot;

//Set of waveforms that can be served.
extern btnButton btngButtons[btnSLOTS];

/*** Declarations ***/
//Initialize the button server by registering it with my systick server
//period is integral number of systick ticks before checking buttons, typically 10 
//(or check the buttons every 10 systicks). Duration should be appropriate for debouncing
int btnInit(uint period);

//Add a button to the server.  Returns either a negative error or slot the button is in
int btnRegister(gpiPin gp, btnEdge edge, btnFunc handler, void * argument);

//My button service, typically added to the systick server with 
// appropriate frequency for software debouncing resolution 
// (5-10 ms)
int btnServer(void *);

//TODO: These implementations.
int btnCtrl(int index, int command); //Bit flag commands to control an individual button
int btnSvcCtl(int command); //Bit flag commands to control the Buttons service.

//Helper Macros
//Get current state of a button
#define btnSTATE(btnNum) btngButtons[(btnNum)].state

#endif