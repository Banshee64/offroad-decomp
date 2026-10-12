/* kmc-flags: -g */
#include "offroad_types.h"
extern float D_8006D9A8;   /* text scale */
extern u32 D_80100130;     /* text flags */
extern s32 D_800963B4;
extern s32 D_8010220C;     /* text x */
extern s32 D_80105EE0;
extern s32 D_80096410;     /* text y */
extern s32 D_8009615C;
extern s32 D_800D4264;
extern s32 D_80096A90;     /* line height */
extern u8 *D_80090480;
extern void func_8002FDD0(s32, s32, char *);

/* Draw up to three lines (string pointers at +0x3C, +0x38, +0x34 of the
   record in D_80090480) at 0.8125 scale, one line height apart. */
void func_80034388(void)
{
    char *text;

    D_8006D9A8 = 0.8125f;
    D_80100130 |= 4;
    D_8010220C = D_800963B4;
    D_80096410 = D_80105EE0;
    if (D_8009615C < D_800D4264) {
        D_80096410 = D_80105EE0 - D_80096A90;
    }
    text = *(char **)(D_80090480 + 0x3C);
    if (*text != 0) {
        func_8002FDD0(D_8010220C, D_80096410, text);
        D_80096410 -= D_80096A90;
        D_8010220C = D_800963B4;
    }
    text = *(char **)(D_80090480 + 0x38);
    if (*text != 0) {
        func_8002FDD0(D_8010220C, D_80096410, text);
        D_80096410 -= D_80096A90;
        D_8010220C = D_800963B4;
    }
    text = *(char **)(D_80090480 + 0x34);
    if (*text != 0) {
        func_8002FDD0(D_8010220C, D_80096410, text);
    }
    D_80100130 &= ~4;
    D_8006D9A8 = 1.0f;
}
