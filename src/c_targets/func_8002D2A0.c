/* Matched 2026-12-03 (pass 48; parked draft history: git d3629fb,
 * src/nonmatching/parked/ObjPathSpawnerStep.c). Evidence-backed form, per the
 * user's ruling: the launch step (scale v[6], set v[8], step the position by
 * f) is a do { } while (0) macro, OBJ_LAUNCH. Retail's registers require it:
 * flow.c counts references inside a loop note twice, so object reaches
 * 15 refs over 36 insns (global.c priority 1.25) against v's 12 over 30
 * (1.20) and takes s0, as retail does; without the wrapper v wins 0.80 to
 * 0.75 and the two pointers swap s0/s1 (16 words). Only this region works
 * (1 of 56 statement runs), and the wrapper fixes no other parked draft.
 * Earlier notes on the rest of the function (one-line statements for the
 * -g hazard nops, the shared `f = gFrameTicks[0]` line) still apply. */
/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagHasTask;
extern s32 gFrameTicks[];
extern s32 *gSectionObjCounts;
extern s32 gObjGroundNormalPtr;
extern s32 gCollHitCellIndex;
extern u8 gLaunchedPieceTemplate[];
extern s32 ObjFollowKeyframes(s32, float, s32);
extern float CollGroundHeightSkip(float, float, u32 *, s32, u32 *, u32 *);
extern s32 ObjFindTaggedInList(s32, s32, s32, s32);
extern s32 CameraProgressDelta(u32);
extern u32 *ObjSpawnDropAtCurrent(u8 *model, s32 slot);
extern float AngleSinCosLerp(s32, float *);
extern void TaskSetNext(u32 callback, s32 delay);

#define CTX gCurrentTask
#define OBJ ((u32 *)gCurrentTask[5])
#define OBJF ((float *)gCurrentTask[5])

/* Scheduler task for an object that sheds pieces: two timetables (context
   words 16 and 14, compared with word 9) toggle shedding (word 15) and
   allow restarting its sound (word 13); it follows the ground, plays
   sound 84 louder when nearer (within 25600), and while shedding spawns
   gLaunchedPieceTemplate pieces thrown back along its heading. Stops when
   ObjFollowKeyframes says so. */
/* Scale the x velocity, set z, and step the position by f. */
#define OBJ_LAUNCH(pos, vel, s, up, f, c) do { \
    c = (vel)[6] * -11.7333336f; \
    (vel)[6] = c; \
    f = gFrameTicks[0]; (vel)[8] = (s) * 11.7333336f; (pos)[12] += f * c; \
    (pos)[13] += f * (up); \
    (pos)[14] += f * (vel)[8]; \
} while (0)

void ObjPathSpawnerStep(void)
{
    float dist;

    if (ObjFollowKeyframes(2, 0.5f, 0)) {
        OBJ[5] &= ~gObjFlagHasTask;
        OBJ[22] = 0;
        TaskSetNext(CTX[1], -1);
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
    gSectionObjCounts[CTX[10]]--;
    if (CollGroundHeightSkip(OBJF[12], OBJF[14], &CTX[10], gObjGroundNormalPtr, &CTX[11], &CTX[12]) != 1.17549421e-38f) {
        OBJ[2] = ObjFindTaggedInList(CTX[11], gCollHitCellIndex, CTX[10], OBJ[2]);
        OBJ[8] = ((u32 *)CTX[11])[2];
    }
    OBJ[6] &= 0xFF00FFFF;
    OBJ[6] |= CTX[10] << 16;
    gSectionObjCounts[CTX[10]]++;
    dist = CameraProgressDelta(OBJ[8]);
    if (CTX[13] == 0) {
        dist = (dist < 0.0f) ? -dist : dist;
        if (dist < 25600.0f) {
            dist = dist * 0.00625f + 95.0f;
            CTX[13] = SoundPlayScaled(84, (s32)dist, 1.0f);
            CTX[14] += 4;
        }
    }
    if (CTX[15] != 0) {
        u32 *object = ObjSpawnDropAtCurrent(gLaunchedPieceTemplate, CTX[10]);
        float *v;

        if (object != 0 && (v = (float *)object[22]) != 0) {
            float up = -35.2000008f;
            float yawSin;
            float f;
            float c;

            v[7] = up;
            yawSin = AngleSinCosLerp(OBJ[16], &v[6]);
            OBJ_LAUNCH((float *)object, v, yawSin, up, f, c);
        }
    }
    TaskSetNext(CTX[1], 1);
}
