/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 data[24];
} Suffix801ACC40;

extern Suffix801ACC40 gHudGlyphSprites[]; /* [3] is the default ("th") suffix */
extern s32 gOrdinalSuffixSprite[];            /* last digit -> suffix index */
extern s32 gTextX;              /* text x */
extern void HudDrawNumber(s32, s32, s32, s32, s32, s32);
extern void HudDrawSprite(Suffix801ACC40 *, s32, s32, s32, s32);

/* Draw the number, then its ordinal suffix one position to the right. */
void HudDrawPlace(s32 n, s32 x, s32 b, s32 c, s32 d, s32 e)
{
    HudDrawNumber(n, x, b, c, d, e);
    x = ++gTextX;
    if (n > 100) {
        n -= (s32)(n * 0.01f + 0.001f) * 100;
    }
    if ((u32)(n - 10) < 11) {
        HudDrawSprite(&gHudGlyphSprites[3], x, b, c, d);
        return;
    }
    n -= (s32)(n * 0.1f + 0.0100000007f) * 10;
    if (n != 0 && n < 4) {
        HudDrawSprite(&gHudGlyphSprites[gOrdinalSuffixSprite[n]], x, b, c, d);
        return;
    }
    HudDrawSprite(&gHudGlyphSprites[3], x, b, c, d);
}
