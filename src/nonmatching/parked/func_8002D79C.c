/* Parked non-matching draft (2026-10-12): asm_diff penalty 35.
 * Only s0/s1 are swapped: retail keeps the 0x80000000 mask in s0 and the
 * slot in s1. Same family as 8002A404 / 8002BC60. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern u32 D_8007F96C;
extern s32 D_8006D464;
extern s32 D_80096984;
extern s32 func_8002A788(s32, float, s32);
extern void func_8004C658(u32 *);
extern float func_8003DE0C(float, float, u32 *, s32, u32 *, u32 *);
extern s32 func_8003E38C(s32, s32, s32, s32);
extern void func_8004C468(u32 *);
extern s32 func_80006C10(u32);
extern s32 func_800476BC(s32);
extern void func_80043EBC(u32 callback, s32 delay);

#define CTX D_80106000
#define OBJ ((u32 *)D_80106000[5])

/* Scheduler task following its object (context word 5) over the ground:
   frees the object and stops when func_8002A788 says so; otherwise
   re-resolves its ground cell and slot (word 4, previous slot in word 2),
   starts sound 141 (handle in context word 13) once func_80006C10 reports
   it within 12800 (behind counts double), and stores the cell in the
   object's word 6 bits 16..23. */
void func_8002D79C(void)
{
    s32 unused[2];
    s32 slot;
    register u32 mask;
    float v;

    if (func_8002A788(2, 0.5f, 5)) {
        OBJ[5] &= ~D_8007F96C;
        OBJ[22] = 0;
        func_8004C658(OBJ);
        func_80043EBC(CTX[1], -1);
        return;
    }
    if (func_8003DE0C(((float *)OBJ)[12], ((float *)OBJ)[14], &CTX[10], D_8006D464, &CTX[11], &CTX[12])
        != 1.17549421e-38f) {
        slot = func_8003E38C(CTX[11], D_80096984, CTX[10], OBJ[4]);
        mask = 0x80000000;
        if (slot < 0 && !(OBJ[4] & mask)) {
            func_8004C468(OBJ);
        }
        if (OBJ[4] & mask) {
            if (OBJ[4] != slot) {
                OBJ[2] = OBJ[4];
            }
        }
        OBJ[4] = slot;
        OBJ[8] = ((u32 *)CTX[11])[2];
    }
    v = (float)func_80006C10(OBJ[8]);
    if (v > 0.0f) {
        v *= 0.5f;
    }
    if (CTX[13] == 0 && ((v < 0.0f) ? (-v < 12800.0f) : (v < 12800.0f))) {
        CTX[13] = func_800476BC(141);
    }
    OBJ[6] &= 0xFF00FFFF;
    OBJ[6] |= CTX[10] << 16;
    func_80043EBC(CTX[1], 1);
}
