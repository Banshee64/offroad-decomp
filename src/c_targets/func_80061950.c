#include "offroad_names.h"
/* libultra __ull_divremi: unsigned 64-bit quotient and remainder by a
   16-bit divisor, through the KMC libgcc helpers __udivdi3 (0x80069C40)
   and __umoddi3 (0x80069C60). */

void __ull_divremi(unsigned long long *quotient, unsigned long long *remainder,
                   unsigned long long dividend, unsigned short divisor)
{
    *quotient = dividend / divisor;
    *remainder = dividend % divisor;
}
