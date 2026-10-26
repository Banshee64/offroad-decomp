/* kmc-flags: -g */
#include "offroad_types.h"
extern void func_80048410(u32), func_80046A50(u32 *, u32);
extern float func_8001A0E0(u32 *, float);
extern u32 D_80094968;

/* Start or extend a timed model state (180 or 360 frames). */
void func_80019FBC(u32 *object)
{
    u32 timer;
    if (object[0] & 2) func_80048410(111);
    object[0] = (object[0] | 0x1000) & ~0x10000000;
    object[178]--;
    timer = object[175];
    if (!timer) {
        float a, b, c;
        if (object[0] & 0x1000000) object[175] = 360;
        else object[175] = 180;
        a = ((float *)object)[182] + 0.67f;
        b = ((float *)object)[180] + 0.3f;
        c = ((float *)object)[183] - 0.15f;
        ((float *)object)[182] = a;
        ((float *)object)[180] = b;
        ((float *)object)[183] = c;
        ((float *)object)[181] = func_8001A0E0(object, 39.11111068725586f);
    } else {
        object[175] = timer + ((object[0] & 0x1000000) ? 360 : 180);
    }
    func_80046A50(object, object[175]);
    D_80094968 = 15;
}
