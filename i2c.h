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


//Initialize a particular I2C module (eg. I2C1)
int i2cInit(I2C_TypeDef* port, i2cSpeed spd);
//Send bytes to an address
int i2cWrite(I2C_TypeDef* port, byte address, byte length, byte* data, i2cEnd end);
//Retrieve bytes from an address
int i2cRead(I2C_TypeDef* port, byte address, byte length, byte* data, i2cEnd end);
//Helper that waits for i2c input to arrive, reports errors as needed
int i2cWaitRead(I2C_TypeDef *port, uint ready); //AI assisted
//Helper to clean up error states on bus, error value included in call to permit chaining to caller
int i2cClean(I2C_TypeDef *port);

#endif