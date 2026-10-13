/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern u32 D_8007F95C, D_8007F96C;
extern float *D_8007F8A8; /* 3x4 matrix */
extern s32 D_800969AC;
extern void func_8004C658(u32 *);
extern s32 func_8003E2C8(s32, s32);
extern void func_800433A4(u32 *, float *);
extern s32 func_8002837C(float *);
extern s32 func_800476BC(s32);
extern void func_80043EBC(u32 callback, s32 delay);

#define CTX D_80106000
#define CTXF ((float *)D_80106000)
#define OBJ ((u32 *)D_80106000[5])
#define OBJF ((float *)D_80106000[5])

/* Scheduler task flying its object (context word 5) along its matrix's
   third column at 312.9 units per tick (distance in context float 6):
   from 9600 it starts banking (word 17, sound 141 once), from 19200 it
   pitches up (word 15, capped at 60 degrees) and levels the bank; after
   38400 it is freed unless flagged in D_8007F95C. */
void func_8002C194(void)
{
    float f;

    if (CTXF[6] >= 38400.0f && !(OBJ[5] & D_8007F95C)) {
        OBJ[5] &= ~D_8007F96C;
        OBJ[22] = 0;
        func_8004C658(OBJ);
        func_80043EBC(CTX[1], -1);
        return;
    }
    if ((s32)OBJ[2] >= 0) {
        OBJ[2] = func_8003E2C8(OBJ[2], CTX[8]);
    }
    f = (float)D_800969AC * 312.888885f;
    CTXF[6] += f;
    func_800433A4(OBJ + 15, D_8007F8A8);
    OBJF[12] += D_8007F8A8[2] * f;
    OBJF[13] += D_8007F8A8[6] * f;
    OBJF[14] += D_8007F8A8[10] * f;
    if (CTXF[6] >= 19200.0f) {
        f = (float)D_800969AC * 11930465.0f;
        f = f + (float)(s32)OBJ[15];
        if (f > 715827904.0f) {
            f = 715827904.0f;
        }
        OBJ[15] = (s32)f;
        f = (float)D_800969AC * 71582792.0f;
        f = f + (float)(s32)OBJ[17];
        if (((s32)OBJ[17] < 0) & (f > 0.0f)) {
            f = 0.0f;
        }
        OBJ[17] = func_8002837C(&f);
    } else if (CTXF[6] >= 9600.0f) {
        f = (float)D_800969AC * 71582792.0f;
        OBJ[17] += func_8002837C(&f);
        if (CTX[7] == 0) {
            CTX[7] = func_800476BC(141);
        }
    }
    func_80043EBC(CTX[1], 1);
}
