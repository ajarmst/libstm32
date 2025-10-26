#include "uart.h"
#include "gpio.h" //For the pin enable and alternate function stuff

// non-generic version of port init
// NOTE: assumes USART1 on PA9/PA10
void _USART_Init_USART1 (long bus_rate, long baud_rate)
{
    long brr = 0; // The value that will one day be in the baud rate register
    //You want to use a pin, you have to turn on a clock
    //but I already have a perfectly good function for that...
    _GPIO_ClockEnable(GPIOA); //my SetPinAlt...already does this, but...

    //Turn on alternate function mode, with alternate function AF1 for
    //both pins (see notes for Port A alternate functions by pin)
    _GPIO_SetPinAlternateFunction(GPIOA, 9, 0b001u);
    _GPIO_SetPinAlternateFunction(GPIOA, 10, 0b001u);

    //Now set the baud rate, using an old trick for rounding rather than truncating
    //without having to use floating point
    brr = ((bus_rate * 10 / baud_rate) + 5) / 10;
}

// non-generic version of port init
// NOTE: assumes USART2 on PA2/PA3
void _USART_Init_USART2 (long bus_rate, long baud_rate)
{
    //You want to use a pin, you have to turn on a clock
    //but I already have a perfectly good function for that...
    _GPIO_ClockEnable(GPIOA); //my SetPinAlt...already does this, but...
    //Also start the USART2-specific clock 
    RCC->APBENR1 |= RCC_APBENR1_USART2EN;   // Enable USART2 clock

    //Turn on alternate function mode, with alternate function AF1 for
    //both pins (see notes for Port A alternate functions)
    _GPIO_SetPinAlternateFunction(GPIOA, 2, 0b001u);
    _GPIO_SetPinAlternateFunction(GPIOA, 3, 0b001u);

    //Now set the baud rate, using an old trick for rounding rather than truncating
    //without having to use floating point (baud rate is base 10, so round on tenths)
    USART2->BRR = ((bus_rate * 10ul / baud_rate) + 5ul) / 10ul;

    //Turn on the transmitter and receiver for UART2, as well as device itself.
    USART2->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

// generic blocking TxByte function
// (i.e. 'Send this character as soon as you are able')
void _USART_TxByte (USART_TypeDef * pUSART, unsigned char data)
{
    //Block until I'm allowed to send
    

}

// generic non-blocking RxByte function
// (i.e. 'Go see if there's a character there, and come back if not.')
int _USART_RxByte (USART_TypeDef * pUSART, unsigned char * pData)
{
  return urteSuccess;
}

//////////////////////////////////////////////////////////////////////
// AJA's Interface
//////////////////////////////////////////////////////////////////////


int urtInit(USART_TypeDef* pUSART, urtBaud baud, urtDirection direct, int interupt)
{
  
  return urteSuccess;
}

int urtSendByte(USART_TypeDef* pUSART, byte const* b)
{
  
  return urteSuccess;
}

int urtRecvByte(USART_TypeDef* pUSART, byte* pb)
{
  
  return urteSuccess;
}

int urtSendString(USART_TypeDef* pUSART, char const * sz)
{
  
  return urteSuccess;
}

int urtRecvString(USART_TypeDef* pUSART, char * sz, int buff_size)
{
  
  return urteSuccess;
}
