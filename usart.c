#include "usart.h"
#include "gpio.h"
#include <ctype.h>
#include <stdio.h>

///////////////////////////////////////////////////////////////////////
// CMPE2150 - 1251 Standard Interface
///////////////////////////////////////////////////////////////////////

// non-generic version of port init
// NOTE: assumes USART2 on PA2/PA3
void _USART_Init_USART2 (long bus_rate, long baud_rate)
{
  // Ensure that the port clock is turned on for GPIOA
 if(_GPIO_ClockEnable(GPIOA)) utiError(gpirErrClock, CONTEXT, __PRETTY_FUNCTION__,
    "Port unavailable", utiDfltErrHandler);

  // Ensure that the peripheral clock is enabled for USART2 (RCC_APBENR1 (RM::5.4.15))
  RCC->APBENR1 |= RCC_APBENR1_USART2EN;

  // Set pins PA2 and PA3 to alternate function 1 (DS::P40)
  _GPIO_SetPinAlternateFunction(GPIOA, 2, 1);
  _GPIO_SetPinAlternateFunction(GPIOA, 3, 1);

  // Ensure the device is off before fooling with the baud rate (this prevents baud
  // barf and spurious transmissions when changing baud)
  USART2->CR1 &= ~USART_CR1_UE;

  // Set the BAUD rate for the UART, using 10x fixed point arithmetic conversion
  // with the provided bus rate and desired BAUD rate in the calculation. (USART_BRR (RM::33.8.5))
  USART2->BRR = ((bus_rate * 10l / baud_rate) + 5l ) / 10l; //Round up division.

  // Turn on the transmitter and receiver for the USART (USART_CR1 (RM::33.8.1))
  // This should start up at the correct baud rate and transmitting idle when started
  USART2->CR1 |= USART_CR1_TE | USART_CR1_RE;

  // Turn on the USART (USART_CR1 (RM::33.8.1)) (must be done after configuration)
  USART2->CR1 |= USART_CR1_UE;
}


// non-generic version of port init
// NOTE: assumes USART1 on PA9/PA10
void _USART_Init_USART1 (long bus_rate, long baud_rate)
{
  // Ensure that the port clock is turned on for GPIOA
 if(_GPIO_ClockEnable(GPIOA)) utiError(gpirErrClock, CONTEXT, __PRETTY_FUNCTION__,
    "Port unavailable", utiDfltErrHandler);;

  // Ensure that the peripheral clock is enabled for USART1
  // USART1 and USART2 clocks are on different buses, so different command.
  RCC->APBENR2 |= RCC_APBENR2_USART1EN;

  // Set pins PA2 and PA3 to alternate function 1 (DS::P40)
  _GPIO_SetPinAlternateFunction(GPIOA, 9, 1);
  _GPIO_SetPinAlternateFunction(GPIOA, 10, 1);

  // Ensure the device is off before fooling with the baud rate (this prevents baud
  // barf and spurious transmissions when changing baud)
  USART1->CR1 &= ~USART_CR1_UE;

  // Set the BAUD rate for the UART, using 10x fixed point arithmetic conversion
  // with the provided bus rate and desired BAUD rate in the calculation. (USART_BRR (RM::33.8.5))
  USART1->BRR = ((bus_rate * 10l / baud_rate) + 5l ) / 10l; //Round up division.

  // Turn on the transmitter and receiver for the USART (USART_CR1 (RM::33.8.1))
  // This should start up at the correct baud rate and transmitting idle when started
  USART1->CR1 |= USART_CR1_TE | USART_CR1_RE;

  // Turn on the USART (USART_CR1 (RM::33.8.1)) (must be done after configuration)
  USART1->CR1 |= USART_CR1_UE;
}

// generic blocking TxByte function
void _USART_TxByte (USART_TypeDef * pUSART, char data)
{
  // Wait for the TXFNF flag of USART_ISR to set (USART_ISR (RM::33.8.9)).
  // Note: the TXFNF register name is odd in the derivative file!
  while(!(pUSART->ISR & USART_ISR_TXE_TXFNF)); //Wait until the TX Empty bit is one

  // If I got here, I'm clear to send a byte
  // Write the data to USART_TDR (USART_TDR (RM::33.8.13))
  pUSART->TDR = data; //TDR is only one byte
}

// generic non-blocking RxByte function. My version will return
// the number of characters read (right now, 0 or 1)
int _USART_RxByte (USART_TypeDef * pUSART, char * pData)
{
  //See if there is something to read:
  if (pUSART->ISR & USART_ISR_RXNE_RXFNE)
  {
    //Store my new byte
    *pData = pUSART->RDR;
    return 1;
  }
  else if(pUSART->ISR & USART_ISR_ORE) //Overrun Error
    //Clear the Overrun Error (dropping lost bytes)
    pUSART->ICR |= USART_ICR_ORECF;
  return 0;
}

