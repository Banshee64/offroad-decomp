/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern float *gScratchMtx; /* 3x4 matrix */
extern void TaskWait(s32, s32);
extern s32 RaceAnyPlayerPast(s32);
extern void ObjFreeAndExit(u32 *);
extern s32 CameraProgressDelta(u32);
extern void MtxEuler(u32 *, float *);

/* Thread for a flying object (context word 5): waits until RaceAnyPlayerPast
   accepts its word 8 minus 28800, then each frame advances 109.51 units
   per tick along its matrix's third column (distance in context word 6),
   spinning word 17 once past 11520 and starting sound 87 (handle in
   context word 7) once CameraProgressDelta reports 20800 or less. Hands the
   object to ObjFreeAndExit after 51200. */
void ObjFlySpinTask(void)
{
    u32 *ctx = gCurrentTask;
    u32 *obj = (u32 *)ctx[5];
    float step;
    float d;
    s32 k;
    s32 n;

    ctx[6] = 0;
    obj[15] = 0x01C71C72;
    obj[5] &= ~0x11;
wait:
    TaskWait(0, 1);
    if (!RaceAnyPlayerPast((s32)((float)(s32)obj[8] - 28800.0f))) {
        goto wait;
    }
    ctx[7] = 0;
fly:
    TaskWait(0, 1);
    if ((float)(s32)ctx[6] >= 51200.0f) {
        ObjFreeAndExit(obj);
        return;
    }
    step = (float)gFrameTicks * 109.51f;
    d = (float)(s32)ctx[6] + step;
    ctx[6] = (s32)d;
    n = obj[17];
    if (!(d < 11520.0f)) {
        for (k = 0; k < gFrameTicks; k++) {
            n += 0x02222223;
        }
        obj[17] = n;
    }
    n = CameraProgressDelta(obj[8]);
    if (ctx[7] == 0 && !((float)n > 20800.0f)) {
        ctx[7] = SoundPlayInOwnSlot(87);
    }
    MtxEuler(obj + 15, gScratchMtx);
    ((float *)obj)[12] += gScratchMtx[2] * step;
    ((float *)obj)[13] += gScratchMtx[6] * step;
    ((float *)obj)[14] += gScratchMtx[10] * step;
    goto fly;
}
