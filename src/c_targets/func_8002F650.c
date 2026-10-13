/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern u32 D_8007F96C;
extern float *D_8007F8A8; /* 3x4 matrix */
extern s32 D_800969AC;
extern s32 *D_80082784;
extern s32 D_8006D464;
extern s32 D_80096984;
extern s16 *D_80081830;
extern void func_8004C658(u32 *);
extern void func_800433A4(u32 *, float *);
extern float func_8003DE0C(float, float, u32 *, s32, u32 *, u32 *);
extern s32 func_8003E38C(s32, s32, s32, s32);
extern s32 func_80006C10(u32);
extern s32 func_800475D4(s32, u8, float);
extern void func_80043EBC(u32 callback, s32 delay);

#define CTX D_80106000
#define CTXF ((float *)D_80106000)
#define OBJ ((u32 *)D_80106000[5])
#define OBJF ((float *)D_80106000[5])

/* Scheduler task driving its object (context word 5) over the ground at
   context float 11 per tick along its heading: keeps its cell counts and
   ground slot current, eases its height towards 96 above the ground (at
   most 32 per tick), starts sound 129 when func_80006C10 reports it within
   9600, and frees it after 32000 units. */
void func_8002F650(void)
{
    float step;
    float t;
    float h;

    t = CTXF[6];
    if (t >= 32000.0f) {
        OBJ[5] &= ~D_8007F96C;
        OBJ[22] = 0;
        func_8004C658(OBJ);
        func_80043EBC(CTX[1], -1);
        return;
    }
    step = CTXF[11] * (float)D_800969AC;
    CTXF[6] = t + step;
    func_800433A4(OBJ + 15, D_8007F8A8);
    OBJF[12] += D_8007F8A8[2] * step;
    OBJF[14] += D_8007F8A8[10] * step;
    D_80082784[CTX[8]]--;
    step = func_8003DE0C(OBJF[12], OBJF[14], &CTX[8], D_8006D464, &CTX[9], &CTX[10]);
    if (step != 1.17549421e-38f) {
        OBJ[2] = func_8003E38C(CTX[9], D_80096984, CTX[8], OBJ[2]);
        OBJ[8] = ((u32 *)CTX[9])[2];
        h = OBJF[13];
        step = h - step - 96.0f;
        if (step < -32.0f) {
            OBJF[13] = h + 32.0f;
        } else if (step > 32.0f) {
            OBJF[13] = h - 32.0f;
        } else {
            OBJF[13] = h - step;
        }
    }
    OBJ[6] &= 0xFF00FFFF;
    OBJ[6] |= CTX[8] << 16;
    D_80082784[CTX[8]]++;
    if (CTX[7] == 0 && func_80006C10(OBJ[8]) < 9600 && D_80081830[CTX[7] * 8 + 1] != 129) {
        CTX[7] = func_800475D4(129, 255, 1.0f);
    }
    func_80043EBC(CTX[1], 1);
}
