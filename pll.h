#ifndef PLLH
#define PLLH

#include <util.h>

//Actually, I think I can just write to the global sysclock variable.
extern uint64_t pllgSpeed; //Global to inspect speed set by pll library from other libs

typedef enum
{
  plleSuccess = 0,
}pllRetVal;

#endif