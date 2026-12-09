/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gTextFlags; /* text flags */
extern void TextDrawInt(s32, s32, s32);

/* Draw `value` as a number at (x, y): below 10 as one digit with text
   flags 5, otherwise the tens (flags 3, one unit left) and then the ones
   (flags 1). Restores the text flags. The column and row live in locals
   (`col`, `row`, each used twice); the parameters die at those copies, so
   combine folds the entry moves into them and they schedule like ordinary
   statements, which is why retail moves a1/a2 into s1/s2 just before the
   compare rather than at entry. */
void TextDrawTwoDigits(float value, s32 x, s32 y)
{
    float scaled;
    u32 saved;
    s32 tens;
    s32 ones;
    s32 n;
    s32 px;
    s32 col = x;
    s32 row = y;

    px = col;
    scaled = value * 0.1f;
    saved = gTextFlags;
    scaled += 0.01f;
    if (value < 10.0f) {
        gTextFlags = 5;
        n = value;
    } else {
        ones = scaled;
        tens = ones;
        n = value;
        ones = n - tens * 10;
        gTextFlags = 3;
        px--;
        TextDrawInt(px, row, tens);
        px = col;
        gTextFlags = 1;
        n = ones;
    }
    TextDrawInt(px, row, n);
    gTextFlags = saved;
}
