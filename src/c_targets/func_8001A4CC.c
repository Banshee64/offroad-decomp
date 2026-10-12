/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_8006D068;
extern s32 func_8003142C(void);
extern float func_8001A250(u32 *);
extern u32 *func_80043CF0(void (*)(void), u32);
extern void func_8004D0B4(void);

void func_8001A4CC(u32 *object, s32 lap)
{
    s32 value = func_8003142C();
    float angle;

    object[0] |= 0x10;
    angle = func_8001A250(object);
    ((float *)object)[68] = angle;
    if ((((float *)object)[41] < 0.0f) != (angle < 0.0f)) {
        float magnitude = angle;

        if (angle < 0.0f) {
            magnitude = -angle;
        }
        ((float *)object)[68] = magnitude;
    } else {
        if (!(angle < 0.0f)) {
            angle = -angle;
        }
        ((float *)object)[68] = angle;
    }
    ((float *)object)[68] -= (float)(lap - 1) * 360.0f;
    if (object[0] & 2) {
        u32 *task = func_80043CF0(func_8004D0B4, 0xC00);

        task[5] = value;
        D_8006D068 &= 0xBF8FFFFF;
    }
}
