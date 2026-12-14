/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjEmitterCtx *gCurrentTask; /* current scheduler context */
extern s32 gPathLeaderDone;

extern RacerVec3 gPathLeaderEndPos;
extern s32 ObjFindTagged(s32, s32);
extern void ObjListMoveToLinked(SceneObject *);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjEmitLaunchedPiece(void);

/* Wait for the path leader to finish; then put the object at gPathLeaderEndPos with
   its saved slot and prevSlot, move it to the linked list when its slot is not a plain
   index, keep its yaw as the launch angle, set task flag 1 and start ObjEmitLaunchedPiece. */
void ObjPathEndEmitterWait(void)
{
    if (gPathLeaderDone != 0) {
        register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
        s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */

        gCurrentTask->obj->pos = gPathLeaderEndPos;
        gCurrentTask->obj->slot = gCurrentTask->homeSlot;
        gCurrentTask->obj->prevSlot = gCurrentTask->homePrevSlot;
        if (gCurrentTask->obj->slot < 0
            || (gCurrentTask->obj->slot = ObjFindTagged(gCurrentTask->obj->slot, gCurrentTask->section),
                gCurrentTask->obj->slot & mask)) {
            ObjListMoveToLinked(gCurrentTask->obj);
        }
        gCurrentTask->angle = gCurrentTask->obj->angle[1];
        gCurrentTask->classMask |= 1;
        TaskSetNext((u32)ObjEmitLaunchedPiece, 1);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
