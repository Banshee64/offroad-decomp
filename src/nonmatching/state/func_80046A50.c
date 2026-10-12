/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 func_800469E0(u32 *);
extern void func_8004DC50(s32, s32, s32, s32, s32, s32, s32, s32, s32);

/* Resolve the object's handle; unless absent (-1), request with value and value / 3. */
void func_80046A50(u32 *object, s32 value)
{
    s32 handle = func_800469E0(object);
    if (handle != -1) {
        func_8004DC50(handle, (s16)value, (s16)(value / 3), 2, 1, 1, 1, 1, 1);
    }
}
