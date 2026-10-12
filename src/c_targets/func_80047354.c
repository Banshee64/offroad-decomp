/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80090428, D_8015E5B8;
extern void func_80046ED0(s32);
extern void func_80043FBC(s32, s32);
extern void func_80043FF0(void);

/* Endless loop over D_80090428 + 1; below D_8015E5B8 it calls
 * func_80043FBC(0, 1), otherwise it passes D_8015E5B8 back and calls func_80043FF0. */
void func_80047354(void)
{
    for (;;) {
        func_80046ED0(D_80090428 + 1);
        if (D_80090428 < D_8015E5B8) {
            func_80043FBC(0, 1);
        } else {
            func_80046ED0(D_8015E5B8);
            func_80043FF0();
        }
    }
}
