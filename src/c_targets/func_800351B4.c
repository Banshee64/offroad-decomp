/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x2F4 - 4];
} Record80103BF0; /* 0x2F4 bytes */

extern u32 *D_80106000; /* current scheduler context */
extern s32 D_8015E5B4;
extern s32 D_80102210;
extern s32 D_8015E5D0;
extern s32 D_80105D84;
extern s32 D_800903F4;
extern Record80103BF0 D_80103BF0[];
extern s32 D_800D5310[];
extern s32 D_8006DA10;
extern u32 D_800963B8;   /* countdown */
extern u32 D_8006D9DC;
extern s32 D_80094970;
extern s32 D_800D541C;
extern s32 func_800476BC(s32);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_80035358(void);

void func_800351B4(void)
{
    u32 hidden;
    u32 count;

    D_8015E5B4 = 0;
    if (D_80102210 != 4) {
        hidden = D_80103BF0[D_800D5310[0]].flags & 8;
        if (D_8006DA10 == 2) {
            hidden |= D_80103BF0[D_800D5310[1]].flags & 8;
        }
        count = D_800963B8;
        if (count < D_80106000[5] && ((count < 11) & (hidden == 0))) {
            if (count == 10) {
                D_8006D9DC |= 1;
            } else if (count < 4 && D_8006DA10 == 1) {
                func_800476BC(960);
            }
            if (D_800963B8 == 0 && D_8006DA10 == 1) {
                D_80094970 = 1;
                if (D_80105D84 == 0) {
                    D_800D541C = 1;
                }
            }
        }
        D_80106000[5] = D_800963B8;
        func_80043EBC(D_80106000[1], 1);
    } else {
        D_8015E5D0 = 1;
        if (D_80105D84 == 0) {
            D_800903F4 = 1;
        }
        func_80043EBC((u32)func_80035358, 1);
    }
}
