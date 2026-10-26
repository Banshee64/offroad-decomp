/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 D_80090428;
extern s32 D_8012C2D0;
extern s32 D_8015E5B8;
extern void func_80046ED0(s32 value);

/* Advance the bounded runtime parameter by 8 (clamped to 255), clear its
   pending flag, and store it back through func_80046ED0. */
void func_80047104(void) {
    s32 value = D_80090428 + 8;

    D_8012C2D0 = 0;
    if (value >= 0x100) value = 0xFF;
    D_8015E5B8 = value;
    func_80046ED0(value);
}
