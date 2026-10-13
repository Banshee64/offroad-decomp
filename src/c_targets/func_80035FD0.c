/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0xF0 - 0x4];
    float unkF0;
    u8 unkF4[0x2F4 - 0xF4];
} Record80103BF0; /* 0x2F4 bytes */

extern s32 *D_80106000; /* current scheduler context */
extern s32 D_800963B8;
extern s32 D_80106010;
extern s32 D_80101B1C;
extern Record80103BF0 D_80103BF0[];
extern s32 D_8009632C;
extern s32 D_800969AC;
extern s32 D_8006DA10;
extern s32 D_800962F8, D_800962FC, D_80096300;
extern s32 D_80092944, D_80092948, D_8009294C;
extern s32 D_8015E600[];
extern s32 D_800D52D8[];
extern s32 D_80103AB4;
extern s32 D_8012C594;
extern s32 D_80105D84;
extern u32 D_8006D068;
extern s32 D_80102210;
extern s32 D_800969A0;
extern void func_80047E28(u8, u8, s32, s32);
extern void func_800480C0(s32);
extern void func_80048410(s32);
extern void func_80047458(s32);
extern void func_80043EBC(u32 callback, s32 delay);

/* Race-end countdown task (context word 5). While counting: aborts
   (clearing flag 0x200 on every record) if D_800963B8 or D_80106010 is
   set, sets flag 0x200 on all records at 180, and ends early once all
   D_8009632C finishers have float 0xF0 below 1. When it runs out: silences
   the engines, records the final time, copies D_800D52D8 to D_8015E600,
   plays the result jingles and switches D_80102210 to state 4. */
void func_80035FD0(void)
{
    s32 i;
    s32 n;

    if (D_80106000[5] > 0) {
        if (D_800963B8 != 0 || D_80106010 != 0) {
            for (i = 0; i < D_80101B1C; i++) {
                D_80103BF0[i].flags &= ~0x200;
            }
            func_80043EBC(D_80106000[1], -1);
            return;
        }
        if (D_80106000[5] == 180) {
            for (i = 0; i < D_80101B1C; i++) {
                D_80103BF0[i].flags |= 0x200;
            }
        }
        n = 0;
        for (i = 0; i < D_80101B1C; i++) {
            if ((D_80103BF0[i].flags & 1) && D_80103BF0[i].unkF0 < 1.0f) {
                n++;
            }
        }
        if (n == D_8009632C) {
            D_80106000[5] = 0;
        }
        D_80106000[5] -= D_800969AC;
        func_80043EBC(D_80106000[1], 1);
        return;
    }
    for (i = 0; i < D_8006DA10; i++) {
        func_80047E28(0, 0, 0, i);
    }
    func_800480C0(2);
    D_80092944 = D_800962F8;
    D_80092948 = D_800962FC;
    D_8009294C = D_80096300;
    for (i = 0; i < D_8006DA10; i++) {
        D_8015E600[i] = D_800D52D8[i];
    }
    D_80103AB4 = 1;
    func_80048410(120);
    func_80048410(D_8012C594 * 4 + 183);
    if (D_80105D84 != 0) {
        func_80048410(133);
    } else {
        func_80048410(129);
    }
    D_8006D068 &= 0xBF8DFFFF;
    func_80047458(6);
    D_80102210 = 4;
    D_800969A0 = 1;
    func_80043EBC(D_80106000[1], -1);
}
