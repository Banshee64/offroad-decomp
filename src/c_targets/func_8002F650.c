/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagHasTask;
extern float *gScratchMtx; /* 3x4 matrix */
extern s32 gFrameTicks;
extern s32 *gSectionObjCounts;
extern s32 gObjGroundNormalPtr;
extern s32 gCollHitCellIndex;
extern s16 *gSoundSlotsPtr;
extern void ObjFree(u32 *);
extern void MtxEuler(u32 *, float *);
extern float CollGroundHeightSkip(float, float, u32 *, s32, u32 *, u32 *);
extern s32 ObjFindTaggedInList(s32, s32, s32, s32);
extern s32 CameraProgressDelta(u32);
extern void TaskSetNext(u32 callback, s32 delay);

#define CTX gCurrentTask
#define CTXF ((float *)gCurrentTask)
#define OBJ ((u32 *)gCurrentTask[5])
#define OBJF ((float *)gCurrentTask[5])

/* Scheduler task driving its object (context word 5) over the ground at
   context float 11 per tick along its heading: keeps its cell counts and
   ground slot current, eases its height towards 96 above the ground (at
   most 32 per tick), starts sound 129 when CameraProgressDelta reports it within
   9600, and frees it after 32000 units. */
void ObjHoverRunStep(void)
{
    float step;
    float dist;
    float height;

    dist = CTXF[6];
    if (dist >= 32000.0f) {
        OBJ[5] &= ~gObjFlagHasTask;
        OBJ[22] = 0;
        ObjFree(OBJ);
        TaskSetNext(CTX[1], -1);
        return;
    }
    step = CTXF[11] * (float)gFrameTicks;
    CTXF[6] = dist + step;
    MtxEuler(OBJ + 15, gScratchMtx);
    OBJF[12] += gScratchMtx[2] * step;
    OBJF[14] += gScratchMtx[10] * step;
    gSectionObjCounts[CTX[8]]--;
    step = CollGroundHeightSkip(OBJF[12], OBJF[14], &CTX[8], gObjGroundNormalPtr, &CTX[9], &CTX[10]);
    if (step != 1.17549421e-38f) {
        OBJ[2] = ObjFindTaggedInList(CTX[9], gCollHitCellIndex, CTX[8], OBJ[2]);
        OBJ[8] = ((u32 *)CTX[9])[2];
        height = OBJF[13];
        step = height - step - 96.0f;
        if (step < -32.0f) {
            OBJF[13] = height + 32.0f;
        } else if (step > 32.0f) {
            OBJF[13] = height - 32.0f;
        } else {
            OBJF[13] = height - step;
        }
    }
    OBJ[6] &= 0xFF00FFFF;
    OBJ[6] |= CTX[8] << 16;
    gSectionObjCounts[CTX[8]]++;
    if (CTX[7] == 0 && CameraProgressDelta(OBJ[8]) < 9600 && gSoundSlotsPtr[CTX[7] * 8 + 1] != 129) {
        CTX[7] = SoundPlayScaled(129, 255, 1.0f);
    }
    TaskSetNext(CTX[1], 1);
}
