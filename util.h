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

/** Type Definitions **/

//Some type shorthands I tend to use.
typedef uint8_t byte;
typedef uint32_t word;
typedef uint32_t uint;

int utiDelay(int count); //Basic busy-wait delay.

#endif