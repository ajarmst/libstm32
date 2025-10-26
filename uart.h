#ifndef UARTH
#define UARTH

//Library for the built-in UARTs on the STM32G031K8

#include <stm32g031xx.h>
#include "util.h"


///////////////////////////////////////////////////////////////////////
// CMPE2150 - 1251 Standard Interface
///////////////////////////////////////////////////////////////////////

// non-generic version of port init
// NOTE: assumes USART1 on PA9/PA10
void _USART_Init_USART1 (long bus_rate, long baud_rate);

// non-generic version of port init
// NOTE: assumes USART2 on PA2/PA3
void _USART_Init_USART2 (long bus_rate, long baud_rate);

// generic blocking TxByte function
void _USART_TxByte (USART_TypeDef * pUSART, unsigned char data);

// generic non-blocking RxByte function
int _USART_RxByte (USART_TypeDef * pUSART, unsigned char * pData);

// added prototypes / types for advanced UART library

// transmit the NUL terminated string one character at a time with _USART_TxByte
//void _USART_TxString (USART_TypeDef * pUSART, char * pStr);

// use escape sequences to place the cursor at the specified position
// this is the \x1B[Y;XH form with formatted argument replacement (sprintf)
//void _USART_GotoXY (USART_TypeDef * pUSART, int iCol, int iRow);

// use _USART_GotoXY and _USART_TxString to place the string
//void _USART_TxStringXY (USART_TypeDef * pUSART, int iCol, int iRow, char * pStr);

// use an escape sequence to clear the terminal
//void _USART_ClearScreen (USART_TypeDef * pUSART);

// generic version of RxByte (blocking)
//unsigned char _USART_RxByteB (USART_TypeDef * pUSART);

// advanced:

//Used later to restrict characters permitted in received messages
typedef enum
{
  _USART_RX_ENFORCE_ANY,    // permit any printable character
  _USART_RX_ENFORCE_DIGIT,  // permit only 0-9
  _USART_RX_ENFORCE_HEX     // permit only 0-9,a-f,A-F
} _USART_RX_ENFORCE;


// input up to (iBufferLength - 1) characters from the terminal
// supports backspace editing
// remote echo is used for accepted characters except enter
// if the user hits 'enter' the function will return (possibly with fewer characters)
// entry is NUL terminated at the end-of-input position
// buffer must be declared in calling scope, and must allocate at least iBufferLength bytes
// enforce type will limit character entry to specified values
//int _USART_RxString (USART_TypeDef * pUSART, unsigned char * pTargetBuffer, unsigned short iBufferLength, _USART_RX_ENFORCE EnforceType);

///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////

/** Type Definitions **/

//I pretty much always need an enumeration for error handling
typedef enum
{
  urteSuccess = 0,
  urteErrInvalidArgument = -1
} urtRetVal;

typedef enum
{
  urteBaud1200 = 1200,
  urteBaud9600 = 9600, 
  urteBaud19200 = 19200, 
  urteBaud38400 = 38400, 
  urteBaud57600 = 57600,
  urteBaud115200 = 115200
} urtBaud;

typedef enum
{
  urteSimplexRx,
  urteSimplexTx,
  urteDuplex
} urtDirection;

int urtInit(USART_TypeDef* pUSART, urtBaud baud, urtDirection direct, int interupt);

int urtSendByte(USART_TypeDef* pUSART, byte const* b);

int urtRecvByte(USART_TypeDef* pUSART, byte* pb);

int urtSendString(USART_TypeDef* pUSART, char const * sz);

int urtRecvString(USART_TypeDef* pUSART, char * sz, int buff_size);




#endif