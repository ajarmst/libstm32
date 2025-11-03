#include "usart.h"
#include "gpio.h"
#include <stdio.h>

// non-generic version of port init
// NOTE: assumes USART2 on PA2/PA3
void _USART_Init_USART2 (long bus_rate, long baud_rate)
{
  // Ensure that the port clock is turned on for GPIOA
 if(_GPIO_ClockEnable(GPIOA)) utiError(gpieErrClock, __PRETTY_FUNCTION__, 
    "Port unavailable", utieHang);;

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

// generic blocking TxByte function
void _USART_TxByte (USART_TypeDef * pUSART, unsigned char data)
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
int _USART_RxByte (USART_TypeDef * pUSART, unsigned char * pData)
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

void _USART_TxStringXY (USART_TypeDef * pUSART, int iCol, int iRow, char * pStr)
{
  _USART_GotoXY(pUSART, iCol, iRow);
  _USART_TxString(pUSART, pStr);

}

void _USART_ClearScreen (USART_TypeDef * pUSART)
{
  //Use the \x1b[2J and \x1b[H escape sequences to clear the screen and go home.
}

unsigned char _USART_RxByteB (USART_TypeDef * pUSART)
{
  //Block waiting for USART_ISR_RXNE_RXFNE to set
  //Return the value RDR
  return 0;
}

int _USART_RxString (USART_TypeDef * pUSART, unsigned char * pTargetBuffer, unsigned short iBufferLength, _USART_RX_ENFORCE EnforceType)
{
  //If the target buffer is NULL or the buffer length is < 1, return 0
  //While the target index (starts at 0) is less than the buffer length - 1:
  //Block waiting for a character from the terminal
  //If the character is ‘backspace’ (consult ASCII table), backup the target 
      //index (if possible, and echo the backspace character to the terminal
  //If the character is ‘enter’, set the current buffer target to NUL and 
      //return the target position
  //Depending on the enforcement type, if the character is valid, set the 
      //current buffer target to the received character, echo it, and advance 
      //the target position.
  //If the target position equals the buffer length - 1, set the target buffer 
      //at the target position to NUL (or just blindly set the last buffer position
      //to NUL).
  //Return the target position
  return 0;
}



