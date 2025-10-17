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
#define utiNOPSMS 571 //NOPs per ms (empirical)

//Function macros for generating masks
//1-bit fields
#define OMASK(bit) (1u << (bit))
#define AMASK(bit) ~(OMASK(bit))
//2-bit fields
#define OMASK2(fld) (3u << 2*(fld))
#define AMASK2(fld) ~(OMASK2(fld))
//3-bit fields
#define OMASK3(fld) (7u << 3*(fld))
#define AMASK3(fld) ~(OMASK3(fld))
//4-bit fields
#define OMASK4(fld) (15u << 4*(fld))
#define AMASK4(fld) ~(OMASK4(fld))

/** Type Definitions **/

//Some type shorthands I tend to use.
typedef uint8_t byte;
typedef uint32_t word;
typedef uint32_t uint;

//Different types of Log messages
typedef enum
{
  utieLogMessage,
  utieLogEvent
} utiLogType;

//Different ways to handle an error;
typedef enum
{
  utieHang,
  utieReturn
} utiErrorHandler;

int utiDelay(int ms); //Basic busy-wait delay, millisec scale.
int utiError(int errNumber, char const * const szUnit, 
              char const * const szMessage, utiErrorHandler handler); //Error handler
int utiLog(utiLogType type, char const * const szUnit, 
              char const * const szMessage); //Logging facility

#endif