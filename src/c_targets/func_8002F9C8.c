/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 gFontTable[][6];
extern s32 gTextFontCount;
extern u32 gFontSlotTexels[], gFontSlotPalettes[];
extern s32 gFontSlotIds[];
extern u32 func_80040E44(u32), func_80040E4C(u32, u32);

void TextFontAdd(s32 index)
{
    u32 handle = func_80040E44(((u32 *)(unsigned long)gFontTable[index][0])[1]);
    gFontSlotTexels[gTextFontCount] = handle;
    handle = func_80040E4C(((u32 *)(unsigned long)gFontTable[index][0])[3],
                         ((u32 *)(unsigned long)gFontTable[index][0])[2]);
    gFontSlotPalettes[gTextFontCount] = handle;
    gFontSlotIds[gTextFontCount++] = index;
}

void TextFontAddLoaded(s32 index, u32 handle)
{
    gFontSlotTexels[gTextFontCount] = handle;
    handle = func_80040E4C(((u32 *)(unsigned long)gFontTable[index][0])[3],
                         ((u32 *)(unsigned long)gFontTable[index][0])[2]);
    gFontSlotPalettes[gTextFontCount] = handle;
    gFontSlotIds[gTextFontCount++] = index;
}
