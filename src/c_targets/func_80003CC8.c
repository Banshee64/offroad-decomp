/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_8006D068;
extern s32 func_8003142C(void);
extern float func_8001A250(u32 *);
extern u32 *func_80043CF0(void (*)(void), u32);
extern void func_8004CF78(void);

void func_80003CC8(u32 *object)
{
    s32 value = func_8003142C();
    float angle;

    object[0] |= 0x10;
    angle = func_8001A250(object);
    ((float *)object)[68] = angle;
    if (angle < 0.0f) {
        ((float *)object)[41] = -0.36f;
        ((float *)object)[68] = angle + 360.0f;
    } else {
        ((float *)object)[41] = 0.36f;
        ((float *)object)[68] = 360.0f - angle;
    }
    if (object[0] & 0x800) {
        ((float *)object)[31] *= -0.25f;
        ((float *)object)[33] *= -0.25f;
    }
    if (object[0] & 2) {
        u32 *task = func_80043CF0(func_8004CF78, 0xC00);

        task[5] = value;
        D_8006D068 &= 0xBF8FFFFF;
    }
}
