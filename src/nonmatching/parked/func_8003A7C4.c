/* Parked non-matching draft (2026-10-12): asm_diff penalty 2599.
 * Logic matches; retail hoists both D_8006E600 field bases (s1, s1+4) and
 * keeps 8 saved registers in the glyph loop. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 unk0;
    s32 unk4;
    s32 width;
    u8 unkC[24 - 0xC];
} Glyph; /* 24 bytes */

typedef struct {
    s32 a;
    s32 b;
} DigitParams;

extern u32 D_80100130; /* text flags */
extern s32 D_8010220C; /* text cursor x */
extern char D_80106770[];
extern signed char D_8006E854[];
extern Glyph D_801ACC40[];
extern DigitParams D_8006E600[];
extern void func_8003A9D8(s32, s32, s32, s32, Glyph *, s32, s32);

/* Draw `value` (negative values as 0) in decimal with the digit glyphs of
   `font` at (x, y), centred on x when text flag 4 is set. */
void func_8003A7C4(s32 value, s32 x, s32 y, s32 arg3, s32 arg4, s32 font)
{
    char *p = &D_80106770[39];
    s32 width = 0;
    s32 q;
    s32 d;
    char c;

    if (value < 0) {
        value = 0;
    }
    *p = 0;
    if (value == 0) {
        *--p = '0';
        width = D_801ACC40[D_8006E854[font]].width;
    } else {
        do {
            q = (s32)((float)value * 0.1f + 0.01f);
            d = value - q * 10;
            *--p = d + '0';
            width += D_801ACC40[D_8006E854[d + font]].width;
            value = q;
        } while (value != 0);
    }
    D_8010220C = x;
    if (D_80100130 & 4) {
        D_8010220C = x - (width >> 1);
    }
    while (*p != 0) {
        c = *p;
        func_8003A9D8(D_8010220C, y, D_8006E600[c - '0'].a, D_8006E600[c - '0'].b,
                      &D_801ACC40[D_8006E854[c - '0' + font]], arg3, arg4);
        p++;
    }
}
