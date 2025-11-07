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

#ifndef UTILH
#define UTILH

#include <stm32g031xx.h>
#include <stdint.h>
#include <string.h> //For NULL, maybe SUCCESS

/** Macros **/
#define utiNOPSMS 1145//NOPs per ms (empirical)

//Function macros for generating masks
//1-bit fields
#define OMASK(bit) (1u << (bit))
#define AMASK(bit) (~(OMASK(bit)))
#define VMASK(bit,val) ((val) << (bit))
//2-bit fields
#define OMASK2(fld) (3u << 2*(fld))
#define AMASK2(fld) (~(OMASK2(fld)))
#define VMASK2(fld,val) ((val) << (2*(fld)))
//3-bit fields
#define OMASK3(fld) (7u << 3*(fld))
#define AMASK3(fld) (~(OMASK3(fld)))
#define VMASK3(fld,val) ((val) << (3*(fld)))
//4-bit fields
#define OMASK4(fld) (15u << 4*(fld))
#define AMASK4(fld) (~(OMASK4(fld)))
#define VMASK4(fls,val) ((val) << (4*(fld)))

/** Type Definitions **/

//Some type shorthands I tend to use.
typedef uint8_t byte;
typedef uint32_t word;
typedef uint32_t uint;

//return values (mostly errors)
typedef enum
{
  utieSuccess = 0
} utiRetVal;

//Different types of Log messages
typedef enum
{
  utieLogMessage,
  utieLogEvent,
  utieLogWarning,
  utieLogError
} utiLogType;

//Different ways to handle an error
//Using bit flags to allow multiple handlers.
typedef enum
{
  utieErrReturn = 0, //This is my default, will always return unless hang
  utieErrHang = 1,
  utieErrSOS = 2,
  utieErrUSART = 4,
  utieErr7Seg = 8
} utiErrorHandler;

int utiDelay(int ms); //Basic busy-wait delay, millisec scale.
int utiNOPs(int nops); //Basic busy-wait delay, microsec(ish) scale.
int utiError(int errNumber, char const * const szUnit, 
              char const * const szMessage, utiErrorHandler handler); //Error handler
int utiLog(utiLogType type, char const * const szUnit, 
              char const * const szMessage); //Logging facility

#endif