// USART Library
//
// Functions to perform basic async subset of USART operations
//
// Simon Walker
// Created September 2024, initial build, ported from STM32L476 version
//
// Version 1.0
// 
///////////////////////////////////////////////////////////////////////

#ifndef _USART_Lib
#define _USART_Lib

#include "stm32g0xx.h"

// non-generic version of port init
// NOTE: assumes USART2 on PA2/PA3
void _USART_Init_USART2 (long bus_rate, long baud_rate);

// generic blocking TxByte function
void _USART_TxByte (USART_TypeDef * pUSART, unsigned char data);

// generic non-blocking RxByte function
int _USART_RxByte (USART_TypeDef * pUSART, unsigned char * pData);

#endif
