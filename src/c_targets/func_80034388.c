/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"
#include "offroad_race.h"
extern float gTextScale;   /* text scale */
extern u8 *gPromptMsgRecord;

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
