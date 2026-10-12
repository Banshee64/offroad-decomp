/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern s32 func_800469E0(u32 *);
extern void func_8004DC50(s32, s32, s32, s32, s32, s32, s32, s32, s32);

/* Resolve the object's handle; unless absent (-1), request with level
 * (s32)(scale * 6) + 5. The level is computed before the handle check. */
void func_80046BCC(u32 *object, float scale)
{
    s32 handle = func_800469E0(object);
    s32 level = (s32)(scale * 6.0f) + 5;
    if (handle != -1) {
        func_8004DC50(handle, 70, (s16)level, 4, 1, 1, 1, 4, 4);
    }
}
