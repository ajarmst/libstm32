#include <stm32g0xx.h>
#include "clock.h"
#include "util.h"

///////////////////////////////////////////////////////////////////////
// CMPE2150 - 1251 Standard Interface
///////////////////////////////////////////////////////////////////////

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
          0b00001 << RCC_PLLCFGR_PLLP_Pos   | // /2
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

//Demonstrating the basic steps to set the System Clock to 40MHz (from 16MHz)
  //After doing my research, I've determined that, for 40 MHz via PLL R:
  // (a) - 5.2.8 - I need voltage range 1 to go above 16MHz
  // (b) - 3.3.4 - In voltage range 1, I need 1 wait state for FLASH read latency
  // (c) - 5.4.4 - fvco = fpllin x (N/M) = 16MHz (HSI) x (N/M)
  //                To get to 40 MHz, I want fvco to be a multiple of 40 (80, 120, ...)
  //                80 is pretty doable as 16/2 X 10 -> N=10, M=5. (Check 5.4.4 for allowable ranges)
  //                To get 40, we just set the R divisor to 2. 
void _CLOCK_PLL_To_40 (void)
{
  unsigned int temp = 0; // Intermediate scratch for editing registers

  //Demonstrating the basic steps to set the System Clock to 40MHz (from 16MHz)

  //After doing my research, I've determined that, for 40 MHz via PLL R:
  // (a) - 5.2.8 - I need voltage range 1 to go above 16MHz
  // (b) - 3.3.4 - In voltage range 1, I need 1 wait state for FLASH read latency
  // (c) - 5.4.4 - fvco = fpllin x (N/M) = 16MHz (HSI) x (N/M)
  //                To get to 40 MHz, I want fvco to be a multiple of 40 (80, 120, ...)
  //                80 is pretty doable as 16/2 X 10 -> N=10, M=5. (Check 5.4.4 for allowable ranges)
  //                To get 40, we just set the R divisor to 2. 

  // (1) 4.4.1 - Configure the voltage range to set voltage range 1. NB: THE VOS FIELD DOESN'T PERMIT
  //     WRITING 00 or 11. So we will just use a temporary variable to write it all at once.
  temp = PWR->CR1; //Get the current state
  temp &= ~PWR_CR1_VOS_Msk; //Clear the bits in my copy
  temp |= 01 << PWR_CR1_VOS_Pos; //Write 01 (Power Range 1) into the field
  PWR->CR1 = temp; // Set/unset all bits in one operation.
  //*** 4.4.6 Wait for VOSF to clear by watching VOSF in status register two, until it is 0
  //    This lets us know our voltage scaling is complete.
  while(PWR->SR2 & PWR_SR2_VOSF_Msk){;;} //Loop until VOSF is a zero

  // (2) 3.7.1 - Set Flash wait states (latency)
  FLASH->ACR &= ~FLASH_ACR_LATENCY_Msk; //Clear existing bits9
  FLASH->ACR |= 0b001 << FLASH_ACR_LATENCY_Pos; // (1 latency) is 001 - 3.7.1
  // 3.7.1 for this field says "a new write becomes effective when it returns the same value upon read"
  // so, let's wait until we can read that same value back...
  while((FLASH->ACR & FLASH_ACR_LATENCY_Msk) != 0b001 << FLASH_ACR_LATENCY_Pos) {;;} //Wait for it to set

  // (3) Before I configure the PLL, I need to make sure I'm not already using it. I also need to make
  //     sure the HSI16 clock source is up and running, because I will use that for the PLL input
  //     source.
  // 5.4.1 First, we'll fire up the HSI and make sure it's stable
  RCC->CR |= RCC_CR_HSION_Msk; // Turn on HSI
  while(!(RCC->CR & RCC_CR_HSIRDY_Msk)) {;;} //Wait for it to be ready
  // 5.4.3 Move the system clock over to HSI16, in case it is currently pointed at the PLL
  RCC->CFGR &= ~RCC_CFGR_SW_Msk; //Clear the existing field
  RCC->CFGR |= 0b000 << RCC_CFGR_SW_Pos; //5.4.3: 000 is HSISYS
  // Wait to confirm that we are using HSI ---See the notes for SWS in 5.4.3
  while((RCC->CFGR & RCC_CFGR_SWS_Msk) != (0b000 << RCC_CFGR_SWS_Pos)) {;;}
 
  // (4) 5.4.1 Now that we're sure we're not using the PLL for our system clock, 
  //     shut it down for configuration
  RCC->CR &= ~RCC_CR_PLLON_Msk;
  //Wait to confirm it is properly stopped.
  while(RCC->CR & RCC_CR_PLLRDY_Msk){;;} //A 1 in this bit means locked and ready for use, we want 0
  
  // (5) 5.4.4 We can finally input our settings into the PLL configuration register.  I'm just going to
  //     construct all the values.  Although I don't care about P and Q clocks right now, I'm going to
  //     disable them and put some typical values in, because I'm rewriting the whole register rather
  //     that one field at a time.  Other than R, important settings here are toward the end: N, M, and 
  //     the selection of HSI as the source clock. See individual field descriptions for values.
  temp =    0b001 << RCC_PLLCFGR_PLLR_Pos   | //R is /2 (Take the fvco (80MHz) and divide by 2)
              0b0 << RCC_PLLCFGR_PLLREN_Pos | //Disable R (for now, will enable after this configuration)
            0b011 << RCC_PLLCFGR_PLLQ_Pos   | //Q is /4
              0b0 << RCC_PLLCFGR_PLLQEN_Pos | //Disable Q
          0b00001 << RCC_PLLCFGR_PLLP_Pos   | //P is /2 
              0b0 << RCC_PLLCFGR_PLLPEN_Pos | //Disable P 
        0b0001010 << RCC_PLLCFGR_PLLN_Pos   | //N is X10 (This would set my fvco to 160MHz, except...)
            0b001 << RCC_PLLCFGR_PLLM_Pos   | //M is /2 (this subsequently divides it by 2 for 80MHz)
             0b10 << RCC_PLLCFGR_PLLSRC_Pos;  //HSI16 src
  RCC->PLLCFGR = temp; // Write everything at once (only do this if happy changing EVERY field in the register)
  // Enable PLL R now that configuration is complete.
  RCC->PLLCFGR |= RCC_PLLCFGR_PLLREN_Msk;

  // (6) 5.4.1 OK.  The PLL is now configured for a 40 MHz PLLRCLK.  We can turn it on, wait for
  //     it to be stable, then shift over to using it as my source clock.
  RCC->CR |= RCC_CR_PLLON_Msk; // Turn on the PLL
  while(!(RCC->CR & RCC_CR_PLLRDY_Msk)){;;} // Wait for the PLL to be ready (RCC_CR_PLLRDY)
  // 5.4.3 Use PLLR as the clock source for SYSCLK
  RCC->CFGR &= ~RCC_CFGR_SW_Msk;
  RCC->CFGR |= 0b010 << RCC_CFGR_SW_Pos; //5.4.3: 010 is PLLRCLCK
  //wait to be sure it took (this is another of those fields you can read back to confirm)
  while((RCC->CFGR & RCC_CFGR_SWS_Msk) != (0b010 << RCC_CFGR_SWS_Pos)) {;;}
  //Reset System Core Clock value so other functions using it don't break.
  SystemCoreClock = 40000000;
}

