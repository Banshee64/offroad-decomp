/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagActive, gObjFlagHasTask;
extern s16 *gSoundSlotsPtr;
extern float *gScratchMtx; /* 3x4 matrix */
extern s32 gFrameTicks;
extern void ObjFree(u32 *);
extern s32 ObjFindTagged(s32, s32);
extern void MtxEuler(u32 *, float *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Scheduler task moving its object (context word 5) 273.8 units per tick
   along the third column of the matrix MtxEuler builds from the
   object's words 15.. (into gScratchMtx), starting sound 138 unless
   gSoundSlotsPtr's second halfword is already 138. When the distance so far
   (context float 6) reaches 38400 and the object is not flagged in
   gObjFlagActive, it clears the gObjFlagHasTask flag, detaches and frees the object
   and stops the task. */
void ObjFlyStraightStep(void)
{
    float step;

    if (((float *)gCurrentTask)[6] >= 38400.0f && !(((u32 *)gCurrentTask[5])[5] & gObjFlagActive)) {
        ((u32 *)gCurrentTask[5])[5] &= ~gObjFlagHasTask;
        ((u32 *)gCurrentTask[5])[22] = 0;
        ObjFree((u32 *)gCurrentTask[5]);
        TaskSetNext(gCurrentTask[1], -1);
        return;
    }
    if ((s32)((u32 *)gCurrentTask[5])[2] >= 0) {
        ((u32 *)gCurrentTask[5])[2] = ObjFindTagged(((u32 *)gCurrentTask[5])[2], gCurrentTask[8]);
    }
    if (gCurrentTask[7] == 0 && gSoundSlotsPtr[1] != 138) {
        gCurrentTask[7] = SoundPlayScaled(138, 192, 1.0f);
    }
    step = (float)gFrameTicks * 273.777771f;
    ((float *)gCurrentTask)[6] += step;
    MtxEuler((u32 *)gCurrentTask[5] + 15, gScratchMtx);
    ((float *)gCurrentTask[5])[12] += gScratchMtx[2] * step;
    ((float *)gCurrentTask[5])[13] += gScratchMtx[6] * step;
    ((float *)gCurrentTask[5])[14] += gScratchMtx[10] * step;
    TaskSetNext(gCurrentTask[1], 1);
}
