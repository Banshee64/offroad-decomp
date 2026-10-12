/* kmc-flags: -g */
#include "offroad_types.h"
extern char D_80106797; /* last byte of a small text buffer */
extern void func_8002FDD0(s32, s32, char *);

/* Draw "$<value>" at (x, y); non-positive values print as "$0". */
void func_80030864(s32 x, s32 y, s32 value)
{
    char *p = &D_80106797;

    *p = 0;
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
    *--p = '$';
    func_8002FDD0(x, y, p);
}
