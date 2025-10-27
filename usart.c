#include "usart.h"
#include "gpio.h"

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
  return 0;
}
