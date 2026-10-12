/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern u8 *D_80103AFC;
extern void func_8002B9E8(void);

void func_8002B944(void)
{
    u8 *entry;
    s32 value;
    s32 count;

    D_80106000[6] = ((u8 *)D_80106000[5])[0x19];
    D_80106000[7] = ((signed char *)D_80106000[5])[0x18];
    ((u32 *)D_80106000[5])[23] = 0x600000A0;
    entry = *(u8 **)(D_80103AFC + D_80106000[6] * 16 + 12);
    count = ((s32 *)entry)[16] - D_80106000[7] - 1;
    D_80106000[8] = (u32)(entry + 0x44);
    D_80106000[7] = count;
    value = ((u32 *)D_80106000[5])[2];
    if (value < 0) {
        /* A KSEG0 pointer (negative as s32) instead of an index. */
        value = ((s16 *)value)[12];
    }
    D_80106000[11] = value;
    func_80043EBC((u32)func_8002B9E8, 0);
}
