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
int urtInit(urtPort* port, urtBaud baud, urtFrame frame, uint options)
{
  //Fundamental sanity checks
  if(!port)
    return utiError(urtrInitialization,CONTEXT,__PRETTY_FUNCTION__, 
      "Invalid port structure.", utiDfltErrHandler);

  //First check that I got passed the basics
  USART_TypeDef * usart = port->USART;
  if(!usart) 
    return utiError(urtrInitialization,CONTEXT,__PRETTY_FUNCTION__, 
      "Invalid USART port.", utiDfltErrHandler);

  //OK, we seem to be actually wanting to configure this puppy

  //TODO: Break this out into a (possibly hardware-specific) "start clock" and 
  //"stop clock" function.  Maybe with registers paired with bitmasks indexed by device.
  //Start the appropriate USART clock (doesn't matter if we repeat this)
  if(usart == USART1) // this one is usually special
    RCC->APBENR2 |= RCC_APBENR2_USART1EN;
  else if (usart == USART2)
    RCC->APBENR1 |= RCC_APBENR1_USART2EN;
  else
    return utiError(urtrInitialization,CONTEXT, __PRETTY_FUNCTION__, 
      "Unknown USART port", utiDfltErrHandler);
  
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

  //Special cases: No pins selected for operation.  Will treat
  //as a "disable this usart" command. (Which I just did above)
  //I will also treat a baud rate of zero as "disable"
  if (!((options & (urtoRx | urtoTx)) || (baud <= 0)))
  {
    port->options = urtoDisabled;
    return urtrSuccess;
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

  //Set the baud rate using a round by tenths trick: (baud already checked for zero at top)
  //SystemCoreClock should be being maintained in hertz
  usart->BRR = ((SystemCoreClock * 10l / baud) + 5l) / 10l;
  port->baud = baud; // Store baud so available to users of port

  //Sadly our platform makes bitcount and parity interdependant.
  // M0, M1, PCE, and PS have already been cleared above.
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

    case urtf8b | urtfnp:                 /* 8N */
      // Already configured by the earlier clear.
      break;

    case urtf8b | urtfep:                 /* 8E */
      usart->CR1 |= USART_CR1_M0 | USART_CR1_PCE;
      break;

    case urtf8b | urtfop:                 /* 8O */
      usart->CR1 |= USART_CR1_M0 | USART_CR1_PCE | USART_CR1_PS;
      break;

    default:
      return utiError(urtrInitialization, CONTEXT, __PRETTY_FUNCTION__,
        "Invalid frame format", utiDfltErrHandler);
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

  //Store my option so available to outer scope
  port->options = options;

  //Finally, turn the port back on
  usart->CR1 |= USART_CR1_UE;

  return urtrSuccess;
}

//Send one byte to usart (blocks)
int urtTxByte(urtPort * port, char val)
{
  //First, sanity check.
  if (!port || !port->USART) return utiQERROR(urtrInvalidUSART, "Null USART.");
  //Block waiting for the buffer to clear
  utiWAITUNTIL(port->USART->ISR & USART_ISR_TXE_TXFNF);
  //If I got here, I'm good to send, so do so
  port->USART->TDR = val & port->mask; // Mask trims off eighth bit if needed
  return urtrSuccess;
}

//Send string to usart (blocks)
//TODO: Consider if worth returning number of characters transmitted.
int urtTxSz(urtPort * port, char const * szVal)
{
  int i = 0; //For error checking
  //First, sanity check.
  if (!port || !port->USART) return utiQERROR(urtrInvalidUSART, "Null USART.");
  if (!szVal) return utiQERROR(urtrInvalidArgument, "Null input string.");
  //This is just iterating through the string calling urTxByte
  while(*szVal) 
  {
    i = urtTxByte(port, *(szVal++));
    if (i < 0)
      return utiQERROR(urtrCallReturnedError, "urtTxByte returned error state.");
  }
  return urtrSuccess;
}

//Non-blocking recieve single byte 
int urtRxByte(urtPort * port)
{
  //Returns an int: 0x00 to 0xFF is recieved char, negative values are error codes
  //First, sanity check.
  if (!port || !port->USART) 
    return utiQERROR(urtrInvalidUSART, "Null USART.");
  //Is my isart in a valid state?
  if (port->USART->ISR & USART_ISR_ORE) //Overflow error that needs clearing
    port->USART->ICR = USART_ICR_ORECF; // Clear it
  //Now, check if there's anything waiting to be read
  if(port->USART->ISR & USART_ISR_RXNE_RXFNE) //Not empty == full when only one byte
    return port->USART->RDR & port->mask; //Reading this should clear the flag,maybe mask bit 8
  return urtrNoValue; //Means no character recieved, error cleared or nothing incoming instead.
}

//Blocking recieve single byte
int urtRxByteB(urtPort * port)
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

//Blocking recieve string
int urtRxSz(urtPort * port, char * szBuffer, size_t buffSize)
{
  int i = 0; // int return from my readbyte functions to allow error state detection
  char c = 0; // character version of the int above once we know its a char
  char * p = 0; //Pointer to current insertion point in buffer

  //Smoke test
  if(!port || !port->USART || !szBuffer || buffSize < 1) 
    return utiQERROR(urtrInvalidArgument, "Invalid pointer or buffer size.");

  //Start at beginning of buffer
  p = szBuffer;

  //As long as I have buffer space left
  while(p - szBuffer < buffSize - 1) //Leave one space for a null
  {
    //Grab a character (non-blocking)
    i = urtRxByteB(port);
    //Let's check for that error state
    if(i<0) 
    {
      *p=0; //Terminate string before pulling eject
      return utiQERROR(urtrCallReturnedError, "urtRxByteB returned error state.");
    }

    //If we go here, we should have a character, so:
    c = (char)i;

    //Check for my special characters. VT100 traffic tends to be 
    //CRLF endings, so I am going to test on CR only, ignoring
    //LFs. This is my most common return point.

    if(c == '\r' || !c) //Carriage return or we were just sent a string terminator
    {
      //We're done! Terminate the string here
      *p = 0;
      //Return my size
      return p - szBuffer; 
    }
    //Ignore \n so we don't do two lines
    if(c == '\n') continue;

    //This character looks good.  Add it to the string
    *p++ = c;
  }
  //If we got here, we fell through, likely because out of space. Add a null terminator and 
  //exit with number of characters (likely BuffSize-1)
  szBuffer[buffSize-1] = 0;
  return p-szBuffer;
}

//Recieve filtered string (blocking)
//Filter is an int (*) (char) that returns true if character is to be accepted
//<ctype.h> is full of useful examples.
//Designed primarily for VT100 communication with a human, hence the echoing back.
int urtRxSzFilter(urtPort * port, char * szBuffer, size_t buffSize, urtFilter filter)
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

  int i = 0; // int return from my readbyte functions to allow error state detection
  char c = 0; // character version of the int above once we know its a char
  char * p = 0; //Pointer to current insertion point in buffer

  //TODO: Feature: add forward and back arrow support by reusing buffer, so you can reuse
  //previous line (up arrow just shows existing buffer?). Add ctrl-a ctrl-e? Could have a flag
  //that leaves buffer as is once you type a non-special character.

  //Smoke test
  if(!port || !port->USART || !szBuffer || buffSize < 1) 
    return utiQERROR(urtrInvalidArgument, "Invalid pointer or buffer size.");

  //Start at beginning of buffer
  p = szBuffer;

  //As long as I have buffer space left
  while(p - szBuffer < buffSize - 1) //Leave one space for a null
  {
    //Grab a character (blocking)
    i = urtRxByteB(port);
    //Let's check for that error state
    if(i<0) 
    {
      *p=0; //Terminate string before pulling eject
      return utiQERROR(urtrCallReturnedError, "urtRxByteB returned error state.");
    }
    //Then we should have a character so:
    c = (char)i;
    //Check for my special characters. VT100 traffic tends to be 
    //CRLF endings, so I am going to test on CR only, ignoring
    //LFs. This is my most common return point.

    if(c == '\r' || !c) //Carriage return or we were just sent a string terminator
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
      if (p > szBuffer) //But only if we're not at the beginning of the buffer
      {
        --p;
        urtTxByte(port, 0x08);
      }
      continue; //Just skip backspaces before the first character
    }

    // Now just test if we don't have a filter or if the character passes the filter
    if(!filter || filter((unsigned char) c))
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
  szBuffer[buffSize-1] = 0;
  return p-szBuffer;
}

