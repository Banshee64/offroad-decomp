/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern u32 D_8007F96C;
extern float *D_8007F8A8; /* 3x4 matrix */
extern s32 D_800969AC;
extern s32 *D_80082784;
extern s32 D_8006D464;
extern s32 D_80096984;
extern s32 D_80101B1C;
extern u8 *D_80105FA4[];
extern void func_8004C658(u32 *);
extern void func_800433A4(u32 *, float *);
extern float func_8003DA6C(float, float, u32 *, s32, u32 *, u32 *);
extern s32 func_8003E38C(s32, s32, s32, s32);
extern s32 func_80006C10(u32);
extern void func_8002B824(void);
extern u32 *func_80043E28(void (*)(void), u32);
extern void func_80043EBC(u32 callback, s32 delay);

#define CTX D_80106000
#define CTXF ((float *)D_80106000)
#define OBJ ((u32 *)D_80106000[5])
#define OBJF ((float *)D_80106000[5])

/* Scheduler task for a climbing, banking object (context word 5): moves
   it along its matrix's third column at context float 11 per tick over
   the ground, pitches it up (word 15) and turns/banks it (words 16, 17)
   by fixed steps per tick, and starts task func_8002B824 once
   func_80006C10 reports it within 19200. Frees the object while its cell
   (context word 7) is below the last one of the D_80105FA4 entry. */
void func_8002B4BC(void)
{
    s32 i;

    if ((s32)CTX[7] < *(s32 *)(D_80105FA4[D_80101B1C] + 0x34) - 1) {
        OBJ[5] &= ~D_8007F96C;
        OBJ[22] = 0;
        func_8004C658(OBJ);
        func_80043EBC(CTX[1], -1);
        return;
    }
    func_800433A4(OBJ + 15, D_8007F8A8);
    OBJF[12] += D_8007F8A8[2] * (float)D_800969AC * CTXF[11];
    OBJF[13] += D_8007F8A8[6] * (float)D_800969AC * CTXF[11];
    OBJF[14] += D_8007F8A8[10] * (float)D_800969AC * CTXF[11];
    D_80082784[CTX[7]]--;
    if (func_8003DA6C(OBJF[12], OBJF[14], &CTX[7], D_8006D464, &CTX[10], &CTX[13]) != 1.17549421e-38f) {
        OBJ[2] = func_8003E38C(CTX[10], D_80096984, CTX[7], OBJ[2]);
        OBJ[8] = ((u32 *)CTX[10])[2];
    }
    for (i = 0; i < D_800969AC; i++) {
        if ((s32)OBJ[15] > 0x1555555D) {
            OBJ[15] = 0x1555555E;
        } else {
            OBJ[15] += 0x5B05B0;
        }
        if ((s32)CTX[9] <= 0x1555555D) {
            CTX[9] += 0x5B05B0;
            OBJ[16] += 0x5B05B0;
            if (!((s32)OBJ[17] > 0x1C71C727)) {
                OBJ[17] += 0xB60B61;
            }
        } else if ((s32)OBJ[17] > 0) {
            OBJ[17] += -0xB60B61;
        } else {
            OBJ[17] = 0;
        }
    }
    if (CTX[12] == 0 && func_80006C10(OBJ[8]) < 19200) {
        CTX[12] = 1;
        func_80043E28(func_8002B824, 10240);
    }
    OBJ[6] &= 0xFF00FFFF;
    OBJ[6] |= CTX[7] << 16;
    D_80082784[CTX[7]]++;
    func_80043EBC(CTX[1], 1);
}
