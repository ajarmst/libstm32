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

#define urtBUFFSIZE 256 //Default size for string buffers
#define urtINTBUFFSIZE 256 //Default size for interrupt buffers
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
  urtrSuccess = 0,
  urtrInvalidArgument = -1,
  urtrInitialization = -2, 
  urtrInvalidUSART = -3
} urtRetVal;

typedef enum
{
  urtb9600 = 9600l,
  urtb14400 = 14400l,
  urtb19200 = 19200l,
  urtb38400 = 38400l,
  urtb115200 = 115200l
} urtBaud;

typedef enum
{
  //Masks to help isolate fields
  urtfStopMask   = 0x01,
  urtfBitsMask   = 0x06,
  urtfParityMask = 0x38,
  urtf1s = 0x00, //one stop bit, default
  urtf2s = 0x01, //two stop bits,
  urtf7b = 0x02, // 7 data bits,
  urtf8b = 0x04, // 8 data bits
  urtfnp = 0x08, // no parity
  urtfep = 0x10, // even parity
  urtfop = 0x20, // odd parity 
  //Above primarily for implementation, composites below for iface
  urtf7n1 = urtf7b | urtfnp | urtf1s,
  urtf7e1 = urtf7b | urtfep | urtf1s,
  urtf7o1 = urtf7b | urtfop | urtf1s,
  urtf7n2 = urtf7b | urtfnp | urtf2s,
  urtf7e2 = urtf7b | urtfep | urtf2s,
  urtf7o2 = urtf7b | urtfop | urtf2s,
  urtf8n1 = urtf8b | urtfnp | urtf1s,
  urtf8e1 = urtf8b | urtfep | urtf1s,
  urtf8o1 = urtf8b | urtfop | urtf1s,
  urtf8n2 = urtf8b | urtfnp | urtf2s,
  urtf8e2 = urtf8b | urtfep | urtf2s,
  urtf8o2 = urtf8b | urtfop | urtf2s
} urtFrame;

//Bitflags with combinations. Allows us
//to simply test for bits at 1,2,4 to see
//which combos of TX,RX,{CTS + RTS}, interrupt
typedef enum
{
  urtoDisabled = 0x00, //Disable port, clean up memory
  urtoTx = 0x01, //Tx on
  urtoRx = 0x02, //Rx on
  urtoDuplex = urtoTx | urtoRx, //Both
  urtoCTS = 0x04, //CTS on
  urtoRTS = 0x08, //RTS on
  urtoControl = urtoCTS | urtoRTS, //Both
  urtoFull = urtoDuplex | urtoControl, //All four
  urtoInt = 0x10, //Enable interrupts (intern. use, should act. be one of below).
  urtoTxInt = urtoInt | urtoTx,
  urtoRxInt = urtoInt | urtoRx, //Enable interrupts, enables Rx automatically
  urtoDuplexInt = urtoInt | urtoDuplex, //Above, but enable Tx too
  urtoFullInt = urtoInt | urtoFull, //All four plus interrupts
} urtOptions;

//Structure to store which gpiPins map to 
//USART device connections. Declared in hardware
//specific headers. Null in USART indicates no such
//USART.  Null in gpiPin.port indicates that pin not
//supported this USART. Theoretically, all the information
//to bare-metal bring a generic USART1 or USART2 up on
//that particular hardware (Except clock, for now)
//TODO: Add register, bit for starting clock?

//20260915: Added runtime support to port struct.  Manages ring buffers.
typedef struct
{
  //Hardware configuration
  USART_TypeDef* USART;
  int altFunc; //Alternate function number
  gpiPin Tx;
  gpiPin Rx;
  gpiPin CTS;
  gpiPin RTS;

  //Runtime storage for Rx buffer
  char * rxBuffer; //Ring buffer
  unsigned short rxBufferSize; //Size of above in bytes
  volatile unsigned short rxIn; //Position to store next byte
  volatile unsigned short rxOut; //Position of last read byte
  volatile unsigned short rxOverflow; //How many overflows have I experienced?
  
  //Runtime storage for Tx buffer
  char * txBuffer; //Ring buffer
  unsigned short txBufferSize; //Size of above in bytes
  volatile unsigned short txIn; //Position to store next byte
  volatile unsigned short txOut; //Position of last read byte
  volatile unsigned short txOverflow; //How many overflows have I experienced?
} urtPort;

//Function pointer type for filter functions
//Returns true iff char matches criteria
typedef int (*urtFilter)(char);

//The system USART port 
extern urtPort urtSysPort;
//others may get defined in hardware headers

//Pointer to the system USART(the one connected to the USB port, in general)
//used as a shorthand after configured using above.
//A null would mean no such USART available 
extern USART_TypeDef * urtSys;

//Standard USART definitions.  Probably won't use all of these.
extern urtPort urtPort1;
extern urtPort urtPort2;
extern urtPort urtPort3;
extern urtPort urtPort4;

//NB: urtPort manages interrupt ring buffers using DMA.  Calling urtInit always automatically
//    frees the memory buffers (if necessary). urtInit will only then allocate a ring buffer if
//    both the urtoInt option is selected as well as at least one of urtoTx or urtoRx.
urtPort * urtInit(urtPort * port, urtBaud baud, urtFrame frame, uint options); //Initialize usart to baud/frame
int urtTxByte(USART_TypeDef * usart, char val); //Send one byte to usart (blocks)
int urtTxSz(USART_TypeDef * usart, char const * szVal); //Send string to usart (blocks)
char urtRxByte(USART_TypeDef * usart); //Non-blocking recieve byte 
char urtRxByteB(USART_TypeDef * usart); //Blocking recieve byte
int urtRxSz(USART_TypeDef * usart, char * szBuffer, size_t BuffSize, urtFilter filter); //Recieve filtered string

//void SysTick_Handler(void); (and other handlers) is declared weakly as 
//  part of the startup code. This is our interrupt handler, implemented in
//  the .c file.

#endif
