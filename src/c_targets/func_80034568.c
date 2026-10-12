/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_80082750;
extern s32 D_800963C0;
extern s32 D_800D5410;
extern s32 D_800873F0[];
extern s32 D_800969AC;
extern s32 D_8008274C;
extern u32 D_8012C204;
extern u8 D_80094960;
extern void func_80043EBC(u32 callback, s32 delay);

/* Every 20 ticks rotate the one-hot selection in context word 5 (bits 8..1)
   to the next bit allowed by D_8012C204; set D_80094960 bits 0xC0 when the
   selection equals 1 << D_8008274C. */
void func_80034568(void)
{
    s32 remaining;
    u32 start;

    if (D_80082750 != 0 || (D_800963C0 < 3 && D_800873F0[D_800D5410] >= 3)) {
        D_80094960 &= 0x3F;
        func_80043EBC(D_80106000[1], -1);
        return;
    }
    remaining = D_80106000[6] - D_800969AC;
    D_80106000[6] = remaining;
    if (remaining <= 0) {
        D_80106000[6] = 20;
        if (D_80106000[5] == 1 << D_8008274C) {
            D_80094960 &= 0x3F;
        }
        start = D_80106000[5];
        do {
            D_80106000[5] = ((s32)D_80106000[5] >> 1) & 0xF;
            if (D_80106000[5] == 0) {
                D_80106000[5] = 8;
            }
            if (D_80106000[5] == start) {
                D_80094960 &= 0x3F;
                func_80043EBC(D_80106000[1], -1);
                return;
            }
        } while (!(D_80106000[5] & D_8012C204));
        if (D_80106000[5] == 1 << D_8008274C) {
            D_80094960 |= 0xC0;
        }
    }
    func_80043EBC(D_80106000[1], 1);
}
