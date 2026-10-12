/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x2F4 - 4];
} Record80103BF0; /* 0x2F4 bytes */

extern s32 D_800D52D8[];
extern s32 D_800D5310[];
extern Record80103BF0 D_80103BF0[];
extern u32 D_8006D068;
extern s32 func_8003142C(void);
extern u32 *func_80043CF0(void (*)(void), u32);
extern void func_8004D0F4(s32);
extern void func_8004CDD0(void);
extern void func_8004D030(void);
extern void func_8004CF20(void);

/* Start the task matching slot state D_800D52D8[slot] (state 4 is handled
   directly), then set D_8006D068 flags unless the record has flag 8. */
void func_8001A3CC(void)
{
    s32 slot = func_8003142C();
    u32 *task;

    switch (D_800D52D8[slot]) {
    case 0:
        task = func_80043CF0(func_8004CDD0, 0xC00);
        task[5] = slot;
        break;
    case 2:
        task = func_80043CF0(func_8004D030, 0xC00);
        task[5] = slot;
        break;
    case 4:
        func_8004D0F4(slot);
        break;
    default:
        task = func_80043CF0(func_8004CF20, 0xC00);
        task[5] = slot;
        break;
    }
    if (!(D_80103BF0[D_800D5310[slot]].flags & 8)) {
        D_8006D068 |= 0x40700000;
    }
}
