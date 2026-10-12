/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_80100130; /* text flags */
extern char D_80106770[];
extern void func_8002FCD4(s32, char *);
extern void func_8002FDD0(s32, s32, char *);
extern void func_80030718(char **cursor, u32 value);

/* Draw `value` as decimal text at (x, y). Text flag 0x10 hands the value
   to func_8002FCD4 instead; flag 0x20 prints negative values unsigned.
   Values above 0xFFFFFF are split into the low seven digits and the
   rest (scaled by 1e-7 in float). */
void func_80030544(s32 x, s32 y, s32 value)
{
    u32 n;
    s32 negative = 0;
    char *cursor;

    if (D_80100130 & 0x10) {
        func_8002FCD4(value, D_80106770);
        func_8002FDD0(x, y, D_80106770);
        return;
    }
    if (value < 0 && !(D_80100130 & 0x20)) {
        negative = 1;
        value = -value;
    }
    n = value;
    cursor = &D_80106770[39];
    *cursor = 0;
    if (n == 0) {
        *--cursor = '0';
    } else {
        if (n > 0xFFFFFF) {
            func_80030718(&cursor, n % 10000000);
            n = (float)n * 1e-07f;
        }
        func_80030718(&cursor, n);
        if (negative) {
            *--cursor = '-';
        }
    }
    func_8002FDD0(x, y, cursor);
}
