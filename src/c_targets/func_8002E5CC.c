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

void ObjSlideLoopStep(void)
{
    u32 *context = gCurrentTask;
    float *fc = (float *)context;
    float t;

    if (fc[9] >= fc[16]) {
        TaskSetNext((u32)ObjSlideLoopReset, 0);
        return;
    }
    /* One source line: with -g a line break here would add a nop. */
    t = (float)gFrameTicks; ((float *)context[5])[12] += fc[17] * t;
    ((float *)context[5])[14] += fc[19] * t;
    fc[9] += fc[18] * t;
    if (CollGroundHeightSkip(((float *)context[5])[12], ((float *)context[5])[14], &context[10], gObjGroundNormalPtr,
                      &context[12], &context[14]) != 1.17549421e-38f) {
        s32 value = ObjFindTaggedInList(gCurrentTask[12], gCollHitCellIndex, gCurrentTask[10], ((u32 *)gCurrentTask[5])[2]);

        if (value < 0) {
            ((u32 *)gCurrentTask[5])[2] = value;
        } else {
            ((u32 *)gCurrentTask[5])[2] = gCurrentTask[13];
        }
        gCurrentTask[13] = ((u32 *)gCurrentTask[5])[2];
    }
    TaskSetNext(gCurrentTask[1], 1);
}
