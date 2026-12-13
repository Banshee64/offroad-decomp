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
    char *p = &gTextNumBuf[14] - StrLen(suffix);

    StrCopy(p, suffix);
    *--p = ' ';
    if (value <= 0) {
        *--p = '0';
    } else {
        do {
            s32 quotient = (s32)(value * 0.1f + 0.01f);
            s32 digit = value - quotient * 10;

            value = quotient;
            *--p = digit + '0';
        } while (value != 0);
    }
    TextDraw(x, y, p);
}
