#include "usart.h"

// non-generic version of port init
// NOTE: assumes USART2 on PA2/PA3
void _USART_Init_USART2 (long bus_rate, long baud_rate)
{

  // Ensure that the port clock is turned on for GPIOA

  // Ensure that the peripheral clock is enabled for USART2 (RCC_APBENR1 (RM::5.4.15))

  // Set pins PA2 and PA3 to alternate function 1 (DS::P40)

  // Turn on the transmitter and receiver for the USART (USART_CR1 (RM::33.8.1))

  // Set the BAUD rate for the UART, using 10x fixed point arithmetic conversion 
  // with the provided bus rate and desired BAUD rate in the calculation. (USART_BRR (RM::33.8.5))
  
  // Turn on the USART (USART_CR1 (RM::33.8.1)) (must be done after configuration) 

}

// generic blocking TxByte function
void _USART_TxByte (USART_TypeDef * pUSART, unsigned char data)
{
  // Wait for the TXFNF flag of USART_ISR to set (USART_ISR (RM::33.8.9)). 
  // Note: the TXFNF register name is odd in the derivative file!

  // Write the data to USART_TDR (USART_TDR (RM::33.8.13))

}

// generic non-blocking RxByte function
int _USART_RxByte (USART_TypeDef * pUSART, unsigned char * pData)
{

  return 0;
}
