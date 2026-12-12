#include "offroad_types.h"

/* __ull_rshift: logical right shift of a 64-bit value. */
unsigned long long __ull_rshift(unsigned long long value, unsigned long long count)
{
    return value >> count;
}
