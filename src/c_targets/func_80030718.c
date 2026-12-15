/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"

/* Prepend the decimal digits of value at *cursor (writing backwards). */
void TextPrependDigits(char **cursor, u32 value)
{
    if (value != 0) {
        do {
            u32 quotient = (u32)((float)value * 0.1f + 0.01f);
            u32 digit = value - quotient * 10;

            value = quotient;
            *--*cursor = digit + '0';
        } while (value != 0);
    }
}