///////////////////////////////////////////////////////////////////////
// AJA's Interface
///////////////////////////////////////////////////////////////////////

//Settings for the board.  This should likely be transferred to a nucleo header.
//TODO: Yeah, need to normalize all this.  

clkSetting clk40Mhz;
clkSetting clk64Mhz =
  {
    64000000, //sysCoreClock
    clkvHigh, //vRange;
    {//flashConfig
        2,//waitStates
        1,//cache on
        1 //preFetch on
    },
    clksPLLR, // sysSource // The primary system clock source for this setting
    1, //sysDiv // General divider for that source, not relevant to PLL
    {//pllConfig; //PLL Configuration 
      clksHSI16, //source; //Where to get the VOC input (16MHz)
      0, // M PLL VOC Divisor (0 is /1)
      8, // N PLL VOC Multiplier (8) 16*8 = 128 MHz
      1, // PLLPCLK Divisor (/2) - 64 MHz
      3, // PLLQCLK Divisor (/4) - 32 MHz
      1, // PLLRCLK Divisor (/2) - 64 MHz
      clkePLLR //Bit flags for which (P,Q,R) channels enables (just R here)
    },
    clksSysClk, // The source that should be directed to the MCO pin
    1   // General divider for that source on the MCO (if relevant)
  };

//This describes a system clock source that will work for any VOC/FLASH (etc.) setting.
//On my stm32g03x, it would be HSISYS: HSI16 divided by 2 (because 8 MHz and lower supports any VOS/FLASH)
clkSource clkSafeClock = clksHSISYS; //Source to be used when in "safe to change" mode.
uint clkSafeDivider = 2; //Divider for that source

