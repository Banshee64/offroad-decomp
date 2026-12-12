#include "offroad_types.h"

/* __ll_mod: signed modulus adjusted to the dividend's mathematical sign. */
long long __ll_mod(long long value, long long divisor)
{
    long long remainder = value % divisor;

    if ((remainder < 0 && divisor > 0) || (remainder > 0 && divisor < 0))
        remainder += divisor;
    return remainder;
}
