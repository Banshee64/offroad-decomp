/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern u32 D_8007F95C, D_8007F96C;
extern s16 *D_80081830;
extern float *D_8007F8A8; /* 3x4 matrix */
extern s32 D_800969AC;
extern void func_8004C658(u32 *);
extern s32 func_8003E2C8(s32, s32);
extern s32 func_800475D4(s32, u8, float);
extern void func_800433A4(u32 *, float *);
extern void func_80043EBC(u32 callback, s32 delay);

/* Scheduler task moving its object (context word 5) 273.8 units per tick
   along the third column of the matrix func_800433A4 builds from the
   object's words 15.. (into D_8007F8A8), starting sound 138 unless
   D_80081830's second halfword is already 138. When the distance so far
   (context float 6) reaches 38400 and the object is not flagged in
   D_8007F95C, it clears the D_8007F96C flag, detaches and frees the object
   and stops the task. */
void func_8002BEE8(void)
{
    float step;

    if (((float *)D_80106000)[6] >= 38400.0f && !(((u32 *)D_80106000[5])[5] & D_8007F95C)) {
        ((u32 *)D_80106000[5])[5] &= ~D_8007F96C;
        ((u32 *)D_80106000[5])[22] = 0;
        func_8004C658((u32 *)D_80106000[5]);
        func_80043EBC(D_80106000[1], -1);
        return;
    }
    if ((s32)((u32 *)D_80106000[5])[2] >= 0) {
        ((u32 *)D_80106000[5])[2] = func_8003E2C8(((u32 *)D_80106000[5])[2], D_80106000[8]);
    }
    if (D_80106000[7] == 0 && D_80081830[1] != 138) {
        D_80106000[7] = func_800475D4(138, 192, 1.0f);
    }
    step = (float)D_800969AC * 273.777771f;
    ((float *)D_80106000)[6] += step;
    func_800433A4((u32 *)D_80106000[5] + 15, D_8007F8A8);
    ((float *)D_80106000[5])[12] += D_8007F8A8[2] * step;
    ((float *)D_80106000[5])[13] += D_8007F8A8[6] * step;
    ((float *)D_80106000[5])[14] += D_8007F8A8[10] * step;
    func_80043EBC(D_80106000[1], 1);
}