int clkInit(clkSetting set)
{
  int rv=0;  //for holding potential error returns
  //Settings test
  if (set.sysSource < clksNone || set.sysSource > clkMAXCOREENUM)
    return utiQERROR(clkrUnsupported, "Selected source not valid for system clock.");
    
  //Smoke test
  if(set.sysCoreClock > clkLIMITSYSCORE)
    return utiQERROR(clkrLimitViolation, "Requested system core clock exceeds device limit.");

  //Is requested voltage sane?
  if (set.vRange != clkvHigh && set.vRange != clkvLow)
    return utiQERROR(clkrInvalidArgument, "Requested VOS not supported.");

  //Contract requires we not get our greasy fingers on anything if clksNone is selected
  //so let's just bail now
  if(set.sysSource == clksNone)
  {
    //Theoretically, this function in another life could modify the system clock
    //so, even in this trivial case, we will update it. You know. Just in case.
    SystemCoreClockUpdate();
    //And then we just bail
    return clkrSuccess;
  }

  //1. Go to safe source
  rv = clkSetClock(clkSafeClock, clkSafeDivider);
  if (rv)
    return utiQERROR(utirPropagated + rv, "Failed to configure safe clock.");
  rv = clkSetSysClock(clkSafeClock);//My standard safe source
  if (rv)
    return utiQERROR(utirPropagated + rv, "Failed to assign safe clock to system.");
 
  //2. Set flash wait states in FLASH_ACR:LATENCY and confirm (3.3.4)
  //3. Set correct Voltage Range in PWR_CR1:VOS, simultaneous write (4.4.1)

  //Order to safely do 2 and 3 depends on whether voltage going up
  if (set.vRange == clkvHigh)
  {
    // Raise voltage before applying Range-1 Flash settings.
    rv = clkSetVOS(set.vRange);
    if (rv)
      return utiQERROR(utirPropagated + rv, "Failed to set VOS.");

    rv = clkSetFlash(set.flashConfig);
    if (rv)
      return utiQERROR(utirPropagated + rv, "Failed to apply flash settings.");
  }
  else
  {
    // Prepare Flash before reducing voltage.
    rv = clkSetFlash(set.flashConfig);
    if (rv)
      return utiQERROR(utirPropagated + rv, "Failed to apply flash settings.");

    rv = clkSetVOS(set.vRange);
    if (rv)
      return utiQERROR(utirPropagated + rv, "Failed to set VOS.");
  }

  //4. Manipulate new (sources) to new speeds
  if(set.pllConfig.source) // do we need to configure PLL?
  {
    rv = clkSetPLL(set.pllConfig);
    if (rv)
      return utiQERROR(utirPropagated + rv, "Failed to configure PLL.");
  }

  rv = clkSetClock(set.sysSource, set.sysDiv); //Configure clock
  if (rv)
    return utiQERROR(utirPropagated + rv, "Failed to prepare system clock source.");

  //5. Set new source.
  rv = clkSetSysClock(set.sysSource);
  if (rv)
    return utiQERROR(utirPropagated + rv, "Failed to select system clock.");

  //Aaand let's just go ahead and make sure we register any changes
  SystemCoreClockUpdate();
  return clkrSuccess;
}

//Set the current system clock to the identified source.  Assumes source
//is already set up and stable.
int clkSetSysClock(clkSource src)
{
  //The field for the actual clock source selection will be one less
  //because I reserved the 0 value in clkSource for "none".
  uint clkField = (uint)src - 1u;

  if (src == clksNone)
    return clkrSuccess; //No change requested.

  if (src < clksHSISYS || src > clkMAXCOREENUM)
    return utiQERROR(clkrUnsupported, "Selected source not valid for system clock.");

  //Insert the new clock source into the register
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW_Msk) | (clkField << RCC_CFGR_SW_Pos);

  //Make sure it switched
  utiWAITUNTIL((RCC->CFGR & RCC_CFGR_SWS_Msk) == (clkField << RCC_CFGR_SWS_Pos));

  //Recalculate system clock from the actual current state of clocks.
  SystemCoreClockUpdate();

  return clkrSuccess;
}

