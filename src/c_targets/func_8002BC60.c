/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern u32 gObjFlagHasTask;
extern s32 gObjGroundNormalPtr;
extern s32 gCollHitCellIndex;
extern s32 ObjFollowPoints(s32, float);
extern float CollGroundHeightSkip(float, float, u32 *, s32, u32 *, u32 *);
extern s32 ObjFindTaggedInList(s32, s32, s32, s32);
extern void ObjFree(u32 *);
extern void ObjListMoveToLinked(u32 *);
extern void TaskSetNext(u32 callback, s32 delay);

void ObjSpinPathStep(void)
{
    s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
    float ground;

    ground = gFrameTicks * 35791396.0f;
    ((u32 *)gCurrentTask[5])[16] += (s32)ground;
    if (ObjFollowPoints(2, 0.5f) != 0) {
        u32 *object = (u32 *)gCurrentTask[5];

        object[5] &= ~gObjFlagHasTask;
        ((u32 *)gCurrentTask[5])[22] = 0;
        ObjFree((u32 *)gCurrentTask[5]);
        TaskSetNext(gCurrentTask[1], -1);
        return;
    }
    ground = CollGroundHeightSkip(((float *)gCurrentTask[5])[12], ((float *)gCurrentTask[5])[14], &gCurrentTask[10], gObjGroundNormalPtr,
                           &gCurrentTask[11], &gCurrentTask[12]);
    if (ground != 1.17549421e-38f) {
        s32 value = ObjFindTaggedInList(gCurrentTask[11], gCollHitCellIndex, gCurrentTask[10], ((u32 *)gCurrentTask[5])[2]);
        register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */

        if (value < 0 && (((u32 *)gCurrentTask[5])[2] & mask)) {
            ObjListMoveToLinked((u32 *)gCurrentTask[5]);
        }
        ((u32 *)gCurrentTask[5])[2] = value;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
