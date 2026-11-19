// USART Library
//
// Functions to perform basic async subset of USART operations
//
// AJ Armstrong
//
// Version 1.0
// 
///////////////////////////////////////////////////////////////////////

// NB: Assumes 16x USART oversampling and a USART input clock equal to
//     SystemCoreClock. This library does not configure either setting.

#ifndef USARTH
#define USARTH

#include "gpio.h"
#include <stm32g0xx.h>
#include <stddef.h>
#include <stdint.h>
#include <stddef.h>

#define urtBUFFSIZE 256 //Default size for string buffers
#define urtRINGBUFFSIZE 256 //Default size for interrupt buffers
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

typedef enum urtRetVal
{
  urtrSuccess = 0,
  urtrFailure = -1, //Generic or unknown failure
  urtrInvalidArgument = -2,
  urtrInitialization = -3, 
  urtrInvalidUSART = -4,
  urtrRingBufferAllocationFailure = -5,
  urtrNoValue = -6, //Non-blocking recieve got nothing
  urtrCallReturnedError = -7,
  urtrBufferFull = -8
} urtRetVal;

typedef enum urtBaud
{
  urtb9600 = 9600l,
  urtb14400 = 14400l,
  urtb19200 = 19200l,
  urtb38400 = 38400l,
  urtb115200 = 115200l
} urtBaud;

typedef enum urtFrame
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
typedef enum urtOptions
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
//20261001: Added storage fields for current settings in port structure
typedef struct urtPort
{
  //Hardware configuration
  USART_TypeDef* USART;
  int altFunc; //Alternate function number
  gpiPin Tx;
  gpiPin Rx;
  gpiPin CTS;
  gpiPin RTS;

  //Port Configuration (the initialization routine stores settings here).
  urtBaud baud;
  urtFrame frame;
  uint options;
  uint8_t mask; //0x7F for 7 bits, 0xFF for 8.  Set in init, used in Rx,Tx

  //Runtime storage for Rx buffer
  char * rxBuffer; //Ring buffer
  size_t rxBufferSize; //Size of above in bytes
  volatile size_t rxIn; //Position to store next byte (add to buffer)
  volatile size_t rxOut; //Position of next byte to read (retrieve from buffer)
  volatile unsigned short rxOverflow; //How many overflows have I experienced?
  volatile unsigned short rxFlags; //A few binary flags for signalling
  
  //Runtime storage for Tx buffer
  char * txBuffer; //Ring buffer
  size_t txBufferSize; //Size of above in bytes
  volatile size_t txIn; //Position to store next byte (add to buffer)
  volatile size_t txOut; //Position of next byte to read (retrieve from buffer)
  volatile unsigned short txOverflow; //How many overflows have I experienced?
  volatile unsigned short txFlags; //A few binary flags for signalling
} urtPort;

//Function pointer type for filter functions
//Returns true iff char matches criteria
//Using int as argument type to match ctype.h sigs
typedef int (*urtFilter)(int);

//The system USART port 
extern urtPort urtSysPort;
//others may get defined in hardware headers

//Standard USART definitions.  Probably won't use all of these.
extern urtPort urtPort1;
extern urtPort urtPort2;
extern urtPort urtPort3;
extern urtPort urtPort4;
extern urtPort urtPort5;
extern urtPort urtPort6;

//NB: urtPort manages interrupt ring buffers using DMA.  Calling urtInit always automatically
//    frees the memory buffers (if necessary). urtInit will only then allocate a ring buffer if
//    both the urtoInt option is selected as well as at least one of urtoTx or urtoRx.
int urtInit(urtPort * port, urtBaud baud, urtFrame frame, uint options); //Initialize usart to baud/frame
int urtTxByte(urtPort * port, char val); //Send one byte to usart (blocks)
int urtTxSz(urtPort * port, char const * szVal); //Send string to usart (blocks)
int urtRxByte(urtPort * port); //Non-blocking recieve byte 
int urtRxByteB(urtPort * port); //Blocking recieve byte
int urtRxSz(urtPort * port, char * szBuffer, size_t buffSize); //Blocking recieve string
int urtRxSzFilter(urtPort * port, char * szBuffer, size_t buffSize, urtFilter filter); //Recieve filtered string

//Some helpers for ESP AT commands
//Sends a command, waits for count response lines)
//Echoes commands, response lines to prtLog)
int urtATSend(urtPort * prtAT, urtPort* prtLog, char const * szCommand, byte resCount);

//Ring buffer DMA (dynamic) management (for both buffers)
//Size of zero means use default from header
int urtRBAllocate(urtPort* port, size_t size);
int urtRBFree(urtPort* port);

//Add a string to the ring buffer (excluding terminating null)
//Used to transmit.
int urtRBPush(urtPort* port, char * sz);
//Ring buffer handler for inserting next byte and adjusting state
int urtRBPushB(urtPort* port, char c);

//Some signatures for ring buffer management
int urtRBClear(urtPort* port); //Reset the Rx Ringbuffer

//Copy the contents of Rx ring buffer and clear
int urtRBPop(urtPort* port, char * buff, size_t size);
//Ring buffer handler for retrieving next byte and adjusting state
char urtRBPopB(urtPort* port);

//Copy the contents of Rx ring buffer but leave it there
int urtRBPeek(urtPort* port, char * buff, size_t size);

//void USART1_IRQHandler(void); (and other handlers) is declared weakly as 
//  part of the startup code. This is our interrupt handler, implemented in
//  the .c file.

#endif
