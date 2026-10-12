/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_8008183C;
extern s32 D_80081844;
extern s32 D_800971DC;
extern s32 D_800D5924;
extern s32 D_80096A40;
extern void func_80046EE0(s32, s32);
extern void func_80048068(u32);

/* Convert two 0..10 settings to 0..255 / 0..250 levels. */
void func_800474D0(void)
{
    s32 level250;
    s32 level255;

    level250 = (s32)((float)D_8008183C * 250.0f / 10.0f);
    D_800971DC = (s32)((float)D_80081844 * 255.0f / 10.0f);
    level255 = (s32)((float)D_8008183C * 255.0f / 10.0f);
    D_800D5924 = level250;
    D_80096A40 = level255;
    if (level255 != 0) {
        func_80046EE0(0, level250);
    } else {
        func_80048068(0);
    }
}
