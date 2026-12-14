/* kmc-flags: -g */
#include "offroad_types.h"
extern char gTextNumBuf[16];
extern s32 StrLen(void *);
extern void StrCopy(char *, void *);
extern void TextDraw(s32, s32, char *);

/* Draw "<value> <suffix>" at (x, y); the suffix text comes from
   StrCopy and its length from StrLen. */
void TextDrawIntSpaceSuffix(s32 x, s32 y, s32 value, void *suffix)
{
    char *cursor = &gTextNumBuf[14] - StrLen(suffix);

    StrCopy(cursor, suffix);
    *--cursor = ' ';
    if (value <= 0) {
        *--cursor = '0';
    } else {
        do {
            s32 quotient = (s32)(value * 0.1f + 0.01f);
            s32 digit = value - quotient * 10;

            value = quotient;
            *--cursor = digit + '0';
        } while (value != 0);
    }
    TextDraw(x, y, cursor);
}
