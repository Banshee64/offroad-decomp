/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_racer.h"


extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gPathLeaderDone;
extern RacerVec3 gPathLeaderEndPos;
extern u32 gObjFlagHasTask;
extern s32 ObjFindTagged(s32, s32);
extern void ObjListMoveToLinked(u32 *);
extern u32 *AnimFind(u32 *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Wait for the path leader to finish; then put the object at gPathLeaderEndPos with
   its saved slot and word 4, move it to the linked list when its slot is not a plain
   index (playing sound 147 unless it is already on), clear its anim link bit,
   detach the object from this task and end it. */
void ObjPathEndAppearStep(void)
{
    if (gPathLeaderDone != 0) {
        register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
        s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
        u32 *node;

        *(RacerVec3 *)((u32 *)gCurrentTask[5] + 12) = gPathLeaderEndPos;
        ((u32 *)gCurrentTask[5])[2] = gCurrentTask[7];
        ((u32 *)gCurrentTask[5])[4] = gCurrentTask[8];
        if ((s32)((u32 *)gCurrentTask[5])[2] < 0
            || (((u32 *)gCurrentTask[5])[2] = ObjFindTagged(((u32 *)gCurrentTask[5])[2], gCurrentTask[6]),
                ((u32 *)gCurrentTask[5])[2] & mask)) {
            ObjListMoveToLinked((u32 *)gCurrentTask[5]);
            if (SoundFindSlot(147) == -1) {
                SoundPlayScaled(147, 255, 1.0f);
            }
        }
        node = AnimFind((u32 *)gCurrentTask[5]);
        if (node != 0) {
            node[2] &= 0x7FFFFFFF;
        }
        if (((u32 *)gCurrentTask[5])[22] == (u32)gCurrentTask) {
            u32 *task = (u32 *)((u32 *)gCurrentTask[5])[22];

            ((u32 *)gCurrentTask[5])[22] = 0;
            ((u32 *)task[5])[5] &= ~gObjFlagHasTask;
        }
        TaskSetNext(gCurrentTask[1], -1);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
