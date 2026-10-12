/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern float *D_8007F8A8;
extern s32 D_8012C490;
extern void func_800433A4(void *, float *);
extern void func_800296DC(void *, void *, s32, float, float, float);

void func_80029890(void)
{
    u32 *context = D_80106000;
    u32 *object = (u32 *)context[5];
    float scale = (float)D_8012C490;
    float unset; /* passed uninitialised, as in the retail code */
    float v;

    func_800433A4((u8 *)object + 0x3C, D_8007F8A8);
    v = scale * D_8007F8A8[2];
    context[8] = (s32)v;
    v = scale * D_8007F8A8[6];
    context[9] = (s32)v;
    v = v * D_8007F8A8[10];
    context[9] = (s32)v;
    func_800296DC(object, context, 600, v, unset, scale);
}
