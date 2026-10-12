/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800903F4;
extern s32 D_80102210;
extern s32 D_80096178;
extern s32 D_80097128;
extern s32 D_8012C350;
extern s32 D_8006EC14;
extern void func_80048160(void);
extern void func_80046C68(void);
extern void func_800440E8(s32, s32);
extern void func_80032630(void);
extern void func_80043E28(void (*callback)(void), u32 mask);
extern void func_80043EBC(u32 callback, s32 delay);

void func_800331E4(void)
{
    if (D_800903F4 == 0) {
        func_80043EBC(D_80106000[1], 1);
        return;
    }
    if (D_80102210 != 2) {
        if (D_80096178 >= 3) {
            D_80096178 = 0;
        }
        D_80102210 = 7;
    }
    func_80048160();
    func_80046C68();
    func_800440E8(0x800, 0x800);
    func_800440E8(0xA00, 0xA00);
    if (++D_80097128 >= 4) {
        D_80097128 = 0;
    }
    D_8012C350 = D_8006EC14;
    func_80043E28(func_80032630, 0xC000);
    func_80043EBC(D_80106000[1], -1);
}
