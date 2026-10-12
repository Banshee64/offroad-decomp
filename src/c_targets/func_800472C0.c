/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80090428;
extern s32 D_8015E5B8;
extern void func_80047328(void);
extern void func_80043FBC(s32, s32);
extern void func_80048160(void);
extern void func_80043FF0(void);

/* Endless task loop: run func_80047328, then wait (func_80043FBC) while
   D_80090428 is set; otherwise latch D_8015E5B8 into it. */
void func_800472C0(void)
{
    for (;;) {
        func_80047328();
        if (D_80090428 != 0) {
            func_80043FBC(0, 1);
        } else {
            D_80090428 = D_8015E5B8;
            func_80048160();
            func_80043FF0();
        }
    }
}
