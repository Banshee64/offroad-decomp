/* Parked non-matching draft (2026-10-12): asm_diff penalty 750.
 * Remaining: the bit-mask arms (retail reloads 1 in each arm) and where the
 * step float is stored to the stack. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern u32 D_8007F9A8, D_8007F9AC, D_8007F970, D_8007F96C;
extern s32 D_80100200[];
extern u32 D_80101F90[];
extern s32 func_8002837C(float *value);
extern void func_80043FBC(s32, s32);
extern void func_80004278(u32 *);
extern void func_80043FF0(void);

/* Thread: publish context word 6 for the object's id (D_80100200 and the
   D_80101F90 bit set), then turn the object (word 15) by 90 degrees at
   9 degrees per tick, and finally release it and end the thread. */
void func_8004976C(void)
{
    u32 *obj = (u32 *)D_80106000[5];
    u16 id;
    s32 bit;
    s32 start;
    s32 mask;
    float angle;
    float step;

    obj[5] &= ~D_8007F9A8;
    id = ((u16 *)obj)[14];
    obj[16] = D_80100200[id] = D_80106000[6];
    bit = id & 31;
    if (bit > 0) {
        mask = 1 << bit;
    } else {
        mask = 1 >> bit;
    }
    D_80101F90[id >> 5] |= mask;
    start = obj[15];
    D_80106000[6] = 0;
turn:
    step = D_800969AC;
    step *= 9.0f;
    angle = ((float *)D_80106000)[6] += step;
    step = angle * 11930465.0f;
    obj[15] = start - func_8002837C(&step);
    if (!(angle >= 90.0f)) {
        func_80043FBC(0, 1);
        goto turn;
    }
    if (obj[5] & D_8007F970) {
        func_80004278(obj);
    }
    obj[22] = 0;
    obj[5] &= ~D_8007F9AC;
    obj[5] &= ~D_8007F96C;
    func_80043FF0();
}
