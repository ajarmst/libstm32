#include "usart.h"
#include "gpio.h"
#include <stdio.h>
#include <stdlib.h> //malloc and free
#include <string.h> //strlen and stuff

// TODO:
//260919 - I've added the infrastructure for ringbuffers and interrupt handling
//         to the header.  This has not been implemented here yet, so the urtoInt
//         flag and implications are ignored for now.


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
  
  //TODO: Reconfigure behaviour needs to be tested! What happens if I call
  //      on a previously configured and open port?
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
  port->rxBufferSize = port->rxIn = port->rxOut = port->rxOverflow = port->rxFlags = 0;
  port->txBufferSize = port->txIn = port->txOut = port->txOverflow = port->txFlags = 0;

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
  port->baud = baud; // Store baud so available to users of port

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

  //Store our current frame format so that users of port can retrieve
  port->frame = frame;

  //Set our mask (7 bit or 8) so Tx and Rx can properly elide
  //the high bit.  Below just tests the 7b flag, if not set, must be 8
  port->mask = (frame & urtf7b) ? 0x7fu : 0xFFu;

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
int urtTxByte(urtPort * port, char val)
{
  //First, sanity check.
  if (!port || !port->USART) return utiQERROR(urtrInvalidUSART, "Null USART.");
  //Block waiting for the buffer to clear
  //effectively waiting for not full to be false == empty
  while(!(port->USART->ISR & USART_ISR_TXE_TXFNF));
  //If I got here, I'm good to send, so do so
  port->USART->TDR = val & port->mask; // Mask trims off eighth bit if needed
  return urtrSuccess;
}

//Send string to usart (blocks)
//TODO: Consider if worth returning number of characters transmitted.
int urtTxSz(urtPort * port, char const * szVal)
{
  //First, sanity check.
  if (!port || !port->USART) return utiQERROR(urtrInvalidUSART, "Null USART.");
  if (!szVal) return utiQERROR(urtrInvalidArgument, "Null input string.");
  //This is just iterating through the string calling urTxByte
  while(*szVal) urtTxByte(port, *(szVal++));
  return urtrSuccess;
}

//Non-blocking recieve single byte 
char urtRxByte(urtPort * port)
{
  //TODO: Evaluate how to manage return values and errors
  //FIXME: This currently treats getting a byte value of 0 and getting nothing as 0
  //First, sanity check.
  if (!port || !port->USART) return utiQERROR(urtrInvalidUSART, "Null USART.");
  //Is my isart in a valid state?
  if (port->USART->ISR & USART_ISR_ORE) //Overflow error that needs clearing
    port->USART->ICR = USART_ICR_ORECF; // Clear it
  //Now, check if there's anything waiting to be read
  if(port->USART->ISR & USART_ISR_RXNE_RXFNE) //Not empty == full when only one byte
    return port->USART->RDR & port->mask; //Reading this should clear the flag,maybe mask bit 8
  return 0; //Means no character recieved, error cleared or nothing incoming instead.
}

//Blocking recieve single byte
char urtRxByteB(urtPort * port)
{
  //First, sanity check.
  if (!port || !port->USART) return utiQERROR(urtrInvalidUSART, "Null USART.");
  //Really quite similar to urtRxByte, save instead of bailing if the buffer
  //doesn't have a character, wait until it doesn't. This one shouldn't return 0
  //very often.
  //First, we're going to error check, because if we don't clear any existing
  //overrun error we're going to end up waiting until the stars go out
  if(port->USART->ISR & USART_ISR_ORE) //See? Overrun error
    port->USART->ICR = USART_ICR_ORECF; //Clear it 
  //Now, wait for something to come in...
  while(!(port->USART->ISR & USART_ISR_RXNE_RXFNE)); //Wait until the Not empty is set
  return port->USART->RDR & port->mask; //Send the thing we got, masked to 7 if needed
}