//Enable/prepare clk, applying div where supported.
//div is an actual divisor; zero preserves the current divisor.
//clksNone performs no clock configuration.
int clkSetClock(clkSource clk, uint div) 
{
  uint u = 0; //Generic scratch register or field
  switch(clk)
  {
    case clksNone: //What?  Why? Assumed to mean "don't do anything", so we won't.
      break;

    case clksHSISYS:
    if (div) //Only change if non-zero
    {
      switch (div) // Going to use scratch for our field for writing to register
      {//Div is really a power of two exponent in application.  Behold my 
       //implementation of lb(n).
        case   1: u = 0; break;
        case   2: u = 1; break;
        case   4: u = 2; break;
        case   8: u = 3; break;
        case  16: u = 4; break;
        case  32: u = 5; break;
        case  64: u = 6; break;
        case 128: u = 7; break;
        default:
          return utiQERROR(clkrUnsupported,"Unsupported HSISYS divisor.");
      }
    }

    // Enable HSI16 and wait until stable.
    RCC->CR |= RCC_CR_HSION_Msk;
    utiWAITUNTIL(RCC->CR & RCC_CR_HSIRDY_Msk);

    // Zero requests enabling only, only modify the divider if non-zero
    if (div)
      RCC->CR = (RCC->CR & ~RCC_CR_HSIDIV_Msk) | (u << RCC_CR_HSIDIV_Pos);
    break; //End of clkHSISYS
    
    //This function is the wrong one for setting up PLL, so we'll just ignore, assuming it gets handled in outer scope
    //There is a reason for silently accepting this.  It lets the calling scope (probably my main setup program)
    //just pass the selected system clock into this routine without checking if it is a pll source.  The outer scope
    //is assumed to have set up the PLL in a separate call, and doesn't need to worry about whether the supplied
    //clock is from the PLL or not. If it is, just pass through.  (NB: CALLING SCOPE IS ASSUMED TO HAVE PROPERLY
    //CONFIGURED THE PLL ALREADY, SO THIS REQUEST IS EFFECTIVELY SILENTLY IGNORED UNLESS IT IS DERANGED.)
    //TODO: Consider if it makes more sense to simply call the appropriate PLL configuration from in here instead of outer.
    // The reason I didn't do so originally is that it requires me to send a bunch of extra parameters in here for the
    // PLL config. In this context, I only know a clock and a divider.  The problem is the divider, which is 
    // complicated in the PLL, requiring 3 values.  I don't want to have to keep passing all that context around
    // if I don't actually need it.  In effect, I've split the effort into parallel functions: this one configures most
    // of the clocks, and the other sets up the three pll clocks, which are a bit interdependant.  I *could* define a table
    // that translates the various coherent divisors into a set of N,M, etc.  Main issue: fucking with that to change the
    // R clock also affects the other two clocks.  Still, if we only need to support a finite set of options...
    case clksPLLP: case clksPLLQ: case clksPLLR:
      //Nothing to do here, but if someone is trying to divide these, it's a problem (we'll accept both 0 and 1)
      return (div==0 || div ==1) ? clkrSuccess : utiQERROR(clkrUnsupported, "Clock is non-divisable.");
      break;

    case clksHSI16: //HSI## are fixed clocks without a source or divider
      if (div > 1)
        return utiQERROR(clkrUnsupported,"Clock is non-divisible.");

      RCC->CR |= RCC_CR_HSION_Msk; //Turn it on
      utiWAITUNTIL(RCC->CR & RCC_CR_HSIRDY_Msk); //Wait for it to be ready
      break; //End clksHSI16
      
    case clksHSI48: //HSI## are fixed clocks without a source or divider
      if (div > 1)
        return utiQERROR(clkrUnsupported,"Clock is non-divisible.");

      #ifdef RCC_CR_HSI48ON_Msk //Is this even a thing?
        RCC->CR |= RCC_CR_HSI48ON_Msk; //Enable it
        utiWAITUNTIL(RCC->CR & RCC_CR_HSI48RDY_Msk); //Wait for it to be ready
      #else
        return utiQERROR(clkrUnsupported, "HSI48 not supported on this device.");
      #endif
      break; //End clksHSI48

    case clksHSE: //External 
      if (div > 1)
        return utiQERROR(clkrUnsupported, "Clock is non-divisible.");

      RCC->CR |= RCC_CR_HSEON_Msk; //Enable
      utiWAITUNTIL(RCC->CR & RCC_CR_HSERDY_Msk); //Wait for stable
      break; //End cksHSE

    case clksLSI: //Low speed internal
      if (div > 1)
        return utiQERROR(clkrUnsupported, "Clock is non-divisible.");

      RCC->CSR |= RCC_CSR_LSION_Msk; //Enable
      utiWAITUNTIL(RCC->CSR & RCC_CSR_LSIRDY_Msk); //wait for stable
      break; //End clksLSI

    case clksLSE: //Low speed external
      if (div > 1)
        return utiQERROR(clkrUnsupported, "Clock is non-divisible.");
      // LSE lives inside the backup domain, so we need to unlock some 
      // stuff before we can store LSE settings (which, however, survive better than most)
      // Enable access to PWR registers.
      RCC->APBENR1 |= RCC_APBENR1_PWREN_Msk;
      (void)RCC->APBENR1; //Quick readback delay to ensure it took

      // Allow backup domain writes.
      u = PWR->CR1 & PWR_CR1_DBP_Msk; //Store current settings in scratch so we can restore
      PWR->CR1 |= PWR_CR1_DBP_Msk; //Enable write
      utiWAITUNTIL(PWR->CR1 & PWR_CR1_DBP_Msk); //Wait for it to take

      RCC->BDCR |= RCC_BDCR_LSEON_Msk; //Turn on the LSE

      // Restore protection setting if it was on
      if (!u) //Had protection
        PWR->CR1 &= ~PWR_CR1_DBP_Msk;

      utiWAITUNTIL(RCC->BDCR & RCC_BDCR_LSERDY_Msk); //Make sure LSE clock has stabilized
      break; //End clksLSE

    default: //Not sure how to handle whatever this is
      return utiQERROR(clkrUnsupported,"Modifying this clock via this function unsupported.");
  }//End switch(clk)

  SystemCoreClockUpdate(); //The above may have changed something. 
  return clkrSuccess;
}