//TODO: Refactor into returning count transmitted or error code.
void _USART_TxString (USART_TypeDef * pUSART, char * pStr)
{
  //Iterate over non-NUL characters at pStr, using TxByte
  //When a NUL character is found (could be first) return
  //Smoke test/sanity check
  if(!pUSART || !pStr) return; //I got passed an invalid pointer

  //Standard string-walk
  while(*pStr) //Until I am pointing to the NUL at the end
  {
    //Process character
    _USART_TxByte(pUSART, *pStr);
    pStr++; //Go to next character
  }
  //One-Liner version.  Muwhahahah.
  //if(pUSART && pStr) while (*pStr) _USART_TxByte(pUSART, *(pStr++));
}


void _USART_GotoXY (USART_TypeDef * pUSART, int iCol, int iRow)
{
  //Need a buffer--in C, you are responsible for your own memory
  char szBuffer[_USART_BUFFSIZE] = {0};
  //You may do limited error checking on iCol/iRow
  if (iCol < 0  || iCol > _USART_COLS || iRow < 0 || iRow > _USART_COLS)
    return;
  //Format an escape sequence based on \x1b[R;CH using sprintf
  sprintf(szBuffer,"\x1b[%d;%dH",iRow,iCol); //%d is decimal
  //Send the formatted string to the USART with Tx_String
  _USART_TxString(pUSART, szBuffer);
}

//TODO: Refactor to return number of chars sent, a la RxByte above
void _USART_TxStringXY (USART_TypeDef * pUSART, int iCol, int iRow, char * pStr)
{
  //Simple call to each function in turn.
  _USART_GotoXY(pUSART, iCol, iRow);
  _USART_TxString(pUSART, pStr);
}

void _USART_ClearScreen (USART_TypeDef * pUSART)
{
  //Use the \x1b[2J and \x1b[H escape sequences to clear the screen and go home.
  _USART_TxString(pUSART,"\x1b[2J"); //Clear screen
  _USART_TxString(pUSART,"\x1b[H"); //Cursor to home (1,1)
}

char _USART_RxByteB (USART_TypeDef * pUSART)
{
  //Error check. I could wait a long time if I get into overflow
  if(pUSART->ISR & USART_ISR_ORE) //Overrun Error
    //Clear the Overrun Error (dropping lost bytes)
    pUSART->ICR |= USART_ICR_ORECF;
  //Block waiting for USART_ISR_RXNE_RXFNE to set
  while(!(pUSART->ISR & USART_ISR_RXNE_RXFNE));
  //Return the value RDR
  return pUSART->RDR;
}

