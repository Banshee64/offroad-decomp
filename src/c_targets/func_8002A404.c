/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern u8 D_801EC270[];
extern s32 D_80097088;
extern s32 D_80103B78;
extern s32 D_8006E658;
extern u32 D_8007F96C;
extern s32 *D_80082784;
extern u32 *func_80044510(u8 *);
extern void func_80044894(u32 *);
extern u32 *func_80043E28(void (*callback)(void), u32 mask);
extern void func_8004B50C(void);

/* Allocate an object, copy position and fields from the current context's
   object, count it in D_80082784[slot] and attach a func_8004B50C task. */
u32 *func_8002A404(u8 *model, s32 slot)
{
    u32 *object = func_80044510(model);
    u32 *source = (u32 *)D_80106000[5];
    u32 *task;

    if (object != 0) {
        if (model == D_801EC270) {
            object[23] = 0x60000290;
        }
        ((float *)object)[12] = ((float *)source)[12];
        ((float *)object)[13] = ((float *)source)[13];
        ((float *)object)[14] = ((float *)source)[14];
        object[2] = source[2];
        object[4] = source[4];
        object[8] = source[8];
        object[6] = source[6];
        object[17] = 0;
        object[16] = 0;
        object[15] = 0;
        object[18] = D_8006E658;
        object[19] = D_80097088;
        object[20] = D_80103B78;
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
