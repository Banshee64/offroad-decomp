/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"

/* Draw value followed by suffix at (x, y). */
void TextDrawIntSuffix(s32 x, s32 y, s32 value, const char *suffix)
{
    TextDraw(x, y, TextFormatIntSuffix(value, suffix));
}
