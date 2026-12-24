/* libultra: __ull_rshift, __ull_rem, __ull_div, __ll_lshift, __ll_rem, __ll_div, __ll_mul, __ull_divremi, __ll_mod, __ll_rshift. One retail object (ll.o in the SDK archive). */
/* module: 0x80061830 0x80061AD0 */
#include "offroad_types.h"
#include "offroad_names.h"

/* __ull_rshift: logical right shift of a 64-bit value. */
unsigned long long __ull_rshift(unsigned long long value, unsigned long long count)
{
    return value >> count;
}

extern void __umoddi3(void);
/* __ull_rem: unsigned 64-bit remainder (tail call into __umoddi3). */
void __ull_rem(void) { __umoddi3(); }

extern void __udivdi3(void);
/* __ull_div: unsigned 64-bit divide (tail call into __udivdi3). */
void __ull_div(void) { __udivdi3(); }

/* __ll_lshift: logical left shift of a 64-bit value. */
unsigned long long __ll_lshift(unsigned long long value, unsigned long long count)
{
    return value << count;
}

/* __ll_rem: 64-bit remainder (tail call into __umoddi3). */
void __ll_rem(void) { __umoddi3(); }

extern void __divdi3(void);
/* __ll_div: signed 64-bit divide (tail call into __divdi3). */
void __ll_div(void) { __divdi3(); }

/* __ll_mul: 64-bit product; KMC expands it inline (multu of the low words
 * plus the two cross products into the high word). Compiled under its own
 * name, not the func_80061910 alias: the assembler's choice of the leading
 * hazard nop changes with the symbol's name (its length), and retail has
 * the nop that the real name gives. */
#undef __ll_mul
long long __ll_mul(long long lhs, long long rhs)
{
    return lhs * rhs;
}

/* libultra __ull_divremi: unsigned 64-bit quotient and remainder by a
   16-bit divisor, through the KMC libgcc helpers __udivdi3 (0x80069C40)
   and __umoddi3 (0x80069C60). */

void __ull_divremi(unsigned long long *quotient, unsigned long long *remainder,
                   unsigned long long dividend, unsigned short divisor)
{
    *quotient = dividend / divisor;
    *remainder = dividend % divisor;
}

/* __ll_mod: signed modulus adjusted to the dividend's mathematical sign. */
long long __ll_mod(long long value, long long divisor)
{
    long long remainder = value % divisor;

    if ((remainder < 0 && divisor > 0) || (remainder > 0 && divisor < 0))
        remainder += divisor;
    return remainder;
}

/* __ll_rshift: arithmetic right shift of a signed 64-bit value. */
long long __ll_rshift(long long value, long long count)
{
    return value >> count;
}
