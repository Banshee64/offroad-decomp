/* kmc-flags: -g */
#include "offroad_racer.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gPathLeaderDone;

extern RacerVec3 gPathLeaderEndPos;
extern s32 ObjFindTagged(s32, s32);
extern void ObjListMoveToLinked(u32 *);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjEmitLaunchedPiece(void);

/* Wait for the path leader to finish; then put the object at gPathLeaderEndPos with
   its saved slot and word 4, move it to the linked list when its slot is not a plain
   index, keep its yaw in task word 9, set task flag 1 and start ObjEmitLaunchedPiece. */
void ObjPathEndEmitterWait(void)
{
    if (gPathLeaderDone != 0) {
        register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
        s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */

        *(RacerVec3 *)((u32 *)gCurrentTask[5] + 12) = gPathLeaderEndPos;
        ((u32 *)gCurrentTask[5])[2] = gCurrentTask[7];
        ((u32 *)gCurrentTask[5])[4] = gCurrentTask[8];
        if ((s32)((u32 *)gCurrentTask[5])[2] < 0
            || (((u32 *)gCurrentTask[5])[2] = ObjFindTagged(((u32 *)gCurrentTask[5])[2], gCurrentTask[6]),
                ((u32 *)gCurrentTask[5])[2] & mask)) {
            ObjListMoveToLinked((u32 *)gCurrentTask[5]);
        }
        gCurrentTask[9] = ((u32 *)gCurrentTask[5])[16];
        gCurrentTask[3] |= 1;
        TaskSetNext((u32)ObjEmitLaunchedPiece, 1);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
