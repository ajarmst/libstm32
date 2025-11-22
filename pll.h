#ifndef PLLH
#define PLLH

#include <util.h>

typedef struct
{
  uint N;
  uint M;
}pllSetting;



//Settings to be specified in a Nucleo header
extern pllSetting plleFast;
extern pllSetting plleMedium;
extern pllSetting plleSlow;

typedef enum
{
  plleSuccess = 0,
}pllRetVal;

#endif