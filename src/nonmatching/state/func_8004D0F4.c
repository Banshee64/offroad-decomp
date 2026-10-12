#include "offroad_types.h"
extern u32 *D_80105F18[];
extern u32 D_8010227C[], D_800D52D8[], D_801067C4[], D_8007F974;
extern u8 D_80094960;
void func_8004D0F4(u32 slot)
{
    u32 *object = D_80105F18[slot];
    D_8010227C[slot] = 4;
    D_800D52D8[slot] = 4;
    D_801067C4[slot] = 1;
    D_80094960 &= 0xf1;
    object[5] &= ~D_8007F974;
}
