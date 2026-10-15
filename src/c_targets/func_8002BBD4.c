/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern s32 *D_8006D484;
extern s32 func_800475D4(s32, u8, float);
extern void func_8002BC60(void);

/* Start the path follower on the D_8006D484 path (count, then nodes):
 * reset the timers, store the object's surface byte, play sound 0x9C and
 * continue with func_8002BC60 after two ticks. */
void func_8002BBD4(void)
{
    u32 *context = D_80106000;
    s32 *list = D_8006D484;
    s32 count;
    u32 *object;

    context[6] = 0;
    context[9] = 0;
    count = list[0];
    context[7] = (u32)&list[1];
    context[8] = count;
    context[10] = ((u8 *)context[5])[0x19];
    context[12] = -1;
    context[11] = 0;
    object = (u32 *)context[5];
    object[5] &= ~0x11;
    func_800475D4(0x9C, 0xFF, 1.0f);
    func_80043EBC((u32)func_8002BC60, 2);
}
