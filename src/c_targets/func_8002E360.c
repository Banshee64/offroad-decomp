/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern void func_80043EBC(u32 callback, s32 delay);
extern u8 *D_80103AFC;
extern float func_8004239C(s32, float *);
extern void func_8002E44C(void);

/* Same as func_8002E274 with different speed/limit constants. */
void func_8002E360(void)
{
    u32 *context = D_80106000;
    float *fcontext = (float *)context;
    s32 *entry;
    s32 base;
    s32 count;

    context[6] = ((u8 *)context[5])[0x19];
    base = ((signed char *)context[5])[0x18];
    context[7] = base;
    entry = *(s32 **)(D_80103AFC + context[6] * 16 + 12);
    count = entry[16] - base - 1;
    context[8] = (u32)(entry + 17);
    context[7] = count;
    context[11] = ((u32 *)context[5])[2];
    fcontext[18] = 27.377777f;
    fcontext[17] = fcontext[18] * func_8004239C(((u32 *)context[5])[16], &fcontext[19]);
    fcontext[19] = fcontext[19] * fcontext[18];
    D_80106000[15] = 0x7D00;
    ((float *)D_80106000)[16] = 8960.0f;
    func_80043EBC((u32)func_8002E44C, 0);
}
