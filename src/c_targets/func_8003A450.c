/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 data[24];
} Suffix801ACC40;

extern Suffix801ACC40 D_801ACC40[]; /* [3] is the default ("th") suffix */
extern s32 D_8006E870[];            /* last digit -> suffix index */
extern s32 D_8010220C;              /* text x */
extern void func_8003A5E4(s32, s32, s32, s32, s32, s32);
extern void func_8003AB20(Suffix801ACC40 *, s32, s32, s32, s32);

/* Draw the number, then its ordinal suffix one position to the right. */
void func_8003A450(s32 n, s32 x, s32 b, s32 c, s32 d, s32 e)
{
    func_8003A5E4(n, x, b, c, d, e);
    x = ++D_8010220C;
    if (n > 100) {
        n -= (s32)(n * 0.01f + 0.001f) * 100;
    }
    if ((u32)(n - 10) < 11) {
        func_8003AB20(&D_801ACC40[3], x, b, c, d);
        return;
    }
    n -= (s32)(n * 0.1f + 0.0100000007f) * 10;
    if (n != 0 && n < 4) {
        func_8003AB20(&D_801ACC40[D_8006E870[n]], x, b, c, d);
        return;
    }
    func_8003AB20(&D_801ACC40[3], x, b, c, d);
}
