// LIBNAME Library Header (Template Version 1.0)
//
// <library description here>
//
// AUTHOR
//
// Version History
// Created September CREATED_DATE, CREATE NOTES
// 
///////////////////////////////////////////////////////////////////////

#ifndef _util_Lib
#define _util_Lib

#include <stdint.h>
#include <stm32g030xx.h>

/** Macros **/
#define SUCCESS 0
#define utiNOPSMS 572 //NOPs per ms (empirical)

//Function macros for generating masks
#define OMASK(bit) (1u << (bit))
#define AMASK(bit) (OMASK(bit))

/** Type Definitions **/

//Some type shorthands I tend to use.
typedef uint8_t byte;
typedef uint32_t word;
typedef uint32_t uint;

int utiDelay(int count); //Basic busy-wait delay.
int utiError(int errNumber, char const * const szUnit, char const * const szMessage); //Error handler

#endif