//Set up PLL system according to a configuration setting 
int clkSetPLL(clkPLLSetting set)
{
  int rv = 0; //For holding error return codes
  uint u = 0; //Generic scratch register or field

  if(set.source == clksNone)
    return clkrSuccess; //No change requested.

  //Translate selected source to correct PLLSRC field
  switch(set.source)
  {
    case clksHSI16:
      u = RCC_PLLCFGR_PLLSRC_HSI;
      break;

    case clksHSE:
      u = RCC_PLLCFGR_PLLSRC_HSE;
      break;

    default:
      return utiQERROR(clkrUnsupported, "Selected source not valid for PLL.");
  }

  //Validate M, N, P, Q, R and enable flags before changing anything.
  if(set.M < clkMINPLLM || set.M > clkMAXPLLM)
    return utiQERROR(clkrInvalidArgument, "PLL M divisor not supported.");

  if(set.N < clkMINPLLN || set.N > clkMAXPLLN)
    return utiQERROR(clkrInvalidArgument, "PLL N multiplier not supported.");

  if(set.P < clkMINPLLP || set.P > clkMAXPLLP)
    return utiQERROR(clkrInvalidArgument, "PLL P divisor not supported.");

  if(set.Q < clkMINPLLQ || set.Q > clkMAXPLLQ)
    return utiQERROR(clkrInvalidArgument, "PLL Q divisor not supported.");

  if(set.R < clkMINPLLR || set.R > clkMAXPLLR)
    return utiQERROR(clkrInvalidArgument, "PLL R divisor not supported.");

  //Only the defined output-enable flags are valid
  if((uint)set.enable & ~(uint)(clkePLLP | clkePLLQ | clkePLLR))
    return utiQERROR(clkrInvalidArgument, "PLL output enable flags not supported.");

  //Add factors to the source selection already stored in scratch
  //Divisors encode as value - 1 (because 0 reserved for no change in enum); multiplier is used directly
  u |= ((uint)set.M - 1u) << RCC_PLLCFGR_PLLM_Pos;
  u |= (uint)set.N << RCC_PLLCFGR_PLLN_Pos;
  u |= ((uint)set.P - 1u) << RCC_PLLCFGR_PLLP_Pos;
  u |= ((uint)set.Q - 1u) << RCC_PLLCFGR_PLLQ_Pos;
  u |= ((uint)set.R - 1u) << RCC_PLLCFGR_PLLR_Pos;

  //At this point, u should contain the PLL configuration I want to write.

  //PLL does not like being set when being used as the system clock.
  //In that case, cut over to a safe mode long enough to set up the PLL
  //NB: This routine cowardly leaves system clock in safe.  If you want to go
  //    back to R after reeconfiguring, you'll need to call it yourself.
  //    (The clksPLLR - 1 is because I used 0 (which would be '1') for 'nothing' in the enum values)
  if((RCC->CFGR & RCC_CFGR_SWS_Msk) == (((uint)clksPLLR - 1u) << RCC_CFGR_SWS_Pos))
  {
    rv = clkSetClock(clkSafeClock, clkSafeDivider);
    if(rv)
      return utiQERROR(utirPropagated + rv, "Failed to configure safe clock.");

    rv = clkSetSysClock(clkSafeClock);
    if(rv)
      return utiQERROR(utirPropagated + rv, "Failed to assign safe clock to system.");
  }

  //Prepare the input clock without changing its divider
  rv = clkSetClock(set.source, 0);
  if(rv)
    return utiQERROR(utirPropagated + rv, "Failed to prepare PLL input clock.");

  //Stop PLL and confirm before changing its settings
  RCC->CR &= ~RCC_CR_PLLON_Msk;
  utiWAITUNTIL(!(RCC->CR & RCC_CR_PLLRDY_Msk));

  //Write configuration currently stored in u.
  RCC->PLLCFGR = u; //Apply source and factors, output remain disabled for now.

  //Start PLL and wait for it to stabilize
  RCC->CR |= RCC_CR_PLLON_Msk;
  utiWAITUNTIL(RCC->CR & RCC_CR_PLLRDY_Msk);

  //Enable requested output clocks
  if(set.enable & clkePLLP)
    RCC->PLLCFGR |= RCC_PLLCFGR_PLLPEN_Msk;

  if(set.enable & clkePLLQ)
    RCC->PLLCFGR |= RCC_PLLCFGR_PLLQEN_Msk;

  if(set.enable & clkePLLR)
    RCC->PLLCFGR |= RCC_PLLCFGR_PLLREN_Msk;

  SystemCoreClockUpdate(); //The above may have made changes
  return clkrSuccess;
}


