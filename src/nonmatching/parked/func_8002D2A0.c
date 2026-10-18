/* Parked non-matching draft (2026-10-18, pass 23): 19 differing lines, 0
 * with registers masked. The earlier draft stored the time-scaled value into
 * v[6]; retail stores the unscaled `c` and adds `f * c` to the position.
 * `f = D_800969AC[0]; v[8] = ...; object[12] += f * c;` share one line
 * (the -g line label otherwise adds a nop between the cvt and the multiply).
 * Left: object and v come out s1/s0 for retail's s0/s1. After sched1, v has
 * 8 uses over 26 insns and object 9 over 32, so v is allocated first.
 * Statement order, null-check shapes, struct types and a pointer alias do not
 * change that. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern u32 D_8007F96C;
extern s32 D_800969AC[];
extern s32 *D_80082784;
extern s32 D_8006D464;
extern s32 D_80096984;
extern u8 D_801EC270[];
extern s32 func_8002A788(s32, float, s32);
extern float func_8003DE0C(float, float, u32 *, s32, u32 *, u32 *);
extern s32 func_8003E38C(s32, s32, s32, s32);
extern s32 func_80006C10(u32);
extern s32 func_800475D4(s32, u8, float);
extern u32 *func_8002A404(u8 *model, s32 slot);
extern float func_8004239C(s32, float *);
extern void func_80043EBC(u32 callback, s32 delay);

#define CTX D_80106000
#define OBJ ((u32 *)D_80106000[5])
#define OBJF ((float *)D_80106000[5])

/* Scheduler task for an object that sheds pieces: two timetables (context
   words 16 and 14, compared with word 9) toggle shedding (word 15) and
   allow restarting its sound (word 13); it follows the ground, plays
   sound 84 louder when nearer (within 25600), and while shedding spawns
   D_801EC270 pieces thrown back along its heading. Stops when
   func_8002A788 says so. */
void func_8002D2A0(void)
{
    float d;

    if (func_8002A788(2, 0.5f, 0)) {
        OBJ[5] &= ~D_8007F96C;
        OBJ[22] = 0;
        func_80043EBC(CTX[1], -1);
        return;
    }
    if (*(s32 *)CTX[16] < (s32)CTX[9]) {
        CTX[16] += 4;
        CTX[15] ^= 1;
    }
    if (*(s32 *)CTX[14] < (s32)CTX[9]) {
        CTX[14] += 4;
        CTX[13] = CTX[13] == 0;
    }
    D_80082784[CTX[10]]--;
    if (func_8003DE0C(OBJF[12], OBJF[14], &CTX[10], D_8006D464, &CTX[11], &CTX[12]) != 1.17549421e-38f) {
        OBJ[2] = func_8003E38C(CTX[11], D_80096984, CTX[10], OBJ[2]);
        OBJ[8] = ((u32 *)CTX[11])[2];
    }
    OBJ[6] &= 0xFF00FFFF;
    OBJ[6] |= CTX[10] << 16;
    D_80082784[CTX[10]]++;
    d = func_80006C10(OBJ[8]);
    if (CTX[13] == 0) {
        d = (d < 0.0f) ? -d : d;
        if (d < 25600.0f) {
            d = d * 0.00625f + 95.0f;
            CTX[13] = func_800475D4(84, (s32)d, 1.0f);
            CTX[14] += 4;
        }
    }
    if (CTX[15] != 0) {
        u32 *object = func_8002A404(D_801EC270, CTX[10]);
        float *v;

        if (object != 0 && (v = (float *)object[22]) != 0) {
            float up = -35.2000008f;
            float s;
            float f;
            float c;

            v[7] = up;
            s = func_8004239C(OBJ[16], &v[6]);
            c = v[6] * -11.7333336f;
            v[6] = c;
            f = D_800969AC[0]; v[8] = s * 11.7333336f; ((float *)object)[12] += f * c;
            ((float *)object)[13] += f * up;
            ((float *)object)[14] += f * v[8];
        }
    }
    func_80043EBC(CTX[1], 1);
}
