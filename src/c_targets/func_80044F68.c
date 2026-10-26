/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_8007F848, *D_8007F84C;
extern s32 D_8007F88C, D_8007F890;
extern u32 D_8007F95C;

void func_80044F68(s32 axis)
{
    u32 *previous = D_8007F848;
    u32 *destination = D_8007F84C;
    s32 high = D_8007F88C;
    u32 *record;
    u32 value;
    s32 radius;
    float *radius_data;
    u32 temporary;
    u32 *key;
    u32 next;
again:
    value = previous[0];
    if (!value) goto done;
visit:
    record = (u32 *)(unsigned long)value;
    radius_data = (float *)(unsigned long)record[21];
    key = (u32 *)((unsigned long)((u32)axis << 2) + (unsigned long)record);
    radius = (s32)*radius_data;
    value = key[10];
    if ((s32)value >= 0) {
        value -= (u32)radius;
        temporary = high < (s32)value;
        if (temporary) goto remove;
        previous = record;
        goto again;
    }
    value += (u32)radius;
    if (D_8007F890 < (s32)value) {
        previous = record;
        goto again;
    }
remove:
    temporary = D_8007F95C;
    value = record[5];
    next = destination[0];
    value &= ~temporary;
    record[5] = value;
    value = record[0];
    previous[3] = value;
    previous[0] = value;
    record[0] = next;
    destination[0] = (u32)(unsigned long)record;
    if (value) goto visit;
done:
}
