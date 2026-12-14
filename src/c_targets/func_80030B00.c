/* kmc-flags: -g */
#include "offroad_types.h"
extern void *TextFormatIntSuffix(s32, void *);
extern void TextDraw(s32, s32, void *);

/* Draw value followed by suffix at (x, y). */
void TextDrawIntSuffix(s32 x, s32 y, s32 value, void *suffix)
{
    TextDraw(x, y, TextFormatIntSuffix(value, suffix));
}
