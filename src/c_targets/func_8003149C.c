/* kmc-flags: -g */
#include "offroad_types.h"
/* Copy the four fixed slot words, then map each active entrant into the slot
   table (flags 0xB0000000 | slot, 0x40000000 when selected), announce it and
   record its slot; finally set the racer counts for one or two players. */
extern u32 D_8006D9E8[], D_800876B4[], D_800959B0[], D_80096378[], D_800D5310[], D_80096168[];
extern s32 D_8006DA10, D_8008274C, D_800D5920, D_80105D98[], D_800873F0[];
extern s16 D_8006DA14;
extern u32 D_801021FC[];
extern s32 D_8009632C, D_80101B1C, D_800971C8;
extern void func_80048410(u32);

void func_8003149C(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        D_8006D9E8[i] = D_800876B4[i];
        D_800959B0[i] = 0;
    }
    for (i = 0; i < D_8006DA10; i++) {
        D_8006D9E8[D_8008274C + i] = D_800876B4[D_80096378[D_80096168[i]]];
        D_800959B0[D_8008274C + i] = (D_8008274C + i) | 0xB0000000;
        if (D_800D5920) {
            if (D_800873F0[(D_801021FC[D_8006DA14] & 0x3C00) >> 10] < 3) {
                D_80105D98[i] = 0;
            }
        }
        if (D_80105D98[i] == 1) {
            D_800959B0[D_8008274C + i] |= 0x40000000;
        }
        func_80048410(D_800876B4[D_80096378[D_800D5310[i]]] + 0x9C);
        D_800D5310[i] = D_8008274C + i;
    }
    D_8009632C = D_8006DA10;
    if (D_8006DA10 == 2) {
        D_80101B1C = 2;
        D_800971C8 = 2;
    } else {
        D_80101B1C = 8;
        D_800971C8 = 8;
    }
}
