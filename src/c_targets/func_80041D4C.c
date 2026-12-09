/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_dma_matching.h"
extern s32 gPausePlayer;
extern s32 gViewIndex, gPauseSelection, gTextPalette;
extern u32 gTextFlags;
extern char D_80087970[], D_80087978[], D_80087984[];
extern char D_8008798C[], D_80087994[], D_80087998[];
extern void TextSetFont(s32), TextDraw(s32, s32, const char *);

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
        TextDraw(256, 170, D_80087970);
        gTextPalette = 32;
        TextDraw(256, 200, D_80087978);
        gTextPalette = 0;
        TextDraw(256, 230, D_80087984);
        break;
    case 1:
        TextDraw(256, 170, D_80087970);
        gTextPalette = 0;
        TextDraw(256, 200, D_80087978);
        gTextPalette = 32;
        TextDraw(256, 230, D_80087984);
        break;
    case 2:
        TextDraw(256, 170, D_8008798C);
        gTextPalette = 32;
        TextDraw(256, 200, D_80087994);
        gTextPalette = 0;
        TextDraw(256, 230, D_80087998);
        break;
    case 3:
        TextDraw(256, 170, D_8008798C);
        gTextPalette = 0;
        TextDraw(256, 200, D_80087994);
        gTextPalette = 32;
        TextDraw(256, 230, D_80087998);
        break;
    }
done:
}
