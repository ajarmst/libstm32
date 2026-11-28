////////////////////////////////////////////////////////////////////////
// 
// I²C library
//
////////////////////////////////////////////////////////////////////////

#ifndef I2CH
#define I2CH

#include "util.h"
#include <stm32g0xx.h>

typedef enum i2cRetVal
{
  i2crSuccess = 0,
  i2crFail = -1,  //Unspecified failure
  i2crInvalidArgument = -2,
  i2crNAK = -3,
  i2crStop = -4
} i2cRetVal;

typedef enum i2cSpeed
{
  i2csStandard,
  i2csFast,
  i2csFastPlus,
  i2csHigh,
  i2csUltra
} i2cSpeed;

typedef enum i2cEnd 
{
  i2ceSoftware = 0,
  i2ceHardware = 1
} i2cEnd;

//TODO:  Some notes on a planned upgrade
// (1) Modifiy i2c Init to include a 2-pin synthbus 
// (2) First convert those pins to GPIO, then use waveforms to clear bus (see Simon's code)
// (3) Then initialize as below.
// (4) Add some board and chip settings to identify things like typical I2C bus, available
// (5) Ones, etc.

//Initialize a particular I2C module (eg. I2C1)
int i2cInit(I2C_TypeDef* port, i2cSpeed spd);
//Send bytes to an address
int i2cWrite(I2C_TypeDef* port, byte address, byte length, byte* data, i2cEnd end);
//Retrieve bytes from an address
int i2cRead(I2C_TypeDef* port, byte address, byte length, byte* data, i2cEnd end);
//Helper that waits on ISR flags, returns appropriate error.  bit is bit mask on ISR.
int i2cWaitRead(I2C_TypeDef *port, uint bit);
//Helper to clean up error states on bus. Returns success if cleanup succeeds.
int i2cClean(I2C_TypeDef *port);

#endif