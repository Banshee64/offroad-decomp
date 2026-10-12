#include "offroad_types.h"

/* Fill a byte range with zeroes. */
s32 func_800512E8(u8 *destination, s32 length)
{
    s32 remaining = length;

    if (length != 0) {
        do {
            length--;
            remaining = length;
            *destination++ = 0;
        } while (length != 0);
    }
    return remaining;
}
