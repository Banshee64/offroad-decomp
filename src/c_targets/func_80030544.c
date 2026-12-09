/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gTextFlags; /* text flags */
extern char gTextBuf[];
extern void TextFormatHex(s32, char *);
extern void TextDraw(s32, s32, char *);
extern void TextPrependDigits(char **cursor, u32 value);

/* Draw `value` as decimal text at (x, y). Text flag 0x10 hands the value
   to TextFormatHex instead; flag 0x20 prints negative values unsigned.
   Values above 0xFFFFFF are split into the low seven digits and the
   rest (scaled by 1e-7 in float). */
void TextDrawInt(s32 x, s32 y, s32 value)
{
    u32 n;
    s32 negative = 0;
    char *cursor;

    if (gTextFlags & 0x10) {
        TextFormatHex(value, gTextBuf);
        TextDraw(x, y, gTextBuf);
        return;
    }
    if (value < 0 && !(gTextFlags & 0x20)) {
        negative = 1;
        value = -value;
    }
    n = value;
    cursor = &gTextBuf[39];
    *cursor = 0;
    if (n == 0) {
        *--cursor = '0';
    } else {
        if (n > 0xFFFFFF) {
            TextPrependDigits(&cursor, n % 10000000);
            n = (float)n * 1e-07f;
        }
        TextPrependDigits(&cursor, n);
        if (negative) {
            *--cursor = '-';
        }
    }
    TextDraw(x, y, cursor);
}
