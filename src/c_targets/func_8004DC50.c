/* kmc-flags: -g */
#include "offroad_types.h"
/* Priority-gated per-port rumble task creation; all stored timing fields wrap to 16 bits. */
extern u32 D_800839CC[], D_80102210;
extern s16 D_80102250[], D_80103AF8[], D_80096368[], D_80090484[];
extern s16 D_801001B8[], D_80094B4C[], D_801021BC[], D_801067A0[];
extern void func_800440E8(u32, u32), func_8004DDC4(void);
extern u32 *func_80043CF0(u32, u32);
void func_8004DC50(u32 slot, s16 priority, s16 duration, s16 on_time, u16 off_time, u16 on_delta, u16 off_delta, u16 on_repeat, u16 off_repeat)
{
    u32 tag;
    u32 *task;
    if (D_800839CC[slot] && priority >= D_80102250[slot] && D_80102210 != 1) {
        tag = ((slot + 1) << 16) | 0x5A000000;
        func_800440E8(tag, tag);
        task = func_80043CF0((u32)(unsigned long)func_8004DDC4, tag);
        if (task) {
            task[5] = slot;
            D_80102250[slot] = priority;
            D_80103AF8[slot] = duration;
            D_80096368[slot] = on_time;
            D_80090484[slot] = off_time;
            D_801001B8[slot] = on_delta;
            D_80094B4C[slot] = off_delta;
            D_801021BC[slot] = on_repeat;
            D_801067A0[slot] = off_repeat;
        }
    }
}
