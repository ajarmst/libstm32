// I2C library
//
// Basic I2C functions, intended to be used in device specific libraries
//
// AJ Armstrong, based on work by Simon Walker
////////////////////////////////////////////////////////////////////////

#include "i2c.h"
#include "util.h"

//Below refactored with helper functions with AI assistance

//Initialize the I2C System at module mod.  Does NOT handle reinitialization with 
//the possibility of attached devices trying to use the bus.
//FIXME:  Maybe add some sort of i2cReset that handles restarting, see Simon's code
int i2cInit(I2C_TypeDef* mod, i2cSpeed spd)
{
  uint u = 0; // Scratch value for registers.

  //Smoke test for arguments and implemented features to bail early
  if (mod != I2C1 || (spd != i2csStandard && spd != i2csFast))
    return utiQERROR(i2crInvalidArgument, "Invalid port or unsupported speed");

  //FIXME: Whole bunch of assumptions right now:
  //   (1) Devices on bus are idle
  //   (2) I2C1 is the I2C system we are using
  //   (3) Hardcoded TIMINGR constants for speed should actually be calculated or
  //       at least somewhat generic.

  //Turn off the module before changing its settings
  mod->CR1 &= ~I2C_CR1_PE_Msk;

  //FIXME: Currently only supports I2C1 clock, what about other I2C modules?
  //First, ensure I2C1 is using HSI16
  u = RCC->CCIPR;
  u &= ~0b00000000000000000011000000000000; //Clear I2C1 clock source
  u |=  0b00000000000000000010000000000000; //10 is HSI16
  RCC->CCIPR = u;

  //Turn on Analog filter
  mod->CR1 &= ~I2C_CR1_ANFOFF_Msk; //Clear filter bit

  //Set speed (FIXME: Lose magic numbers, complete options)
  switch(spd)
  {
    case i2csStandard:
      mod->TIMINGR = 0x00503D58; //100 Mhz
      break;
    case i2csFast:
      mod->TIMINGR = 0x00300617; //400 MHz
      break;
    default:
      return utiQERROR(i2crInvalidArgument, "Selected speed option unsupported.");
  }

  //Enable clock stretching
  mod->CR1 &= ~I2C_CR1_NOSTRETCH_Msk;

  //Turn on the I2C module
  mod->CR1 |= I2C_CR1_PE;

  return i2crSuccess;
}

int i2cWrite(I2C_TypeDef* port, byte address, byte length, byte* data, i2cEnd end)
{
  int i = 0; //Scratch and loop counter
  int rv = 0; //Storage for return values that need inspection

  //Smoke Tests
  if(!port || !length || !data)
    return utiQERROR(i2crInvalidArgument, "Null argument to function.");

  if (address > 0x7fu || (end != i2ceSoftware && end != i2ceHardware))
    return utiQERROR(i2crInvalidArgument, "Invalid I2C address or end mode.");

  //Wait for device not to be busy
  for (unsigned n = 0; port->ISR & I2C_ISR_BUSY; ++n) 
  {
    if (n == utiTIMEOUT)
        return utiQERROR(i2crFail, "Timed out waiting for I2C bus idle.");
  }

  //Send the address to SADD 7:1 (ie 7 bits, lsb at bit 1)
  port->CR2 &= ~I2C_CR2_SADD_Msk;
  port->CR2 |= (uint)address << 1; //Need to shift by one bit.

  //Send the number of bytes to expect
  port->CR2 &= ~I2C_CR2_NBYTES_Msk;
  port->CR2 |= length << I2C_CR2_NBYTES_Pos;

  //Set to write mode
  port->CR2 &= ~I2C_CR2_RD_WRN_Msk;

  //Set our autoend option
  port->CR2 &= ~I2C_CR2_AUTOEND_Msk;
  port->CR2 |= ((uint) end) << I2C_CR2_AUTOEND_Pos;

  //Should be ready to go now.  Send the start condition.
  port->CR2 |= I2C_CR2_START;

  for (i = 0; i < length; ++i) 
  {
    rv = i2cWaitRead(port, I2C_ISR_TXIS);
    if (rv != i2crSuccess)
        goto transfer_error;

    port->TXDR = data[i];
  }

  rv = i2cWaitRead(port, end == i2ceHardware
                      ? I2C_ISR_STOPF
                      : I2C_ISR_TC);
  if (rv != i2crSuccess)
    goto transfer_error;

  if (end == i2ceHardware)
    port->ICR = I2C_ICR_STOPCF;

  return i2crSuccess;

  transfer_error:
    if (i2cClean(port))
        return utiQERROR(i2crFail, "I2C cleanup from failed write transfer also failed.");

    return utiQERROR(rv, "I2C write transfer failed.");
}

