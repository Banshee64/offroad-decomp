/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_8012C2D0;
extern s32 D_80090428;
extern OffroadSchedulerItem *func_8004424C(void *entry);
extern void func_80043FF0(void);
extern void func_80043FBC(s32, s32);
extern void func_80047030(void);
extern void func_80048408(s32, s32);

/* Singleton task loop: record this entry in context word 2, quit if another
   instance exists, then run func_80047030 every frame. */
void func_80047238(void)
{
    D_80106000[2] = (u32)func_80047238;
    if (func_8004424C(func_80047238) != 0) {
        func_80043FF0();
    }
    for (;;) {
        if (D_8012C2D0 >= 60) {
            func_80043FF0();
        }
        func_80043FBC(0, 1);
        func_80047030();
        func_80048408(47, D_80090428);
    }
}
