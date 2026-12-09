/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gTextMode;
extern s32 gTextFontCount, gTextFont, gTextQuadCount, gTextFlags;
extern s32 gTextPalette, gTextX, gTextY;
extern float gTextScale;

void TextInit(void)
{
    float one = 1.0f;
    gTextMode = 0x10800;
    gTextFontCount = 0;
    gTextFont = 0;
    gTextQuadCount = 0;
    gTextFlags = 1;
    gTextPalette = 0;
    gTextX = 0;
    gTextY = 0;
    gTextScale = one;
}