//Recieve filtered string (blocking)
//Filter is an int (*) (char) that returns true if character is to be accepted
//<ctype.h> is full of useful examples.
int urtRxSz(urtPort * port, char * szBuffer, size_t BuffSize, urtFilter filter)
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
  if(!port->USART || !szBuffer || BuffSize < 1) 
    return utiQERROR(urtrInvalidArgument, "Invalid pointer or buffer size.");

  //Start at beginning of buffer
  p = szBuffer;

  //As long as I have buffer space left
  while(p - szBuffer < BuffSize - 1) //Leave one space for a null
  {
    //Grab a character (blocking)
    c = urtRxByteB(port);
    //Check for my special characters. VT100 traffic tends to be 
    //CRLF endings, so I am going to test on CR only, ignoring
    //LFs. This is my most common return point.
    if(c == '\r')
    {
      //We're done! Terminate the string here
      *p = 0;
      //Echo back a CRLF
      urtTxSz(port, "\r\n");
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
      else urtTxByte(port, 0x08); //Otherwise, send a backspace (not del) back to the host
      continue;
    }

    // Now just test if we don't have a filter or if the character passes the filter
    if(!filter || filter(c))
    {
      //Character is a keeper, store it, advance  pointer, echo it back
      *p = c;
      ++p;
      urtTxByte(port, c);
    }
    //Otherwise, ignore character
  }// End While

  //If we got here, we fell through, likely because out of space. Add a null terminator and 
  //exit with number of characters (likely BuffSize-1)
  szBuffer[BuffSize-1] = 0;
  return p-szBuffer;
}

//Ring buffer DMA (dynamic) management (for both buffers)
//Size of zero means use default from header
int urtRBAllocate(urtPort* port, size_t size)
{
  //Free, just in case (this also resets all Rx and Tx fields)
  urtRBFree(port);
  //I currently can't be bothered with different buffer sizes
  //TODO: Feature upgrade to have option of different sizes,
  //only one set up.
  port->rxBuffer = (char*) malloc(size ? size : urtRINGBUFFSIZE);
  if(!port->rxBuffer) // Allocation error
    return utiQERROR(urtrRingBufferAllocationFailure, 
        "Heap allocation for Rx buffer failed.");
  else port->rxBufferSize = size ? size : urtRINGBUFFSIZE;

  port->txBuffer = (char*) malloc(size ? size : urtRINGBUFFSIZE);
  if(!port->txBuffer) // Allocation error
    return utiQERROR(urtrRingBufferAllocationFailure, 
        "Heap allocation for Tx buffer failed.");
  else port->txBufferSize = size ? size : urtRINGBUFFSIZE;

  return utirSuccess;
}

//Fundamentally, clear up all dynamic memory associated with
//port, and reset state to effectively null.  Generally part
//of reconfiguring or shutting down a port.
int urtRBFree(urtPort* port)
{
  //Right.  I practice pretty strict hygiene on heap pointers
  //if it ain't zero, it's allocated, and we free and set to 0
  if(port->rxBuffer) free(port->rxBuffer);
  port->rxBuffer = NULL;
  port->rxBufferSize = 0; //Don't forget to reset state!
  port->rxIn = port->rxOut = port->rxOverflow = port->rxFlags = 0;

  if(port->txBuffer) free(port->txBuffer);
  port->txBuffer = NULL;
  port->txBufferSize = 0; //Don't forget to reset state!
  port->txIn = port->txOut = port->txOverflow = port->txFlags = 0;
  return utirSuccess;
}

//Add a string to the ring buffer (excluding terminating null)
//Used to transmit.
int urtRBPush(urtPort* port, char * sz)
{
  //The idea of pushing into the receive buffer seems insane, so
  //we assume this means tx.  Idea is to copy all the bytes in the string,
  //(except the zero terminator) into the ring buffer.  Now, can't just
  //szcopy, because ring buffer.  Need to use the interface and push 
  //in a byte at a time. I am going to permit interrupts inside this for now,
  //on the assumption that the system starting to send before you are done
  //does not present a race as currently implemented.  
  // TODO: Am I right about that?

  //Smoke test
  if(!port || !sz) return utiQERROR(utirInvalidArgument, "NULL argument.");
  if(!port->txBuffer || !port->txBufferSize) 
          return utiQERROR(utirInvalidArgument, "No ring buffer.");
  if(strlen(sz) > port->txBufferSize)
          return utiQERROR(utirInvalidArgument, "String too large for buffer.");
  
  //Ok, if I got here, looks like I have some work to do.  Task is pretty simple:
  //push characters, one at a time, into the "end" of the current ring buffer.
  //NB, the standard string walk below is destructive of sz.  Don't use after.

  while(sz) urtRBPushB(port,*(sz++));

  return utirSuccess;
}

