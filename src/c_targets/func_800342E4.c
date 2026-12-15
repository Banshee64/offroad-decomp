/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"
extern char gTextBuf[];

/* Draw text at (x, y) with extra flags set; when cut is non-zero, draw a copy
   with the last `cut` characters removed. */
void TextDrawTruncated(char *text, s32 cut, s32 x, s32 y, u32 flags)
{
    char *shown;

    if (cut != 0) {
        shown = gTextBuf;
        do {
            *shown = *text;
            shown++;
        } while (*text++ != 0);
        shown -= cut + 1;
        *shown = 0;
        shown = gTextBuf;
    } else {
        shown = text;
    }
    gTextFlags |= flags;
    TextDraw(x, y, shown);
    gTextFlags &= ~flags;
}
