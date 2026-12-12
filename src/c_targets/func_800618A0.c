#include "offroad_types.h"

/* __ll_lshift: logical left shift of a 64-bit value. */
unsigned long long __ll_lshift(unsigned long long value, unsigned long long count)
{
    return value << count;
}
