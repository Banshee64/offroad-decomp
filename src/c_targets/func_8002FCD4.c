#include "offroad_types.h"
extern u8 gHexDigits[];

void TextFormatHex(s32 value, u8 *output)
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