int _USART_RxString (USART_TypeDef * pUSART,  char * pTargetBuffer,
                    unsigned short iBufferLength, _USART_RX_ENFORCE EnforceType)
{
  char c = 0; //Scratch character for storing input from usart.
  char* p = 0; // This is a pointer I will use to keep track of where I am in the string
  //If the target buffer is NULL or the buffer length is < 1, return 0
  //Check inputs (sanity check)
  if(!pUSART || !pTargetBuffer || iBufferLength < 1) return 0;

  //Make my pointer point to the beginning of the buffer
  //I could just move pTargetBuffer around, but I like keeping the reference
  //to the beginning of the buffer when doing anything complicated.
  p = pTargetBuffer;

  //While the target index (starts at 0) is less than the buffer length - 1:
  while(p - pTargetBuffer < iBufferLength - 1) // p-pTargetBuffer is distance from begin
    {
      //Block waiting for a character from the terminal
      c = _USART_RxByteB(pUSART);
      //If the character is ‘backspace’ (consult ASCII table), backup the target
      //index (if possible, and echo the backspace character to the terminal
      if(c ==0x08 || c==0x7f) // Backspace or delete
        {
          //I want to delete the previous character, so just move my pointer back
          p--;
          // But, p cannot be before the buffer, so check:
          if(p < pTargetBuffer) p = pTargetBuffer;
            //If I'm not at the beginning, send the "backspace" to the buffer:
          else _USART_TxByte(pUSART, 0x08);
        }
        //If the character is ‘enter’, set the current buffer target to NUL and
        //return the target position
      else if(c == 13) //13 is CR, 10 IS LF, you may need to test what your terminal sends
        {
          //Ok, we're done here, put a null at the end of the string
          *p = 0;
          //Echo full CRLF to ensure console goes to new line.
          _USART_TxString(pUSART, "\r\n");
          //Return how many characters we accepted
          return p - pTargetBuffer;
        }
      //Depending on the enforcement type, if the character is valid, set the
      //current buffer target to the received character, echo it, and advance
      //the target position.
      //If I got here, handle the character
      switch(EnforceType)
        {
        case _USART_RX_ENFORCE_DIGIT:  // permit only 0-9
          if (c >= '0' && c <= '9') //This is a keeper, otherwise ignore
            {
              *p = c; //Store c in the current buffer location
              p++; //Advance to next buffer location.
              //Echo the character back
              _USART_TxByte(pUSART, c);
            }
          break;

        case  _USART_RX_ENFORCE_HEX:    // permit only 0-9,a-f,A-F
          //I don't feel like writing that, so I'm going to use the libraries
          //<ctype.h> gives us the delightful isxdigit:
          if(isxdigit(c))
            {
              *p = c; //Store c in the current buffer location
              p++; //Advance to next buffer location.
              //Echo the character back
              _USART_TxByte(pUSART, c);
            }
          break;

        case _USART_RX_ENFORCE_ANY:    // permit any printable character
        default: //Assume "Any" if I get something I don't understand
          //<ctype.h> to the rescue again
          if(isprint(c))
            {
              *p = c; //Store c in the current buffer location
              p++; //Advance to next buffer location.
              //Echo the character back
              _USART_TxByte(pUSART, c);
            }
        }
      //If the target position equals the buffer length - 1, set the target buffer
      //at the target position to NUL (or just blindly set the last buffer position
      //to NUL).
      //I'll always just do this right before I return.  It's not a problem to have
      //multiple nulls (the first one is the one the counts), and this makes sure that
      //I don't ever return a string without a null
    }
  //Write terminating null, just in case
  pTargetBuffer[iBufferLength-1] = 0;
  //Return the target position
  return p-pTargetBuffer; //Which is, of course, the length of the string.
}

///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////


long urtSysBaud = 0 ; //Also useful as an indicator that it has been started

