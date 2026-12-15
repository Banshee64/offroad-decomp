#include "offroad_types.h"
#include "offroad_draw.h"
extern u8 gHexDigits[];

/* Format value as "0X" plus eight hex digits (gHexDigits) into output, 11
 * bytes with the terminator. */
void TextFormatHex(s32 value, char *output)
{
    output += 10;
    *output = 0;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15]; value >>= 4;
    *--output = gHexDigits[value & 15];
    *--output = 'X';
    *--output = '0';
}
