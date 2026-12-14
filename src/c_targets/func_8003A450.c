/* kmc-flags: -g */
#include "offroad_draw.h"

extern DrawSprite gHudGlyphSprites[]; /* [3] is the default ("th") suffix */
extern s32 gOrdinalSuffixSprite[];            /* last digit -> suffix index */
extern s32 gTextX;              /* text x */
extern void HudDrawNumber(s32, s32, s32, s32, s32, s32);
extern void HudDrawSprite(DrawSprite *, s32, s32, s32, s32);

/* Draw place as a number, then its ordinal suffix sprite (st/nd/rd, "th"
   for 10-20 and the rest) one position to the right. */
void HudDrawPlace(s32 place, s32 x, s32 y, s32 paletteBase, s32 imageBase, s32 bank)
{
    HudDrawNumber(place, x, y, paletteBase, imageBase, bank);
    x = ++gTextX;
    if (place > 100) {
        place -= (s32)(place * 0.01f + 0.001f) * 100;
    }
    if ((u32)(place - 10) < 11) {
        HudDrawSprite(&gHudGlyphSprites[3], x, y, paletteBase, imageBase);
        return;
    }
    place -= (s32)(place * 0.1f + 0.0100000007f) * 10;
    if (place != 0 && place < 4) {
        HudDrawSprite(&gHudGlyphSprites[gOrdinalSuffixSprite[place]], x, y, paletteBase, imageBase);
        return;
    }
    HudDrawSprite(&gHudGlyphSprites[3], x, y, paletteBase, imageBase);
}
