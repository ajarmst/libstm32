#ifndef STM32G0H
#define STM32G0H 

//Settings, configuration and includes for the STM32G0 series

//Force including this header (as I am trying) seems to break
//the order of header evaluation, and I get an error on this
//undefined macro

#ifndef __has_builtin
#define __has_builtin(x) 0
#endif

#include <stm32g0xx.h>

#endif