//Some helpers for ESP AT commands
//Sends a command, waits for count response lines --- max 10!)
//Echoes commands, response lines to prtLog)
//TODO Really need a FIFO or interrupt driven version
int urtATSend(urtPort * prtAT, urtPort* prtLog, char const * szCommand, byte resCount)
{
  //Send command to prtAT and prtLog, then accept resCount returned lines,
  //(the expected number of lines int the response by the AT device),
  //echoing each to prtLog as well (prtLog allows us to monitor and debug)
  //prtLog is typically urtSysPort, but could be any usart.  NULL prtLog
  //means no logging.

  char sz[10][256]; //Scratch buffers

  //Smoke Test
  if(!prtAT || !prtAT->USART || !szCommand || resCount > 10)
    return utiQERROR(urtrInvalidArgument, "Invalid AT port, absent command, or count > 10.");
  
  //1. Echo command
  if(prtLog) 
  { 
    urtTxSz(prtLog, "Sent:-->");
    urtTxSz(prtLog, szCommand);
    urtTxSz(prtLog, "\r\n");
  }

  //2. Send to AT device
  urtTxSz(prtAT, szCommand);
  urtTxSz(prtAT, "\r\n");

  //3. Get my resCount responses
  for(byte b = 0; b < resCount; ++b)
    //4. Pull my response line
    urtRxSz(prtAT, sz[b], sizeof *sz);

  //5. Echo them
  if(prtLog) 
  { 
    for(byte b = 0; b < resCount; ++b)
    {
      urtTxSz(prtLog, "Rcvd:<--------");
      urtTxSz(prtLog, sz[b]);
      urtTxSz(prtLog, "\r\n");
    }
  }
  return urtrSuccess;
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
  {
    //Dang!  Better clean up the previously allocated Rx buffer, too
    urtRBFree(port);
    return utiQERROR(urtrRingBufferAllocationFailure, 
        "Heap allocation for Tx buffer failed.");
  }
  else port->txBufferSize = size ? size : urtRINGBUFFSIZE;

  return urtrSuccess;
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
  return urtrSuccess;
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

  int result = 0; //Used to test return value from RBPushB

  //Smoke test
  if(!port || !sz) return utiQERROR(urtrInvalidArgument, "NULL argument.");
  if(!port->txBuffer || !port->txBufferSize) 
          return utiQERROR(urtrInvalidArgument, "No ring buffer.");
  if(strlen(sz) > port->txBufferSize)
          return utiQERROR(urtrInvalidArgument, "String too large for buffer.");
  
  //Ok, if I got here, looks like I have some work to do.  Task is pretty simple:
  //push characters, one at a time, into the "end" of the current ring buffer.
  //NB, the standard string walk below is destructive of local sz.  Don't use after.
  while (*sz)
  {
    result = urtRBPushB(port, *sz++);
    if (result < 0)
      return utiQERROR(urtrCallReturnedError, "urtRBPushB returned error state.");
  }

  return urtrSuccess;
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
  //FIXME: This error checking seems waaaay too much.  Make it a condition of calling that this be good?
  uint next = 0; //Used to store calculated next insertion point

  if (!port || !port->txBuffer || port->txBufferSize < 2)
    return utiQERROR(urtrInvalidArgument, "Invalid port or transmit ring buffer not present.");

  //Figure out where the next place I'm going to write is
  next = (port->txIn + 1u) % port->txBufferSize;

  if (next == port->txOut) //Is the next place I'm about to write colliding with unread data?
    return utiQERROR(urtrBufferFull, "Transmit buffer overflow.");

  port->txBuffer[port->txIn] = c; //Write byte
  port->txIn = next; // Increment pointer (automatically wraps around because next wraps around)
  //That...should be all we need.  Which is cool, because this is something
  //we might want to call from an interrupt handler.  Want it as atomic as possible.

  return urtrSuccess;
}

//Some signatures for ring buffer management

//Reset the ring buffer (Rx).  The Tx ringbuffer is ordinarily 
//reset by being transmitted in the Tx interrupt handler.
int urtRBClear(urtPort* port) //Reset the Rx Ringbuffer
{
  //This one is trivial. Just reset the pointers to "nothing to see here"
  port->rxIn = port->rxOut = port->rxOverflow = port->rxFlags = 0;
  //Tah dah!
  return urtrSuccess;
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

  int p = 0; //Insertion point after head, 
  int c = 0; //current character rec'd
  //Smoke test
  if(!port || !buff || size < 1) return utiQERROR(urtrInvalidArgument, "Port or buffer invalid." );

  while (p < size - 1 && (c = urtRBPopB(port)) != 0) //go till 0 or out of room
    buff[p++] = c; //Insert and advance
  buff[p]=0; //Terminate string

  return urtrSuccess;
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
    //Increment insertion point and wrap if necessary
    port->rxOut = (port->rxOut + 1u) % port->rxBufferSize;
  }
  return c;
}

//Copy the contents of Rx ring buffer but leave it there
int urtRBPeek(urtPort* port, char * buff, size_t size)
{
  return urtrSuccess;
}

