/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    float x, y, z;
} Vec3f;

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gPathLeaderDone;
extern Vec3f gPathLeaderEndPos;
extern u32 gObjFlagHasTask;
extern s32 ObjFindTagged(s32, s32);
extern void ObjListMoveToLinked(u32 *);
extern u32 *AnimFind(u32 *);
extern void TaskSetNext(u32 callback, s32 delay);

void ObjPathEndAppearStep(void)
{
    if (gPathLeaderDone != 0) {
        register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
        s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
        u32 *node;

        *(Vec3f *)((u32 *)gCurrentTask[5] + 12) = gPathLeaderEndPos;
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