//Initialize usart to baud
urtPort* urtInit(urtPort* port, urtBaud baud, urtFrame frame, uint options)
{
  //Fundamental sanity check
  if(!port)
  { 
    utiError(urtrInitialization,CONTEXT,__PRETTY_FUNCTION__, 
      "Invalid Port Structure", utiDfltErrHandler);
    return NULL;
  }

  //First check that I got passed the basics
  USART_TypeDef * usart = port->USART;
  if(!usart) 
  {
    utiError(urtrInitialization,CONTEXT,__PRETTY_FUNCTION__, 
      "Invalid USART port", utiDfltErrHandler);
    return NULL;
  }
  
  //OK, I have a valid USART port that we want to (re)configure.
  //Probably a good idea to shut the USART off when we're configuring it
  usart->CR1 &= ~USART_CR1_UE;

  //Restore it to default state to make it easier to go to a new state

  usart->CR1 &= ~(USART_CR1_TE | USART_CR1_RE); //Shut off tx,rx
  usart->CR3 &= ~(USART_CR3_CTSE | USART_CR3_RTSE); //Shut off cts,rts
  usart->CR1 &= ~(USART_CR1_M0 | USART_CR1_M1 | USART_CR1_PCE | USART_CR1_PS); //Framing
  usart->CR2 &= ~USART_CR2_STOP; //Stop bits

  //Free up ring buffers if for some reason they exist
  if (port->rxBuffer) {free(port->rxBuffer); port->rxBuffer = 0;}
  if (port->txBuffer) {free(port->txBuffer); port->txBuffer = 0;}
  port->rxBufferSize = port->rxIn = port->rxOut = port->rxOverflow = 0;
  port->txBufferSize = port->txIn = port->txOut = port->txOverflow = 0;

  //Special case: No pins selected for operation.  Will treat
  //as a "disable this usart" command.
  if(!((options & urtoRx) | (options & urtoTx)))
  {
    usart->CR1 &= ~USART_CR1_UE; //Shut off usart.
    return port;
  }

  //OK, we seem to be actually wanting to configure this puppy

  //TODO: Break this out into a (possibly hardware-specific) "start clock" and 
  //"stop clock" function.  Maybe with registers paired with bitmasks indexed by device.
  //Start the appropriate USART clock (doesn't matter if we repeat this)
  if(usart == USART1) // this one is usually special
    RCC->APBENR2 |= RCC_APBENR2_USART1EN;
  else if (usart == USART2)
    RCC->APBENR1 |= RCC_APBENR1_USART2EN;
  else
  {
    utiError(urtrInitialization,CONTEXT, __PRETTY_FUNCTION__, 
      "Unknown USART port", utiDfltErrHandler);
    return NULL;
  }

  //If I got here, I have a port and a clock.  Time to enable some pins, based
  //on the bitflags in options
  if ((options & urtoTx) && port->Tx.Port) //Pin exists and want it enabled
   gpiALTERNATE(port->Tx.Port,port->Tx.Pin,port->altFunc);
  if ((options & urtoRx) && port->Rx.Port) //Pin exists and want it enabled
    gpiALTERNATE(port->Rx.Port,port->Rx.Pin,port->altFunc);
  if ((options & urtoCTS) && port->CTS.Port) //Pin exists and want it enabled
    gpiALTERNATE(port->CTS.Port,port->CTS.Pin,port->altFunc);
  if ((options & urtoRTS) && port->RTS.Port) //Pin exists and want it enabled
    gpiALTERNATE(port->RTS.Port,port->RTS.Pin,port->altFunc);
  //TODO: What other settings need to be adjusted to enable CTS, RTS?
  //(This really just expects Tx, Rx to be used for now.)

  //Set the baud rate using a round by tenths trick:
  //SystemCoreClock should be being maintained in hertz
  usart->BRR = ((SystemCoreClock * 10l / baud) + 5l) / 10l;

  //Sadly our platform makes bitcount and parity interdependant.
  switch (frame & (urtfBitsMask | urtfParityMask))
  {
    case urtf7b | urtfnp:                 /* 7N */
      usart->CR1 |= USART_CR1_M1;
      break;

    case urtf7b | urtfep:                 /* 7E */
      usart->CR1 |= USART_CR1_PCE;
      break;

    case urtf7b | urtfop:                 /* 7O */
      usart->CR1 |= USART_CR1_PCE | USART_CR1_PS;
      break;

    case urtf8b | urtfnp:    //Default:   /* 8N */
      break;

    case urtf8b | urtfep:                 /* 8E */
      usart->CR1 |= USART_CR1_M0 | USART_CR1_PCE;
      break;

    case urtf8b | urtfop:                 /* 8O */
      usart->CR1 |= USART_CR1_M0 | USART_CR1_PCE | USART_CR1_PS;
      break;

    default:
      utiError(urtrInitialization,CONTEXT, __PRETTY_FUNCTION__, 
        "Invalid frame format", utiDfltErrHandler);
      return NULL;
  }

  //Set stop bits
  if ((frame & urtfStopMask) == urtf2s)
    usart->CR2 |= USART_CR2_STOP_1;   // 10b = 2 stop bits

  //Turn on the expected functionality
  if ((options & urtoTx) && port->Tx.Port) usart->CR1 |= USART_CR1_TE;
  if ((options & urtoRx) && port->Rx.Port) usart->CR1 |= USART_CR1_RE;
  if ((options & urtoCTS) && port->CTS.Port) usart->CR3 |= USART_CR3_CTSE;
  if ((options & urtoRTS) && port->RTS.Port) usart->CR3 |= USART_CR3_RTSE;

  //Finally, turn the port back on
  usart->CR1 |= USART_CR1_UE;

  return port;
}

//Send one byte to usart (blocks)
int urtTxByte(USART_TypeDef * usart, char val)
{
  //Reset the 8th bit if 7 bit transmission
  //Not sure I actually need this.  Disabling.
  //if (usart->CR1 & USART_CR1_M1) val &= 0x7f;

  //Block waiting for the buffer to clear
  //effectively waiting for not full to be false == empty
  while(!(usart->ISR & USART_ISR_TXE_TXFNF));
  //If I got here, I'm good to send, so do so
  usart->TDR = val;
  return urtrSuccess;
}

//Send string to usart (blocks)
//TODO: Consider if worth returning number of characters transmitted.
int urtTxSz(USART_TypeDef * usart, char const * szVal)
{
  //First, sanity check.
  if (!usart) return utiQERROR(urtrInvalidUSART, "Null USART.");
  if (!szVal) return utiQERROR(urtrInvalidArgument, "Null input string.");
  //This is just iterating through the string calling urTxByte
  while(*szVal) urtTxByte(usart, *(szVal++));
  return urtrSuccess;
}

