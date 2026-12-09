/* kmc-flags: -g */
#include "offroad_types.h"
extern float gTextScale;   /* text scale */
extern u32 gTextFlags;     /* text flags */
extern s32 gCreditsTextX;
extern s32 gTextX;     /* text x */
extern s32 gCreditsCountY;
extern s32 gTextY;     /* text y */
extern s32 gCreditsAvail;
extern s32 gCreditsNeeded;
extern s32 gTextLineHeight;     /* line height */
extern u8 *gPromptMsgRecord;
extern void TextDraw(s32, s32, char *);

/* Draw up to three lines (string pointers at +0x3C, +0x38, +0x34 of the
   record in gPromptMsgRecord) at 0.8125 scale, one line height apart. */
void HudDrawMessageLines(void)
{
    char *text;

    gTextScale = 0.8125f;
    gTextFlags |= 4;
    gTextX = gCreditsTextX;
    gTextY = gCreditsCountY;
    if (gCreditsAvail < gCreditsNeeded) {
        gTextY = gCreditsCountY - gTextLineHeight;
    }
    text = *(char **)(gPromptMsgRecord + 0x3C);
    if (*text != 0) {
        TextDraw(gTextX, gTextY, text);
        gTextY -= gTextLineHeight;
        gTextX = gCreditsTextX;
    }
    text = *(char **)(gPromptMsgRecord + 0x38);
    if (*text != 0) {
        TextDraw(gTextX, gTextY, text);
        gTextY -= gTextLineHeight;
        gTextX = gCreditsTextX;
    }
    text = *(char **)(gPromptMsgRecord + 0x34);
    if (*text != 0) {
        TextDraw(gTextX, gTextY, text);
    }
    gTextFlags &= ~4;
    gTextScale = 1.0f;
}
