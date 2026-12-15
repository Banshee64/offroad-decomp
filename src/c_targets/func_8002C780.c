/* kmc-flags: -g */
#include "offroad_object.h"
extern s32 gPathLeaderDone;

extern RacerVec3 gPathLeaderEndPos;
extern void ObjEmitLaunchedPiece(void);

/* Wait for the path leader to finish; then put the object at gPathLeaderEndPos with
   its saved slot and prevSlot, move it to the linked list when its slot is not a plain
   index, keep its yaw as the launch angle, set task flag 1 and start ObjEmitLaunchedPiece. */
void ObjPathEndEmitterWait(void)
{
    if (gPathLeaderDone != 0) {
        register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
        s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */

        TASK_CTX(ObjEmitterCtx)->obj->pos = gPathLeaderEndPos;
        TASK_CTX(ObjEmitterCtx)->obj->slot = TASK_CTX(ObjEmitterCtx)->homeSlot;
        TASK_CTX(ObjEmitterCtx)->obj->prevSlot = TASK_CTX(ObjEmitterCtx)->homePrevSlot;
        if (TASK_CTX(ObjEmitterCtx)->obj->slot < 0
            || (TASK_CTX(ObjEmitterCtx)->obj->slot = ObjFindTagged(TASK_CTX(ObjEmitterCtx)->obj->slot, TASK_CTX(ObjEmitterCtx)->section),
                TASK_CTX(ObjEmitterCtx)->obj->slot & mask)) {
            ObjListMoveToLinked(TASK_CTX(ObjEmitterCtx)->obj);
        }
        TASK_CTX(ObjEmitterCtx)->angle = TASK_CTX(ObjEmitterCtx)->obj->angle[1];
        TASK_CTX(ObjEmitterCtx)->classMask |= 1;
        TaskSetNext((u32)ObjEmitLaunchedPiece, 1);
        return;
    }
    TaskSetNext(TASK_CTX(ObjEmitterCtx)->callback, 1);
}
