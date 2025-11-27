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

typedef enum //Bitfield for features to enable
{
  nucMinimum = 0,
  nucSlow = 1, //Use LSI Clock 
  nucFast = 2, //Use PLL for Max Speed
  nucSysTick = 4, //Initialize SysTick 1 ms server
  nucWaveform = 12, //Initialize Waveform server (implies SysTick) (actually 8)
  nucButtons = 20, //Initialize Buttons server (implies SysTick) (actually 16)
  nucServices = 28, //All systick services
  nucUSART = 32, //System USART
  nucGPIO = 64, //GPIO, initialize System LED, buttons if available
  nucWatchDog = 192, //GPIO watchdog signal on one pin, implies GPIO
  nucAll = 0xFF
}nucFeatures;

//Function Prototypes
int nucInit(nucFeatures feat); // Initialize all my standard values and services

#endif