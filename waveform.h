#ifndef WAVEFORMH
#define WAVEFORMH

#include "gpio.h"

/*** Constants ***/

//Below settings deprecated in favour of memory efficiency.
//#define wavBUFFSIZE 256 //Max number of segments of a waveform
//#define wavSLOTS 10 //Number of discrete waveform slots for server
//TODO:  Move this and other 
#define wavBUFFSIZE 64 //Max number of segments of a waveform
#define wavSLOTS 5 //Number of discrete waveform slots for server
#define wavszSOS "-_-_-_---_---_---_-_-_-_______" //Waveform: Morse SOS

/*** Types ***/

//Return values
typedef enum
{
  wavrSuccess = 0,
  wavrFailure = -1, //Generic or unknown failure
  wavrNoSysTick = -2
} wavRetVal;

//One waveform, served asyncronously using systick.
typedef struct
{
  gpiPin pin; //Which pin
  int period; //Scale - 1 means one systick count per element
  int index; //where is it on its waveform (which character is next?)
  char szWave[wavBUFFSIZE]; //elements: _ is low, anything (but 0) is high
} wavWaveform;

//Keep track of which systick server slot the waveform server is occupying
//initialized to -1, it's also an indicator if waveforms is running.
extern int wavgSystickSlot;

//Set of waveforms that can be served.
extern wavWaveform wavgWaveforms[wavSLOTS];

//Iterate through a string, one character per call, and set a pin according to the character 
//(_ is low -,=,^ are all high).
//Every time you call this, it will do the index character's state (high or low), then wrap
//returns the next index value.  Should automatically wrap to first if you pass the null back
//Call this inside a timed loop to generate a waveform that can change state each tick
//DOES NOT INITIALIZE PORT
int wavStep(int index, gpiPin gp, char const * const szWave);

//Initialize the waveform server by registering it with my systick server
//period is integral number of systick ticks per wave tick, typically 1 
//(or a wave tick per 1 systick).  Waveform event rate is a multiple of systick
int wavInit(uint period);

//Add a waveform to the server
int wavRegister(gpiPin gp, uint period, char const * szWave);

//My waveform service, added to the systick server with freq 1 (assumption is that
//systick will be 1 ms interval).
int wavServer(void * val);

//TODO: These implementations.
int wavCtrl(int index, int command); //Bit flag commands to control an individual wave
int wavSvcCtl(int command); //Bit flag commands to control the Waveform service.

#endif