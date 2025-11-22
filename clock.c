#include "clock.h"
#include <stm32g031xx.h>
#include <stdio.h>

void _CLOCK_PLL_To_64 (void)
{
  unsigned int temp = 0; // Intermediate scratch for editing registers

  // Step 1 - bring the power range to ‘Range 1’ (high performance mode). Adjust wait states for FLASH to prepare 
  //          for higher frequency operation. Sections 5.2.8, 3.3.4, 4.4.1, and 4.1.4 in RM0444 should be consulted 
  //          for this change. The procedure:
  //
  //    (a) program VOS to 01 in PWR_CR1 -> note odd restrictions on writing VOS bits!
  //          The VOS bits do not permit 11 or 00, so we must write both bits simultaneously
  //          to go from 10 <-> 01.
  temp = PWR->CR1; //Get the current state
  temp &= ~PWR_CR1_VOS_Msk; //Clear the bits in my copy
  temp |= 01 << PWR_CR1_VOS_Pos; //Write 01 (Power Range 1) into the field
  PWR->CR1 = temp; // Set/unset all bits in one operation.

  //    (b) wait for VOSF to clear
  while(PWR->SR2 & PWR_SR2_VOSF_Msk){;;}

  //Also turn on instruction cache (see (e) below)
  FLASH->ACR |= FLASH_ACR_ICEN_Msk;
  //and the prefetch  (see (e) below)
  FLASH->ACR |= FLASH_ACR_PRFTEN_Msk;

  //    (c) adjust wait states (and FLASH options) for the desired frequency in FLASH_ACR
  //        3.7.1: Latency is a three-bit register, and the value I want (2 latency) is 010
  FLASH->ACR &= ~FLASH_ACR_LATENCY_Msk; //Clear
  FLASH->ACR |= 0b010 << FLASH_ACR_LATENCY_Pos;
  while((FLASH->ACR & FLASH_ACR_LATENCY_Msk) != 0b010 << FLASH_ACR_LATENCY_Pos) {;;} //Wait for it to set
  //    (d) continue with increase to system frequency procedure (below)
  //    (e) While you are digging around in FLASH_ACR, you can turn on the instruction cache and CPU prefetch options. 
  //           We are somewhat immune to the drawbacks of these performance enhancing options, so we can turn them on. 
  //           NOTE: adjusting the FLASH_ACR latency settings requires that we wait for the register to reflect 
  //                 the changes we requested. 

  // Step 2 - configure the necessary primary and secondary clocks, and make clock selections:
  //    (a) Turn on the HSI16 clock in the RCC_CR register, and wait for it to be ready.
  RCC->CR |= RCC_CR_HSION_Msk;
  while(!(RCC->CR & RCC_CR_HSIRDY_Msk)) {;;} //Wait for it to be ready
  //Move the system clock over to HSI16, in case it is currently pointed at the PLL
  //Select HSI16 as the clock source for SYSCLK (RCC_CFGR)
  RCC->CFGR &= ~RCC_CFGR_SW_Msk;
  RCC->CFGR |= 0b000 << RCC_CFGR_SW_Pos; //5.4.3: 000 is HSISYS
  //wait to be sure it took:
  while((RCC->CFGR & RCC_CFGR_SWS_Msk) != (0b000 << RCC_CFGR_SWS_Pos)) {;;}
  //    (b) Bring up the PLLRCLK at 64MHz, and select it as the SYSCLK (section 5.2.4):
  //        (i) Turn off the PLL in RCC_CR.
  RCC->CR &= ~RCC_CR_PLLON_Msk;
  //        (ii) Wait for the PLL to fully stop (RCC_CR_PLLRDY)
  while(RCC->CR & RCC_CR_PLLRDY_Msk){;;} //A 1 in this bit means locked and ready for use, we want 0
  //        (iii) Configure RCC_PLLCFGR as:
  temp =    0b001 << RCC_PLLCFGR_PLLR_Pos   | // /2
              0b0 << RCC_PLLCFGR_PLLREN_Pos | //Disable
            0b011 << RCC_PLLCFGR_PLLQ_Pos   | // /4
              0b0 << RCC_PLLCFGR_PLLQEN_Pos | //Disable
           0b00001 << RCC_PLLCFGR_PLLP_Pos  | // /2
              0b0 << RCC_PLLCFGR_PLLPEN_Pos | //Disable
        0b0001000 << RCC_PLLCFGR_PLLN_Pos   | // X8
            0b000 << RCC_PLLCFGR_PLLM_Pos   | // /1
             0b10 << RCC_PLLCFGR_PLLSRC_Pos;  // HSI
  RCC->PLLCFGR = temp; // Write everything at once (only do this if happy changeing EVERY field in the register
  //        (iv) Enable PLLREN in RCC_PLLCFGR (this can’t be done at the same time changes are made to the PLL factors)
  RCC->PLLCFGR |= RCC_PLLCFGR_PLLREN_Msk;
  //        (v) Turn on the PLL in RCC_CR
  RCC->CR |= RCC_CR_PLLON_Msk;
  //        (vi) Wait for the PLL to be ready (RCC_CR_PLLRDY)
  while(!(RCC->CR & RCC_CR_PLLRDY_Msk)){;;}
  //        (vii) Select PLL as the clock source for SYSCLK (RCC_CFGR)
  RCC->CFGR &= ~RCC_CFGR_SW_Msk;
  RCC->CFGR |= 0b010 << RCC_CFGR_SW_Pos; //5.4.3: 010 is PLLRCLCK
  //wait to be sure it took:
  while((RCC->CFGR & RCC_CFGR_SWS_Msk) != (0b010 << RCC_CFGR_SWS_Pos)) {;;}
  //Reset System Core Clock value
  SystemCoreClock = 64000000;
  //SystemCoreClockUpdate(); //USING CMSIS, BAD AJ?
  //printf("System core clock = %u",SystemCoreClock);
}