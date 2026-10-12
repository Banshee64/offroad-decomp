/* kmc-flags: -g */
#include "offroad_types.h"
extern char D_80106796;
extern s32 func_80030D98(void *);
extern void func_80030CDC(char *, void *);
extern void func_8002FDD0(s32, s32, char *);

/* Draw "<value> <suffix>" at (x, y); the suffix text comes from
   func_80030CDC and its length from func_80030D98. */
void func_80030B4C(s32 x, s32 y, s32 value, void *suffix)
{
    char *p = &D_80106796 - func_80030D98(suffix);

    func_80030CDC(p, suffix);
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
    func_8002FDD0(x, y, p);
}