int i2cRead(I2C_TypeDef* port, byte address, byte length, byte* data, i2cEnd end)
{
   int i = 0; //Scratch and loop counter
   int rv = 0; //For inspecting return values

   // Some standard smoke tests
  if(!port || !length || !data)
    return utiQERROR(i2crInvalidArgument, "Null argument to function.");

  if (address > 0x7fu || (end != i2ceSoftware && end != i2ceHardware))
    return utiQERROR(i2crInvalidArgument, "Invalid I2C address or end mode.");

  //Send the address to SADD 7:1 (ie 7 bits, lsb at bit 1)
  port->CR2 &= ~I2C_CR2_SADD_Msk;
  port->CR2 |= (uint)address << 1; //Need to shift by one bit.

  //Send the number of bytes to expect
  port->CR2 &= ~I2C_CR2_NBYTES_Msk;
  port->CR2 |= length << I2C_CR2_NBYTES_Pos;

  //Set to read mode
  port->CR2 |= I2C_CR2_RD_WRN;

  //Set our autoend option
  port->CR2 &= ~I2C_CR2_AUTOEND_Msk;
  port->CR2 |= ((uint) end) << I2C_CR2_AUTOEND_Pos;

  //Should be ready to go now.  Send the start condition.
  port->CR2 |= I2C_CR2_START;
 
  for (i = 0; i < length; ++i) 
  {
    rv = i2cWaitRead(port, I2C_ISR_RXNE);
    if (rv != i2crSuccess)
        goto transfer_error;

    data[i] = (byte)port->RXDR;
  }

  rv = i2cWaitRead(port, end == i2ceHardware? I2C_ISR_STOPF : I2C_ISR_TC);
  if (rv != i2crSuccess)
    goto transfer_error;

  if (end == i2ceHardware)
    port->ICR = I2C_ICR_STOPCF;

  return i2crSuccess;

  transfer_error:
    if (i2cClean(port))
        return utiQERROR(i2crFail, "I2C read transfer and cleanup failed.");

    return utiQERROR(rv, "I2C read transfer failed.");
}

//A more robust utiWaitUntil specifically for waiting for a character to arrive
//and the possible issues that might pop up.
//bit is which bit in the isr to test (RXNE, TC, STOPF, etc)
int i2cWaitRead(I2C_TypeDef *port, uint bit)
{
    uint isr = 0; //Scratch for ISR register
    uint u = 0; //Loop counter

    for (u = 0; u <= utiTIMEOUT; ++u) {
        isr = port->ISR; //Read ISR

        if (isr & (I2C_ISR_ARLO | I2C_ISR_BERR)) //Error?
            return i2crFail;
        if (isr & I2C_ISR_NACKF) //NAK?
            return i2crNAK;
        if (isr & bit) //The field I care about?
            return i2crSuccess; //Will return this for STOP if stop is what is being tested
        if (isr & I2C_ISR_STOPF)
            return i2crStop;  // STOP before the expected event
    }
    return i2crFail;       
}

// Assumes one controller on the bus and no ISR clearing I2C flags.
// Used primarily in error recovery.  Attempts to leave I2C bus and
// devices in a useable state.
// port is the I2C port of interest (eg I2C1)
int i2cClean(I2C_TypeDef *port)
{
    uint u = 0; //Scratch, loop counter
    uint isr = port->ISR; //Current state of ISR register

    // Reasons for failure
    //  NACK: hardware generates STOP.
    //  ARLO: we lost the bus; do not request STOP.
    //  STOPF: STOP has already happened.
    //  Otherwise, attempt STOP if the bus is still busy.
    if ((isr & I2C_ISR_BUSY) &&
        !(isr & (I2C_ISR_ARLO | I2C_ISR_NACKF | I2C_ISR_STOPF)))
    {
        port->CR2 = (port->CR2 & ~I2C_CR2_START) | I2C_CR2_STOP; //Send STOP
    }

    // Now wait for the ISR to update.  Can't use i2cWaitRead() as it'll just
    // return the same error we're cleaning up. Borrows utiTIMEOUT (viz util.h) 
    // for number of times to try before giving up.
    for (u = 0; u < utiTIMEOUT; ++u) {
        if ((isr & (I2C_ISR_STOPF | I2C_ISR_ARLO)) || !(isr & I2C_ISR_BUSY)) 
            break; //There we go.  Carry on.
        isr = port->ISR; // Nope.  Read it again.
    }

    //Did we time out above, or succeed?
    if(u >= utiTIMEOUT)
      return utiQERROR(utirTimeout, "Timeout waiting for I2C device to clear.");

    u = 0; //Retask our scratch uint
    //Set the bits in ICR where we have relevant flags active in the status register
    if (isr & I2C_ISR_STOPF) u |= I2C_ICR_STOPCF;
    if (isr & I2C_ISR_NACKF) u |= I2C_ICR_NACKCF;
    if (isr & I2C_ISR_BERR)  u |= I2C_ICR_BERRCF;
    if (isr & I2C_ISR_ARLO)  u |= I2C_ICR_ARLOCF;
    port->ICR = u; //Write those flags to the control register

    // Discard any unread byte or queued transmit byte from this attempt.
    if (isr & I2C_ISR_RXNE)
        (void)port->RXDR; //Read clears RXDR
    if (!(isr & I2C_ISR_TXE))
        port->ISR = I2C_ISR_TXE;  // Set TXE to flush TXDR.

    if (!(isr & (I2C_ISR_STOPF | I2C_ISR_ARLO)) &&
        (isr & I2C_ISR_BUSY))
        return i2crFail;         // Unsuccessful in cleaning

    return i2crSuccess;         // Nothing went wrong.
}

