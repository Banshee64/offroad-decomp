/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_8006EC20, D_80102210;
extern s32 D_80102278;
extern volatile u32 D_800903B8[];
extern void (*D_8006EC14)(void);
extern void (*D_8012C350)(void);
extern void func_80047668(s32), func_80048160(void), func_80046C68(void);
extern void func_80030E50(void), func_80016A28(s32), func_8004F600(void);
extern s32 func_8004F6CC(s32);
extern void func_80043C50(void), func_80043E28(void (*)(void), u32);
extern void func_80032630(void), func_80053DA4(s32);

s32 func_80041AC4(void)
{
    s32 selection;
    s32 result = D_8006EC20;
    if (result >= 0) {
        if ((D_800903B8[D_8006EC20] & 4) || (D_800903B8[D_8006EC20] & 0x20)) {
            selection = D_80102278;
            if (selection == 1) {
                D_80102278 = 2;
                func_80047668(0x43B);
            } else if (selection == 2) {
                D_80102278 = 0;
                func_80047668(0x43B);
            } else if (selection == 3) {
                func_80048160();
                func_80046C68();
                func_80030E50();
                func_80016A28(0);
                func_8004F6CC(0);
                func_8004F600();
                func_80016A28(0);
                func_8004F6CC(0);
                func_8004F600();
                func_80043C50();
                func_80043E28(func_80032630, 0xD000);
                D_80102210 = 2;
                D_8006EC20 = 0;
                D_8012C350 = D_8006EC14;
            } else {
                func_80053DA4(1);
                D_8006EC20 = 0;
            }
        }
        if ((D_800903B8[D_8006EC20] & 0x02000000) && D_80102278 == 0) {
            func_80047668(0x42F);
            D_80102278 = 1;
        }
        if ((D_800903B8[D_8006EC20] & 0x04000000) && D_80102278 == 1) {
            func_80047668(0x42F);
            D_80102278 = 0;
        }
        if ((D_800903B8[D_8006EC20] & 0x02000000) && D_80102278 == 2) {
            func_80047668(0x42F);
            D_80102278 = 3;
        }
        if ((D_800903B8[D_8006EC20] & 0x04000000) && D_80102278 == 3) {
            func_80047668(0x42F);
            D_80102278 = 2;
        }
        result = D_8006EC20;
    }
    return result;
}