//Assign MCO source and divider
int clkSetMCO(clkSource src, uint div) 
{

  return clkrSuccess;
}

//Set the voltage range for the the mcu, which is generally governed by
//the needs of the selected clock.
int clkSetVOS(clkVoltageRange rng) //Set voltage range (rng should be 1 or 2).
{
  word temp = 0; // Scratch space to store a register value for manipulation
  byte voc = 0; // Current or desired state of the VOS field.

  //TODO: Right now, I can only hande ranges 1 and 2.  Are there more?
  //NB: VOC1 is the HIGHER voltage
  if (rng != clkvHigh && rng != clkvLow)
    return utiQERROR(clkrInvalidArgument, "Requested VOS not supported.");

  // Enable the PWR register interface.
  RCC->APBENR1 |= RCC_APBENR1_PWREN_Msk;
  (void)RCC->APBENR1; // Readback delay before accessing PWR.

  //Get current VOS setting.
  voc = (PWR->CR1 & PWR_CR1_VOS_Msk) >> PWR_CR1_VOS_Pos;
  if(voc == rng) return clkrSuccess; // Nothing to do.  Already there.

  if(voc == clkvHigh) // Already at high voltage, so trying to drop
  {
    // We have a concern that we not drop voltage below what the current system clock
    // can tolerate.  Currently, the header specifies a constant for that max speed.
    if (SystemCoreClock > clkLIMITLOWVOLT) 
      return utiQERROR(clkrLimitViolation, 
              "System Clock too fast for requested voltage scaling.");
  }

  //At this point, we should be good to go.
  temp = PWR->CR1; //Get the current state
  temp &= ~PWR_CR1_VOS_Msk; //Clear the bits in my copy
  temp |= rng << PWR_CR1_VOS_Pos; //Write requested range (01 or 10) into the field
  PWR->CR1 = temp; // Set/unset all bits in one operation.
  utiWAITUNTIL(!(PWR->SR2 & PWR_SR2_VOSF_Msk));  //Loop until VOSF is a zero
  return clkrSuccess;
}

