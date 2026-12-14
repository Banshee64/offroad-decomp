/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_dma_matching.h"
extern s32 gPausePlayer;
extern s32 gViewIndex, gPauseSelection, gTextPalette;
extern u32 gTextFlags;
extern char gTextPaused[], gTextContinue[], gTextQuit[];
extern char gTextQuitQuery[], gTextNo[], gTextYes[];
extern void TextSetFont(s32), TextDraw(s32, s32, const char *);

/* Draw the pause menu ("paused" continue/quit, or the quit query no/yes)
 * with the selection highlighted in palette 32; in two-player mode (mode
 * set) only on the other player's view. */
void PauseMenuDraw(s32 mode)
{
    s32 pause = gPausePlayer;
    if ((pause == 0) | (pause < 0)) goto done;
    TextSetFont(0);
    {
        u32 flags = gTextFlags;
        gTextPalette = 0;
        gTextFlags = flags | 4;
    }
    if (mode) {
        if (gViewIndex == gPausePlayer - 1) goto done;
    }
    switch (gPauseSelection) {
    case 0:
        TextDraw(256, 170, gTextPaused);
        gTextPalette = 32;
        TextDraw(256, 200, gTextContinue);
        gTextPalette = 0;
        TextDraw(256, 230, gTextQuit);
        break;
    case 1:
        TextDraw(256, 170, gTextPaused);
        gTextPalette = 0;
        TextDraw(256, 200, gTextContinue);
        gTextPalette = 32;
        TextDraw(256, 230, gTextQuit);
        break;
    case 2:
        TextDraw(256, 170, gTextQuitQuery);
        gTextPalette = 32;
        TextDraw(256, 200, gTextNo);
        gTextPalette = 0;
        TextDraw(256, 230, gTextYes);
        break;
    case 3:
        TextDraw(256, 170, gTextQuitQuery);
        gTextPalette = 0;
        TextDraw(256, 200, gTextNo);
        gTextPalette = 32;
        TextDraw(256, 230, gTextYes);
        break;
    }
done:
}
