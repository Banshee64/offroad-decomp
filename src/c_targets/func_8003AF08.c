/* kmc-flags: -g */
#include "offroad_types.h"
extern float D_8006D9A8;    /* text scale */
extern s32 D_8010220C;      /* text x */
extern s32 D_80096410;      /* text y */
extern char D_8008795C[];   /* default ("th") suffix text */
extern char *D_8006E6F0[];  /* suffix text by last digit */
extern void func_80030544(s32, s32, u32);
extern void func_8002FDD0(s32, s32, char *);

/* Draw an unsigned number, then its ordinal suffix at half scale. */
void func_8003AF08(s32 x, s32 y, u32 n)
{
    float saved;

    func_80030544(x, y, n);
    saved = D_8006D9A8;
    D_8006D9A8 = saved * 0.5f;
    if (n > 100) {
        n -= (s32)((float)n * 0.01f + 0.001f) * 100;
    }
    if (n - 10 >= 11) {
        n -= (s32)((float)n * 0.1f + 0.0100000007f) * 10;
        if (n != 0 && n < 4) {
            func_8002FDD0(D_8010220C, D_80096410, D_8006E6F0[n]);
            D_8006D9A8 = saved;
            return;
        }
    }
    func_8002FDD0(D_8010220C, D_80096410, D_8008795C);
    D_8006D9A8 = saved;
}
