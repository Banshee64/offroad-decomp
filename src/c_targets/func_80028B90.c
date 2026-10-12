/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern float *D_8007F8A8; /* 3x4 matrix */
extern void func_80043FBC(s32, s32);
extern s32 func_800323F4(s32);
extern void func_8002AADC(u32 *);
extern s32 func_80006C10(u32);
extern s32 func_800476BC(s32);
extern void func_800433A4(u32 *, float *);

/* Thread for a flying object (context word 5): waits until func_800323F4
   accepts its word 8 minus 28800, then each frame advances 109.51 units
   per tick along its matrix's third column (distance in context word 6),
   spinning word 17 once past 11520 and starting sound 87 (handle in
   context word 7) once func_80006C10 reports 20800 or less. Hands the
   object to func_8002AADC after 51200. */
void func_80028B90(void)
{
    u32 *ctx = D_80106000;
    u32 *obj = (u32 *)ctx[5];
    float step;
    float d;
    s32 k;
    s32 n;

    ctx[6] = 0;
    obj[15] = 0x01C71C72;
    obj[5] &= ~0x11;
wait:
    func_80043FBC(0, 1);
    if (!func_800323F4((s32)((float)(s32)obj[8] - 28800.0f))) {
        goto wait;
    }
    ctx[7] = 0;
fly:
    func_80043FBC(0, 1);
    if ((float)(s32)ctx[6] >= 51200.0f) {
        func_8002AADC(obj);
        return;
    }
    step = (float)D_800969AC * 109.51f;
    d = (float)(s32)ctx[6] + step;
    ctx[6] = (s32)d;
    n = obj[17];
    if (!(d < 11520.0f)) {
        for (k = 0; k < D_800969AC; k++) {
            n += 0x02222223;
        }
        obj[17] = n;
    }
    n = func_80006C10(obj[8]);
    if (ctx[7] == 0 && !((float)n > 20800.0f)) {
        ctx[7] = func_800476BC(87);
    }
    func_800433A4(obj + 15, D_8007F8A8);
    ((float *)obj)[12] += D_8007F8A8[2] * step;
    ((float *)obj)[13] += D_8007F8A8[6] * step;
    ((float *)obj)[14] += D_8007F8A8[10] * step;
    goto fly;
}
