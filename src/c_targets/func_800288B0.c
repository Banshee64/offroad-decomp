/* Fly-off thread for an object: pushes it away along its heading, then each
   frame advances it by the frame time and, once past 35200 units, banks and
   rolls it toward the limits with branch-free steps. The roll steps assign
   `roll` in each arm and finish with `roll += cur` (GCC cross-jumps the
   shared tail), the yaw step keeps its compare in `t` so fold cannot turn
   `-t & k` back into a branch, and the late arms subtract a `turn`
   variable (subu) rather than a literal. */
/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u8 *gCamera;
extern s32 D_80102324;
extern s32 gFrameTicks;
extern s32 gRaceStarted;
extern s32 gTrack;
extern float *gScratchMtx; /* 3x4 matrix */
extern float AngleSinCosLerp(s32, float *);
extern void TaskWait(s32, s32);
extern void ObjFreeAndExit(u32 *);
extern void MtxEuler(u32 *, float *);

/* Thread for an object launched past the camera: places it 12800 units
   back along its heading, waits for gRaceStarted, plays sound 84, then flies
   it 195.56 units per tick (distance in context word 6), banking and
   turning by 0xB60B61 per tick once past 35200 (bank in context word 7,
   direction by gTrack), until 80000, then hands it to ObjFreeAndExit. */
void ObjFlyBankTask(void)
{
    u32 *ctx = gCurrentTask;
    u32 *obj;
    float c;
    float s;
    float step;
    float d;
    s32 k;
    s32 bank;
    s32 roll;
    s32 turn;
    s32 cur;
    s32 yaw;
    s32 t;

    ctx[7] = 0;
    ctx[6] = 0;
    obj = (u32 *)ctx[5];
    ((float *)obj)[14] -= (float)D_80102324 - *(float *)(gCamera + 0x44);
    s = AngleSinCosLerp(obj[16], &c);
    d = s * 12800.0f;
    ((float *)obj)[12] -= d;
    c *= 12800.0f;
    ((float *)obj)[14] -= c;
    obj[5] &= ~0x11;
    do {
        TaskWait(0, 1);
    } while (gRaceStarted == 0);
    SoundPlayScaled(84, 224, 1.0f);
    goto start;
fly:
    TaskWait(0, 1);
start:
    if ((float)(s32)ctx[6] >= 80000.0f) {
        ObjFreeAndExit(obj);
        return;
    }
    step = (float)gFrameTicks * 195.559998f;
    d = (float)(s32)ctx[6] + step;
    bank = ctx[7];
    k = gFrameTicks - 1;
    ctx[6] = (s32)d;
    if (!(d < 35200.0f)) {
    turning:
        roll = 0;
        cur = obj[17];
        if (bank <= 0x4000001A) {
            yaw = obj[15];
            turn = 0xB60B61;
            if (gTrack == 4) {
                turn = -0xB60B61;
                roll = -(cur > (s32)0xD5555544) & turn;
                roll += cur;
            } else {
                if (cur <= 0x2AAAAABB) {
                    roll = 0xB60B61;
                }
                roll += cur;
            }
            bank += 0xB60B61;
            turn += obj[16];
            t = yaw <= 0x11C71C78;
            obj[15] = (-t & 0xB60B61) + yaw;
            obj[16] = turn;
        } else {
            turn = 0xB60B61;
            if (gTrack == 4) {
                if (cur < 0) {
                    roll = cur + turn;
                }
            } else if (cur > 0) {
                roll = cur - turn;
            }
        }
        obj[17] = roll;
        if (--k >= 0) {
            goto turning;
        }
        ctx[7] = bank;
    }
    MtxEuler(obj + 15, gScratchMtx);
    ((float *)obj)[12] += gScratchMtx[2] * step;
    ((float *)obj)[13] += gScratchMtx[6] * step;
    ((float *)obj)[14] += gScratchMtx[10] * step;
    goto fly;
}
