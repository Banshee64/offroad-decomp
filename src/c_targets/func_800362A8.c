/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x2F4 - 4];
} Record80103BF0; /* 0x2F4 bytes */

extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern s32 D_8008173C;
extern s32 D_8006DA10;
extern s32 D_800D5310[];
extern s32 D_800D52D8[];
extern Record80103BF0 D_80103BF0[];
extern u32 D_800962F8; /* clock: minutes */
extern u32 D_800962FC; /* seconds */
extern u32 D_80096300; /* hundredths */
extern u32 D_80092944;
extern u32 D_80092948;
extern u32 D_8009294C;
extern u32 D_8006D068;
extern s32 D_8015E600;
extern s32 D_800969A0;
extern s32 D_80102210;
extern void func_80007894(void);
extern void func_80047E28(u8, u8, s32, s32);
extern void func_800480C0(s32);
extern s32 func_80047458(s32);
extern void func_80043EBC(u32 callback, s32 delay);

/* Count context word 5 down (mirrored in D_8008173C); when done, stop the
   sounds, snapshot the clock for the single-player case and switch to
   state 4. */
void func_800362A8(void)
{
    if ((s32)D_80106000[5] > 0) {
        s32 remaining = D_80106000[5] - D_800969AC;

        D_80106000[5] = remaining;
        D_8008173C = remaining;
        func_80043EBC(D_80106000[1], 1);
        return;
    }
    func_80007894();
    if (D_8006DA10 == 1) {
        if (!(D_80103BF0[D_800D5310[0]].flags & 8)) {
            func_80047E28(0, 0, 0, 0);
            func_800480C0(2);
            D_80092944 = D_800962F8;
            D_80092948 = D_800962FC;
            D_8009294C = D_80096300;
            D_8006D068 &= 0xBF8DFFFF;
            D_8015E600 = D_800D52D8[0];
            func_80047458(6);
        }
    } else {
        func_80047E28(0, 0, 0, 0);
        func_80047E28(0, 0, 0, 1);
        func_800480C0(2);
    }
    D_800969A0 = 0;
    D_80102210 = 4;
    func_80043EBC(D_80106000[1], -1);
}