//Set FLASH latency cycles as well as other memory stuff.
int clkSetFlash(clkFlashSetting set) 
{
  byte latency = 0;
  
  //First handle Flash latency
  //TODO: MAGIC NUMBER! Maybe use a clkMaxWaitStates or some such
  if (set.waitStates > 3)
    return utiQERROR(clkrInvalidArgument, 
              "Requested number of wait states not supported.");

  // Enable the PWR register interface.
  RCC->APBENR1 |= RCC_APBENR1_PWREN_Msk;
  (void)RCC->APBENR1; // Readback delay before accessing PWR.

  //Confirm that current system clock can handle the requested number of wait states
  //(Am I going too fast?).  This also, irritatingly, dependant on the voltage.

  //First, let's find out what our VOS is...
  switch((PWR->CR1 & PWR_CR1_VOS_Msk) >> PWR_CR1_VOS_Pos)
  {
    case clkvHigh: //High Voltage
      //Now check that my speed is ok for the proposed new wait states.
      switch (set.waitStates)
      {
        case 0:
          if(SystemCoreClock > clkLIMITVOS1WS0) 
            return utiQERROR(clkrLimitViolation, 
              "System clock too high for 0 flash wait states at VOS1.");
        break;
        case 1:
          if(SystemCoreClock > clkLIMITVOS1WS1) 
            return utiQERROR(clkrLimitViolation, 
              "System clock too high for 1 flash wait state at VOS1.");
        break;
        case 2:
          if(SystemCoreClock > clkLIMITVOS1WS2) 
            return utiQERROR(clkrLimitViolation, 
              "System clock too high for 2 flash wait states at VOS1.");
        break;
      }
    break;

    case clkvLow: //Low voltage
    //Now check that my speed is ok for the proposed new wait states.
      switch (set.waitStates)
      {
        case 0:
          if(SystemCoreClock > clkLIMITVOS2WS0) 
            return utiQERROR(clkrLimitViolation, 
              "System clock too high for 0 flash wait states at VOS2.");
        break;
        case 1:
          if(SystemCoreClock > clkLIMITVOS2WS1) 
            return utiQERROR(clkrLimitViolation, 
              "System clock too high for 1 flash wait state at VOS2.");
        break;
        case 2:
          if(SystemCoreClock > clkLIMITVOS2WS2) 
            return utiQERROR(clkrLimitViolation, 
              "System clock too high for 2 flash wait states at VOS2.");
        break;
      }
    break;
  }
  
  //If we're here, it should be ok to go ahead and add my setting. (New 1 call v.)
  FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY_Msk) //Clear field
           | ((uint)set.waitStates << FLASH_ACR_LATENCY_Pos); //Insert our value

  // Wait until we can read that same value back...
  utiWAITUNTIL((FLASH->ACR & FLASH_ACR_LATENCY_Msk) == 
                set.waitStates << FLASH_ACR_LATENCY_Pos); //Wait for it to set
  
  //Now, let's look at other settings.
  if(set.cache) //Turn on instruction and (maybe) data cache?
  {
    FLASH->ACR |= FLASH_ACR_ICEN;
    #ifdef FLASH_ACR_DCEN //Device supports Flash data cache
      FLASH->ACR |= FLASH_ACR_DCEN;
    #endif
  }
  else
  {
    FLASH->ACR &= ~FLASH_ACR_ICEN;
    #ifdef FLASH_ACR_DCEN //Device supports Flash data cache
      FLASH->ACR &= ~FLASH_ACR_DCEN;
    #endif
  }

  //CPU Prefetch
  if(set.preFetch)
    FLASH->ACR |= FLASH_ACR_PRFTEN_Msk;
  else
    FLASH->ACR &= ~FLASH_ACR_PRFTEN_Msk;

  return clkrSuccess;
}

