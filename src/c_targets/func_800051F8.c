/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 value;
    s32 unk4;
    s32 unk8;
    float unkC;
    float unk10;
    float unk14[6];
} Record80102288; /* 44 bytes */

extern s32 D_801001F4;
extern u32 D_800963B8;
extern s32 D_80096288;
extern s32 D_801067C4[];
extern Record80102288 D_8006C264;
extern Record80102288 D_8006C20C;
extern Record80102288 D_80094A08[];
extern Record80102288 D_80102288[];
extern s32 D_80082750;
extern s32 D_8008274C;
extern u32 D_8012C204;
extern void func_80004FB8(Record80102288 *);
extern void func_80006228(Record80102288 *, s32);
extern void func_80006078(Record80102288 *, s32);
extern void func_80004644(Record80102288 *);
extern void func_80005D58(void);

/* Camera setup by race progress: in the first half (D_800963B8 below
   half of D_80096288) ease towards the D_8006C264 preset (tracking via
   func_80006228 in the first quarter, else func_80006078); afterwards
   use the D_8006C20C preset, rotated by a fixed angle depending on the
   track's D_8012C204 bit, and copy it to the D_80094A08 target. */
void func_800051F8(void)
{
    if (D_800963B8 < D_80096288 / 2) {
        D_801067C4[D_801001F4] = 1;
        func_80004FB8(&D_8006C264);
        if (D_800963B8 < D_80096288 / 4) {
            func_80006228(&D_80094A08[D_801001F4], 1);
        } else {
            func_80006078(&D_80094A08[D_801001F4], 1);
        }
    } else {
        D_80102288[D_801001F4] = D_8006C20C;
        if (D_80082750 == 0) {
            if (D_8008274C & 1) {
                if (D_8012C204 & (1 << (D_8008274C - 1))) {
                    D_80102288[D_801001F4].unk4 += 0xEFA4FA49;
                }
            } else if (D_8012C204 & (1 << (D_8008274C + 1))) {
                D_80102288[D_801001F4].unk4 += 0x105B05B7;
            }
        }
        D_80094A08[D_801001F4] = D_80102288[D_801001F4];
    }
    func_80004644(&D_80102288[D_801001F4]);
    func_80005D58();
}