//Non-blocking recieve single byte 
char urtRxByte(USART_TypeDef * usart)
{
  //TODO: Evaluate how to manage return values and errors
  //FIXME: This currently treats getting a byte value of 0 and getting nothing as 0
  //First, sanity check.
  if (!usart) return utiQERROR(urtrInvalidUSART, "Null USART.");
  //Is my isart in a valid state?
  if (usart->ISR & USART_ISR_ORE) //Overflow error that needs clearing
    usart->ICR = USART_ICR_ORECF; // Clear it
  //Now, check if there's anything waiting to be read
  if(usart->ISR & USART_ISR_RXNE_RXFNE) //Not empty == full when only one byte
    return usart->RDR; //Reading this should clear the flag
  return 0; //Means no character recieved, error cleared or nothing incoming instead.
}

//Blocking recieve single byte
char urtRxByteB(USART_TypeDef * usart)
{
  //First, sanity check.
  if (!usart) return utiQERROR(urtrInvalidUSART, "Null USART.");
  //Really quite similar to urtRxByte, save instead of bailing if the buffer
  //doesn't have a character, wait until it doesn't. This one shouldn't return 0
  //very often.
  //First, we're going to error check, because if we don't clear any existing
  //overrun error we're going to end up waiting until the stars go out
  if(usart->ISR & USART_ISR_ORE) //See? Overrun error
    usart->ICR = USART_ICR_ORECF; //Clear it 
  //Now, wait for something to come in...
  while(!(usart->ISR & USART_ISR_RXNE_RXFNE)); //Wait until the Not empty is set
  return usart->RDR; //Send the thing we got 
}

//Recieve filtered string (blocking)
//Filter is an int (*) (char) that returns true if character is to be accepted
//<ctype.h> is full of useful examples.
int urtRxSz(USART_TypeDef * usart, char * szBuffer, size_t BuffSize, urtFilter filter)
{
  //TODO: Clean up magic numbers
  //This is, of course, blocking.  It also has some unique rules
  //(1) If the other end sends a carriage return (optionally with linefeed) or null, or
  //    if we have used up the alloted buffer space, the string is is terminated at the 
  //    insertion point and returned. One of these is our typical exit condition.
  //    A carriage return/linefeed pair is echoed back to the other end.
  //(2) If the other end sends a backspace or delete, the preceding character is 
  //    deleted and the insertion point moved back one (but never past the beginning
  //    of the buffer).  A backspace (8) is echoed back.
  //(3) If some other character is received, it is checked against the filter
  //    function.  If the filter function returns true, the character is 
  //    (a) added to the buffer and the insertion point advanced
  //    (b) the character is echoed back.
  //    Otherwise, the character is ignored and not echoed. In the special case
  //    of a NULL filter function, any character (except the line termination, 
  //    backspace special characters described above) is accepted.
  //Returns number of characters accepted or a (negative) error value.

  char c = 0; // scratch character
  char * p = 0; //Pointer to current insertion point in buffer

  //TODO: Feature: add forward and back arrow support by reusing buffer, so you can reuse
  //previous line (up arrow just shows existing buffer?). Add ctrl-a ctrl-e? Could have a flag
  //that leaves buffer as is once you type a non-special character.

  //Smoke test
  if(!usart || !szBuffer || BuffSize < 1) 
    return utiQERROR(urtrInvalidArgument, "Invalid pointer or buffer size.");

  //Start at beginning of buffer
  p = szBuffer;

  //As long as I have buffer space left
  while(p - szBuffer < BuffSize - 1) //Leave one space for a null
  {
    //Grab a character (blocking)
    c = urtRxByteB(usart);
    //Check for my special characters. VT100 traffic tends to be 
    //CRLF endings, so I am going to test on CR only, ignoring
    //LFs. This is my most common return point.
    if(c == '\r')
    {
      //We're done! Terminate the string here
      *p = 0;
      //Echo back a CRLF
      urtTxSz(usart, "\r\n");
      //Return my size
      return p - szBuffer; 
    }

    //Ignore \n so we don't do two lines
    if(c == '\n') continue;

    if(c == 0x08 || c == 0x7f) //Either backspace or delete
    {
      //Delete previous character in buffer (by just resetting insertion point)
      --p;
      //Correct if we're past the beginning
      if(p < szBuffer) p = szBuffer;
      else urtTxByte(usart, 0x08); //Otherwise, send a backspace (not del) back to the host
      continue;
    }

    // Now just test if we don't have a filter or if the character passes the filter
    if(!filter || filter(c))
    {
      //Character is a keeper, store it, advance  pointer, echo it back
      *p = c;
      ++p;
      urtTxByte(usart, c);
    }
    //Otherwise, ignore character
  }// End While

  //If we got here, we fell through, likely because out of space. Add a null terminator and 
  //exit with number of characters (likely BuffSize-1)
  szBuffer[BuffSize-1] = 0;
  return p-szBuffer;
}