//Ring buffer handler for inserting next byte and adjusting state for Tx Buffer
//Insertion into the Rx Buffer is handled in the Rx interrupt handler.
//Keep this as atomic as you can.  Might get called a lot.
inline int urtRBPushB(urtPort* port, char c)
{
  //Pretty basic.  I have an insertion point (txIn, right after last inserted), 
  //a current "front of buffer" point (txOut, right after the last read), but I have to make
  // sure I properly wrap around from the last valid location to the first (ring buffer,
  // natch). Easy.  We always maintain both pointers as valid and thus can write, then
  // adjust.

  port->txBuffer[port->txIn] = c; //Write byte

  port->txIn++; // Increment pointer
  port->txIn %= port->txBufferSize; //Wrap around.
  
  //That...should be all we need.  Which is cool, because this is something
  //we might want to call from an interrupt handler.  Want it as atomic as possible.

  return utirSuccess;
}

//Some signatures for ring buffer management

//Reset the ring buffer (Rx).  The Tx ringbuffer is ordinarily 
//reset by being transmitted in the Tx interrupt handler.
int urtRBClear(urtPort* port) //Reset the Rx Ringbuffer
{
  //This one is trivial. Just reset the pointers to "nothing to see here"
  port->rxIn = port->rxOut = port->rxOverflow = port->rxFlags = 0;
  //Tah dah!
  return utirSuccess;
}

//Copy the contents of Rx ring buffer and clear
int urtRBPop(urtPort* port, char * buff, size_t size)
{
  //Well, we already have a nice function (see below) for 
  //pulling a sequence of bytes out of the ring buffer, so 
  //we'll use that, stopping at mid-buffer nulls, or end-of-buffer, 
  //which is also represented as a null.
  
  //Easy enough: write characters from the buffer until I get a null
  //or I run out of string buffer (which is also a null), null terminate 
  //and return.

  int p,c = 0; //Insertion point after head, current character rec'd
  //Smoke test
  if(!buff || size < 1) return utiQERROR(utirInvalidArgument, "No buffer supplied." );

  while((c = urtRBPopB(port)) && p < (size-1)) //Baroque 'go till 0 or out of room'
    buff[p++] = c; //Insert and advance
  buff[p]=0; //Terminate string

  return utirSuccess;
}

//Ring buffer handler for retrieving next byte and adjusting state
//Again, this likely gets called a lot, possibly in an interrupt.
//Try to keep it as atomic as possible.
//FIXME: This version returns 0 if there ain't anything to retrieve.
//Obvious concern if we want to actually store nulls in buffer. 
//It *does* have the advantage that both "end of buffer" and "end of string"
//map to the same thing, so you can use that to parse inputs as a sequence 
//of strings in some cases.  Worth investigating as a protocol: at least
//whatever you pull out of the buffer will invariably zero-terminate.
inline char urtRBPopB(urtPort* port)
{
  char c = 0;
  //Smoke test: return 0 if ain't no character to get.
  if(port->rxOut != port->rxIn)
  {
    //Easy enough, grab character, adjust state, return.
    c = port->rxBuffer[port->rxOut];
    port->rxOut++;
    port->rxOut %= port->rxBufferSize; //Handle running off the end.
  }
  return c;
}

//Copy the contents of Rx ring buffer but leave it there
int urtRBPeek(urtPort* port, char * buff, size_t size)
{
  return utirSuccess;
}

