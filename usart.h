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

#ifndef USARTH
#define USARTH

#include "gpio.h"
#include <stddef.h>

///////////////////////////////////////////////////////////////////////
// CMPE2150 - 1251 Standard Interface
///////////////////////////////////////////////////////////////////////

#define _USART_BUFFSIZE 256
#define _USART_ROWS 28
#define _USART_COLS 80

typedef enum
{
  _USART_RX_ENFORCE_ANY,    // permit any printable character
  _USART_RX_ENFORCE_DIGIT,  // permit only 0-9
  _USART_RX_ENFORCE_HEX     // permit only 0-9,a-f,A-F
} _USART_RX_ENFORCE;

// non-generic version of port init
// NOTE: assumes USART2 on PA2/PA3
void _USART_Init_USART2 (long bus_rate, long baud_rate);

// non-generic version of port init
// NOTE: assumes USART1 on PA9/PA10
void _USART_Init_USART1 (long bus_rate, long baud_rate);

// generic blocking TxByte function
void _USART_TxByte (USART_TypeDef * pUSART, char data);

// generic non-blocking RxByte function
int _USART_RxByte (USART_TypeDef * pUSART, char * pData);

// transmit the NUL terminated string one character at a time with _USART_TxByte
void _USART_TxString (USART_TypeDef * pUSART, char * pStr);

// use escape sequences to place the cursor at the specified position
// this is the \x1B[Y;XH form with formatted argument replacement (sprintf)
void _USART_GotoXY (USART_TypeDef * pUSART, int iCol, int iRow);

// use _USART_GotoXY and _USART_TxString to place the string
void _USART_TxStringXY (USART_TypeDef * pUSART, int iCol, int iRow, char * pStr);

// use an escape sequence to clear the terminal
void _USART_ClearScreen (USART_TypeDef * pUSART);

// generic version of RxByte (blocking)
char _USART_RxByteB (USART_TypeDef * pUSART);

// advanced:
// input up to (iBufferLength - 1) characters from the terminal
// supports backspace editing
// remote echo is used for accepted characters except enter
// if the user hits 'enter' the function will return (possibly with fewer characters)
// entry is NUL terminated at the end-of-input position
// buffer must be declared in calling scope, and must allocate at least iBufferLength bytes
// enforce type will limit character entry to specified values
int _USART_RxString (USART_TypeDef * pUSART, char * pTargetBuffer, unsigned short iBufferLength, 
      _USART_RX_ENFORCE EnforceType);

///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////

#define urtBUFFSIZE 256
#define urtROWS 28
#define urtCOLS 80

#define ESC "\x1b"
#define CRLF "\r\n"
#define urtCURSOR(row, col) ESC "[" #row ";" #col "H"
#define urtCOLOUR(clr) ESC "[" #clr "m"
#define urtRESET ESC "[0m" //Reset colour to system normal
#define urtHOME ESC "[H"
#define urtCLS ESC "[2J" ESC "[H"

#define urtBLACK   urtCOLOUR(30)
#define urtRED     urtCOLOUR(31)
#define urtGREEN   urtCOLOUR(32)
#define urtYELLOW  urtCOLOUR(33)
#define urtBLUE    urtCOLOUR(34)
#define urtMAGENTA urtCOLOUR(35)
#define urtCYAN    urtCOLOUR(36)
#define urtWHITE   urtCOLOUR(37)

typedef enum
{
  urteSuccess = 0,
  urteErrInvalidArgument = -1,
  urteErrInitialization = -2, 
  urteErrInvalidUSART = -3
} urtRetVal;

typedef enum
{
  urte9600 = 9600l,
  urte14400 = 14400l,
  urte19200 = 19200l,
  urte38400 = 38400l,
  urte115200 = 115200l
} urtBaud;

//Bitflags with combinations. Allows us
//to simply test for bits at 1,2,4 to see
//which combos of TX,RX,{CTS + RTS}
typedef enum
{
  urteDisabled = 0, //Tells system to shut off the pins?
  urteTx = 1,
  urteRx = 2,
  urteDuplex = 3, //Tx and Rx
  urteCTS = 4,
  urteRTS = 8,
  urteControl = 12, //CTS and RTS (both)
  urteFull = 15 //all four
} urtOptions;

//Structure to store which gpiPins map to 
//USART device connections. Declared in hardware
//specific headers. Null in USART indicates no such
//USART.  Null in gpiPin.port indicates that pin not
//supported this USART. Theoretically, all the information
//to bare-metal bring a generic USART1 or USART2 up on
//that particular hardware (Except clock, for now)
//TODO: Add register, bit for starting clock?
typedef struct
{
  USART_TypeDef* USART;
  int altFunc; //Alternate function number
  gpiPin Tx;
  gpiPin Rx;
  gpiPin CTS;
  gpiPin RTS;
} urtPortMap;

//Returns true iff char matches criteria
typedef int (*urtFilter)(char);

//The system USART port 
extern urtPortMap urtSysPort;
//others may get defined in hardware headers

//Pointer to the system USART(the one connected to the USB port, in general)
//used as a shorthand after configured using above.
//A null would mean no such USART available 
extern USART_TypeDef * urtSys;
//Standard USART definitions.  Probably won't use all of these.
extern urtPortMap urtPort1;
extern urtPortMap urtPort2;
extern urtPortMap urtPort3;
extern urtPortMap urtPort4;

USART_TypeDef * urtInit(urtPortMap port, urtBaud baud, int options); //Initialize usart to baud
int urtTxByte(USART_TypeDef * usart, char val); //Send one byte to usart (blocks)
int urtTxSz(USART_TypeDef * usart, char const * szVal); //Send string to usart (blocks)
char urtRxByte(USART_TypeDef * usart); //Non-blocking recieve byte 
char urtRxByteB(USART_TypeDef * usart); //Blocking recieve byte
int urtRxSz(USART_TypeDef * usart, char * szBuffer, size_t BuffSize, urtFilter filter); //Recieve filtered string

#endif
