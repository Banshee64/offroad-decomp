/* kmc-flags: -g */
#include "offroad_types.h"
extern char gTextNumBuf[16];
extern void TextDraw(s32, s32, char *);

/* Draw "$<value>" at (x, y); non-positive values print as "$0". */
void TextDrawMoney(s32 x, s32 y, s32 value)
{
    char *cursor = &gTextNumBuf[15];

    *cursor = 0;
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
    *--cursor = '$';
    TextDraw(x, y, cursor);
}
