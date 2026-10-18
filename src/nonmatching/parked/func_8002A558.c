/* Parked non-matching draft (2026-10-18): kscore 5 lines. func_80044894
 * takes only the object (its matched source), so the call has one argument;
 * the constant and the D_ globals are plain temporaries. Left: local-alloc
 * gives the last field-copy temporary a3 and the 0x01001000 constant t0
 * (retail the reverse); equal ref counts, the copy lives shorter in sched1
 * order. Same residual in 8002A404 and 8002A558. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_800971BC;
extern s32 D_800903EC;
extern s32 D_80102118;
extern u32 D_8007F96C;
extern s32 *D_80082784;
extern u32 *func_80044510(u8 *);
extern void func_80044894(u32 *);
extern u32 *func_80043E28(void (*callback)(void), u32 mask);
extern void func_8004B50C(void);

/* Like func_8002A404, but copying from an explicit source object. */
u32 *func_8002A558(u8 *model, s32 slot, u32 *source)
{
    u32 *object = func_80044510(model);
    u32 *task;
    s32 first;
    s32 second;
    s32 third;

    if (object != 0) {
        third = D_800971BC;
        object[6] = source[6];
        first = D_800903EC;
        second = D_80102118;
        object[17] = 0;
        object[16] = 0;
        object[15] = 0;
        ((float *)object)[12] = ((float *)source)[12];
        ((float *)object)[13] = ((float *)source)[13];
        ((float *)object)[14] = ((float *)source)[14];
        object[2] = source[2];
        object[8] = source[8];
        object[18] = third;
        object[19] = first;
        object[20] = second;
        object[5] |= 0x01001000;
        func_80044894(object);
        D_80082784[slot]++;
        task = func_80043E28(func_8004B50C, 0x2800);
        if (task != 0) {
            object[22] = (u32)task;
            object[5] |= D_8007F96C;
            task[5] = (u32)object;
            task[6] = 0;
            task[7] = 0;
            task[8] = 0;
        }
    }
    return object;
}
