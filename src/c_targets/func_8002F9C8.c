/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 gFontTable[][6];
extern s32 gTextFontCount;
extern u32 gFontSlotPalettes[], gFontSlotTexels[];
extern s32 gFontSlotIds[];
extern u32 TextFontPaletteAddr(u32), AssetImageAddr(u32, u32);

/* TextFontAdd loads font gFontTable[index] into the next font slot: palette and
   image addresses from its descriptor, and the font id. TextFontAddLoaded does the
   same with a palette address the caller already has. */
void TextFontAdd(s32 index)
{
    u32 handle = TextFontPaletteAddr(((u32 *)(unsigned long)gFontTable[index][0])[1]);
    gFontSlotPalettes[gTextFontCount] = handle;
    handle = AssetImageAddr(((u32 *)(unsigned long)gFontTable[index][0])[3],
                         ((u32 *)(unsigned long)gFontTable[index][0])[2]);
    gFontSlotTexels[gTextFontCount] = handle;
    gFontSlotIds[gTextFontCount++] = index;
}

void TextFontAddLoaded(s32 index, u32 handle)
{
    gFontSlotPalettes[gTextFontCount] = handle;
    handle = AssetImageAddr(((u32 *)(unsigned long)gFontTable[index][0])[3],
                         ((u32 *)(unsigned long)gFontTable[index][0])[2]);
    gFontSlotTexels[gTextFontCount] = handle;
    gFontSlotIds[gTextFontCount++] = index;
}
