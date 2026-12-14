/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern s32 gObjGroundNormalPtr;
extern s32 gCollHitCellIndex;
extern float CollGroundHeightSkip(float, float, u32 *, s32, u32 *, u32 *);
extern s32 ObjFindTaggedInList(s32, s32, s32, s32);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjSlideLoopReset(void);

/* Slide the object along its velocity until the run distance (word 9) reaches the
   limit (word 16), then ObjSlideLoopReset; on ground keep a pointer slot found in
   the section, else fall back to the previous slot. */
void ObjSlideLoopStep(void)
{
    u32 *context = gCurrentTask;
    float *fields = (float *)context;
    float ticks;

    if (fields[9] >= fields[16]) {
        TaskSetNext((u32)ObjSlideLoopReset, 0);
        return;
    }
    /* One source line: with -g a line break here would add a nop. */
    ticks = (float)gFrameTicks; ((float *)context[5])[12] += fields[17] * ticks;
    ((float *)context[5])[14] += fields[19] * ticks;
    fields[9] += fields[18] * ticks;
    if (CollGroundHeightSkip(((float *)context[5])[12], ((float *)context[5])[14], &context[10], gObjGroundNormalPtr,
                      &context[12], &context[14]) != 1.17549421e-38f) {
        s32 slot = ObjFindTaggedInList(gCurrentTask[12], gCollHitCellIndex, gCurrentTask[10], ((u32 *)gCurrentTask[5])[2]);

        if (slot < 0) {
            ((u32 *)gCurrentTask[5])[2] = slot;
        } else {
            ((u32 *)gCurrentTask[5])[2] = gCurrentTask[13];
        }
        gCurrentTask[13] = ((u32 *)gCurrentTask[5])[2];
    }
    TaskSetNext(gCurrentTask[1], 1);
}
