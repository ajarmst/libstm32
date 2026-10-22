#ifndef NUCLEOG031K8H
#define NUCLEOG031K8H

#include <stddef.h>
#include <stdint.h>
#include <stm32g031xx.h>
#include "stm32g031.h"
#include "util.h"
#include "clock.h"
#include "systick.h"
#include "gpio.h"
#include "usart.h"
#include "button.h"
#include "waveform.h"
#include "synthbus.h"

//Variables

extern int nucWatchDogSlot;

//Types

typedef enum nucSpeed
{
  nucMinimum = 0,
  nucSlow = 1, //Use LSI Clock 
  nucFast = 2 //Use PLL for Max Speed
} nucSpeed;


//FIXME: Consider spliting speed into seperate enums.
typedef enum //Bitfield for features to enable
{
  nucSysTick = 1, //Initialize SysTick 1 ms server
  nucWaveform = 2 | nucSysTick, //Initialize Waveform server
  nucButtons = 4 | nucSysTick, //Initialize Buttons server
  nucServices = nucButtons | nucWaveform | nucSysTick, //All systick services
  nucUSART = 8, //System USART
  nucGPIO = 16, //GPIO, initialize System LED, buttons if available
  nucWatchDog = 32 | nucGPIO | nucWaveform | nucSysTick, //GPIO watchdog signal on one pin
  //FIXME: Maybe nucAll should just default to fast. 0xFE
  nucAll = 0xFF//
}nucFeatures;

//Function Declarations

int nucInit(nucSpeed speed, nucFeatures feat); // Initialize all my standard values and services

#endif