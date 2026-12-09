/* kmc-flags: -g */
#include "offroad_types.h"
extern void *TextFormatIntSuffix(s32, void *);
extern void TextDraw(s32, s32, void *);

void TextDrawIntSuffix(s32 x, s32 y, s32 a, void *b)
{
    TextDraw(x, y, TextFormatIntSuffix(a, b));
}
