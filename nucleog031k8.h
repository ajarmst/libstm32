#ifndef NUCLEOG031K8H
#define NUCLEOG031K8H

#include <stddef.h>
#include <stdint.h>
#include <stm32g031xx.h>
#include "util.h"
#include "clock.h"
#include "systick.h"
#include "gpio.h"
#include "usart.h"
#include "button.h"
#include "waveform.h"

//Variables

extern int nucWatchDogSlot;

//Types

typedef enum //Bitfield for features to enable
{
  nucMinimum = 0,
  nucSlow = 1, //Use LSI Clock 
  nucFast = 2, //Use PLL for Max Speed
  nucSysTick = 4, //Initialize SysTick 1 ms server
  nucWaveform = 8 | 4, //Initialize Waveform server (implies SysTick)
  nucButtons = 16 | 4, //Initialize Buttons server (implies SysTick)
  nucServices = 16 | 8 | 4, //All systick services
  nucUSART = 32, //System USART
  nucGPIO = 64, //GPIO, initialize System LED, buttons if available
  nucWatchDog = 192 | 64 | 8 | 4, //GPIO watchdog signal on one pin, implies GPIO, Waveform
  nucAll = 0xFF
}nucFeatures;

//Function Declarations

int nucInit(nucFeatures feat); // Initialize all my standard values and services

#endif