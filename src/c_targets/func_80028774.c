/* kmc-flags: -g */
/* Spawn the indexed child for an object and link both ways; on failure clear the object mask. */
#include "offroad_types.h"
extern u32 gObjFlagHasTask, gObjBehaviorTasks[];
extern u32 *TaskCreateRaw(u32, u32);
u32 *ObjStartThread(u32 *object, u32 index, u32 group)
{
    u32 *child = TaskCreateRaw(gObjBehaviorTasks[index], (group << 16) | 0xA00);
    if (child == 0) {
        object[5] &= ~gObjFlagHasTask;
        return 0;
    }
    child[5] = (u32)object;
    object[22] = (u32)child;
    return child;
}
