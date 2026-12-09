/* kmc-flags: -g */
#include "offroad_types.h"
extern float gTextScale;   /* text scale */
extern u32 gTextFlags;     /* text flags */
extern s32 D_800963B4;
extern s32 gTextX;     /* text x */
extern s32 D_80105EE0;
extern s32 gTextY;     /* text y */
extern s32 D_8009615C;
extern s32 D_800D4264;
extern s32 gTextLineHeight;     /* line height */
extern u8 *D_80090480;
extern void TextDraw(s32, s32, char *);

/* Draw up to three lines (string pointers at +0x3C, +0x38, +0x34 of the
   record in D_80090480) at 0.8125 scale, one line height apart. */
void HudDrawMessageLines(void)
{
    char *text;

    gTextScale = 0.8125f;
    gTextFlags |= 4;
    gTextX = D_800963B4;
    gTextY = D_80105EE0;
    if (D_8009615C < D_800D4264) {
        gTextY = D_80105EE0 - gTextLineHeight;
    }
    text = *(char **)(D_80090480 + 0x3C);
    if (*text != 0) {
        TextDraw(gTextX, gTextY, text);
        gTextY -= gTextLineHeight;
        gTextX = D_800963B4;
    }
    text = *(char **)(D_80090480 + 0x38);
    if (*text != 0) {
        TextDraw(gTextX, gTextY, text);
        gTextY -= gTextLineHeight;
        gTextX = D_800963B4;
    }
    text = *(char **)(D_80090480 + 0x34);
    if (*text != 0) {
        TextDraw(gTextX, gTextY, text);
    }
    gTextFlags &= ~4;
    gTextScale = 1.0f;
}
