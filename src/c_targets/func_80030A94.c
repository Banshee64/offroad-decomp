/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_draw.h"
extern char gTextBonusSuffix[];
/* Draw "$<value><bonus suffix>" at (x, y) in palette 0x40. */
void TextDrawBonus(s32 x, s32 y, s32 value)
{
    char *text = TextFormatIntSuffix(value, gTextBonusSuffix);
    text[-1] = '$';
    gTextPalette = 0x40;
    TextDraw(x, y, text - 1);
    gTextPalette = 0;
}
