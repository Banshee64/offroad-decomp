/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80090428;
extern void func_80046ED0(s32);

/* If D_80090428 is nonzero, pass its predecessor to func_80046ED0. */
void func_80047328(void)
{
    if (D_80090428 != 0) {
        func_80046ED0(D_80090428 - 1);
    }
}
