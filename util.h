#ifndef UTILH
#define UTILH

#include <stdint.h>

/** Macros **/

//NOPs per ms (1145 empirical for 16Mhz. TODO: Check, and see how clock changes affect.)
#define utiNOPSMS (1145ul * SystemCoreClock / 16000000ul + 1) // +1 to handle if term 1 is 0.
#define utiBUFFSIZE 256 //Standard string buffer length
#define utiTIMEOUT 10000 //Number of iterations before timeout in WAITUNTIL() macro.

//Stringify FLMacro for stringifying and concatenation of macros
//Two pass stringify allows me to expand non-string macros then stringify too
#define STR_IMPL(x) #x   //Expand any embedded macro first
#define STR(x) STR_IMPL(x) //Then convert to a string
//Local context (file:linenumber)
#define CONTEXT __FILE__ ":" STR(__LINE__)

//Function macros for generating masks"Value Mask" is simply
//a value left-shifted appropriately for the field
//1-bit fields. 
#define OMASK(bit) (1u << (bit)) //Or Mask
#define AMASK(bit) (~(OMASK(bit))) //And Mask
#define VMASK(bit,val) ((val) << (bit)) //Value mask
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
#define VMASK4(fld,val) ((val) << (4*(fld)))

/** Type Definitions **/

//Some type shorthands I tend to use.
typedef uint8_t byte;
typedef uint32_t word;
typedef uint32_t uint;

//return values (mostly errors)
typedef enum
{
  utirSuccess = 0,
  utirFailure = -1, //Generic or unknown failure
  utirTimeout = -2
} utiRetVal;

//Different types of Log messages
typedef enum
{
  utilQuick,
  utilMessage,
  utilEvent,
  utilWarning,
  utilError
} utiLogType;

//Different places to send Log messages
//Bit flags so multiple paths possible
typedef enum
{
  uticNone = 0, //Default is do nothing
  uticConsole = 1,
  uticUSART = 2
} utiLogChannel;

//Different ways to handle an error
//Using bit flags to allow multiple handlers.
typedef enum
{
  utieReturn = 0, //This is my default, will always return unless hang
  utieHang = 1, //Just stop processing
  utieSOS = 2, //Blink SOS on the system LED
  utieConsole = 4, //Send messages to system debug console
  utieUSART = 8, //Send messages to system UART
  utie7Seg = 16 //Throw error message to some configured set of 7-segs
} utiErrorHandler;

//Default Handlers, specified in .c somewhere.
extern int utiDfltErrHandler;
extern int utiDfltLogChannel;

int utiDelay(uint ms); //Basic busy-wait delay, millisec scale.
int utiNOPs(uint nops); //Basic busy-wait delay, microsec(ish) scale.

//Error handling and logging.
int utiError(int errNumber, char const * const szContext, char const * const szUnit, 
              char const * const szMessage, int handlers); //Error handler
//Quick, concise error handler (macro to allow use of __func__)
#define utiQERROR(i,sz) utiError((i),CONTEXT,__PRETTY_FUNCTION__,(sz),utiDfltErrHandler)

//Special macro to wait for something to be true, but fail with error after TIMEOUT + 1 iterations
#define utiTIMEOUTMESSAGE(m) "Timeout waiting for (" STR(m) ")"
//Wait forever, but not really
#define utiWAITUNTIL(test)                                        \
  do {                                                            \
    for (unsigned int uti_wait_count_ = 0;                        \
         uti_wait_count_ <= utiTIMEOUT; ++uti_wait_count_) {      \
      if (test) break;                                            \
      if (uti_wait_count_ == utiTIMEOUT)                          \
        return utiQERROR(utirTimeout, utiTIMEOUTMESSAGE(test));   \
    }                                                             \
  } while (0)


int utiLog(utiLogType type, char const * const szUnit, 
              char const * const szMessage, int channels); //Logging facility
//Quick, concise log handler (macro to allow use of __func__)
#define utiQLOG(sz) utiLog(utilQuick,__func__,sz,utiDfltLogChannel)
#define utiQLOGN(sz,n) utiLog((n),__func__,sz,utiDfltLogChannel)

#endif