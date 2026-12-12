#include "offroad_types.h"

/* __ll_rshift: arithmetic right shift of a signed 64-bit value. */
long long __ll_rshift(long long value, long long count)
{
    return value >> count;
}
