/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 gFontTable[][6];
extern s32 gTextFontCount;
extern u32 D_80096A2C[], D_800920B8[];
extern s32 D_80096340[];
extern u32 func_80040E44(u32), func_80040E4C(u32, u32);

void TextFontAdd(s32 index)
{
    u32 handle = func_80040E44(((u32 *)(unsigned long)gFontTable[index][0])[1]);
    D_80096A2C[gTextFontCount] = handle;
    handle = func_80040E4C(((u32 *)(unsigned long)gFontTable[index][0])[3],
                         ((u32 *)(unsigned long)gFontTable[index][0])[2]);
    D_800920B8[gTextFontCount] = handle;
    D_80096340[gTextFontCount++] = index;
}

void TextFontAddLoaded(s32 index, u32 handle)
{
    D_80096A2C[gTextFontCount] = handle;
    handle = func_80040E4C(((u32 *)(unsigned long)gFontTable[index][0])[3],
                         ((u32 *)(unsigned long)gFontTable[index][0])[2]);
    D_800920B8[gTextFontCount] = handle;
    D_80096340[gTextFontCount++] = index;
}
