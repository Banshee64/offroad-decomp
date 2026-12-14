/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_draw.h"
extern FontDesc gFontTable[];
extern s32 gTextFontCount;
extern u32 gFontSlotPalettes[], gFontSlotTexels[];
extern s32 gFontSlotIds[];
extern u32 TextFontPaletteAddr(u32), AssetImageAddr(u32, u32);

/* TextFontAdd loads font gFontTable[index] into the next font slot: palette and
   image addresses from its descriptor, and the font id. TextFontAddLoaded does the
   same with a palette address the caller already has. */
void TextFontAdd(s32 index)
{
    u32 handle = TextFontPaletteAddr(gFontTable[index].sheet->paletteAddr);
    gFontSlotPalettes[gTextFontCount] = handle;
    handle = AssetImageAddr(gFontTable[index].sheet->imageAddr,
                         gFontTable[index].sheet->imageMeta);
    gFontSlotTexels[gTextFontCount] = handle;
    gFontSlotIds[gTextFontCount++] = index;
}

void TextFontAddLoaded(s32 index, u32 handle)
{
    gFontSlotPalettes[gTextFontCount] = handle;
    handle = AssetImageAddr(gFontTable[index].sheet->imageAddr,
                         gFontTable[index].sheet->imageMeta);
    gFontSlotTexels[gTextFontCount] = handle;
    gFontSlotIds[gTextFontCount++] = index;
}
