/* kmc-flags: -g */
#include "offroad_types.h"
extern float gTextScale;    /* text scale */
extern s32 gTextX;      /* text x */
extern s32 gTextY;      /* text y */
extern char gTextOrdinalTh[];   /* default ("th") suffix text */
extern char *gOrdinalSuffixes[];  /* suffix text by last digit */
extern void TextDrawInt(s32, s32, u32);
extern void TextDraw(s32, s32, char *);

/* Draw an unsigned number, then its ordinal suffix at half scale. */
void TextDrawOrdinal(s32 x, s32 y, u32 n)
{
    float saved;

    TextDrawInt(x, y, n);
    saved = gTextScale;
    gTextScale = saved * 0.5f;
    if (n > 100) {
        n -= (s32)((float)n * 0.01f + 0.001f) * 100;
    }
    if (n - 10 >= 11) {
        n -= (s32)((float)n * 0.1f + 0.0100000007f) * 10;
        if (n != 0 && n < 4) {
            TextDraw(gTextX, gTextY, gOrdinalSuffixes[n]);
            gTextScale = saved;
            return;
        }
    }
    TextDraw(gTextX, gTextY, gTextOrdinalTh);
    gTextScale = saved;
}
